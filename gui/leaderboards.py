"""Display and manage private Advent of Code leaderboards."""

import json
from dataclasses import dataclass
from datetime import UTC, datetime
from html import escape
from math import ceil
from pathlib import Path
from time import time

from PySide6.QtCore import (
    QIODevice,
    QModelIndex,
    QPersistentModelIndex,
    QRect,
    QSaveFile,
    QSize,
    QStandardPaths,
    Qt,
    QUrl,
)
from PySide6.QtGui import QIcon, QPainter, QShowEvent
from PySide6.QtNetwork import (
    QNetworkAccessManager,
    QNetworkCookie,
    QNetworkReply,
    QNetworkRequest,
)
from PySide6.QtWidgets import (
    QAbstractItemView,
    QApplication,
    QComboBox,
    QFormLayout,
    QFrame,
    QHBoxLayout,
    QHeaderView,
    QInputDialog,
    QLabel,
    QLineEdit,
    QPushButton,
    QSpinBox,
    QStyle,
    QStyledItemDelegate,
    QStyleOptionViewItem,
    QTableWidget,
    QTableWidgetItem,
    QVBoxLayout,
    QWidget,
)

from gui.icons import Icons
from gui.session import STARTING_YEAR, get_nb_puzzles_per_year, get_now
from gui.web_utils import DOMAIN_NAME

CACHE_SECONDS: int = 15 * 60
"""Minimum time before refreshing a successfully downloaded board."""

STAR_SIZE: QSize = QSize(18, 18)
"""Size of the progress stars in the table and legend."""

STAR_LABELS: tuple[str, ...] = ("No stars", "One star", "Two stars")
"""Text equivalents of the colored progress stars."""


class _StarDelegate(QStyledItemDelegate):
    def paint(
        self,
        painter: QPainter,
        option: QStyleOptionViewItem,
        index: QModelIndex | QPersistentModelIndex,
    ) -> None:
        cell = QStyleOptionViewItem(option)
        self.initStyleOption(cell, index)
        icon = QIcon(cell.icon)
        cell.icon = QIcon()
        cell.features &= ~QStyleOptionViewItem.ViewItemFeature.HasDecoration
        style = cell.widget.style() if cell.widget is not None else QApplication.style()
        style.drawControl(
            QStyle.ControlElement.CE_ItemViewItem, cell, painter, cell.widget
        )
        star_rect = QRect(cell.rect)
        star_rect.setSize(STAR_SIZE)
        star_rect.moveCenter(cell.rect.center())
        icon.paint(painter, star_rect)


@dataclass(frozen=True)
class _Member:
    name: str
    score: int
    stars: int
    completions: dict[int, tuple[datetime | None, datetime | None]]


@dataclass(frozen=True)
class _Board:
    owner: str
    ranking: list[_Member]


def _parse_board(content: bytes) -> _Board:
    data = json.loads(content)
    if not isinstance(data["members"], dict):
        raise TypeError("Invalid leaderboard members")
    members: dict[str, _Member] = {}
    for member_id, member in data["members"].items():
        completions: dict[int, tuple[datetime | None, datetime | None]] = {}
        for day, stars in member["completion_day_level"].items():
            completions[int(day)] = (_star_time(stars, "1"), _star_time(stars, "2"))
        members[member_id] = _Member(
            name=member.get("name") or f"Anonymous user #{member_id}",
            score=int(member["local_score"]),
            stars=int(member["stars"]),
            completions=completions,
        )
    owner: _Member | None = members.get(str(data["owner_id"]))
    return _Board(
        owner.name if owner is not None else "",
        sorted(members.values(), key=lambda member: -member.score),
    )


def _star_time(stars: dict[str, dict[str, str | int]], part: str) -> datetime | None:
    star: dict[str, str | int] | None = stars.get(part)
    return (
        None if star is None else datetime.fromtimestamp(int(star["get_star_ts"]), UTC)
    )


class Leaderboards(QWidget):
    """
    Show private boards for the puzzle year selected in the main window.

    Board IDs and names are stored in the shared configuration dictionary.
    """

    def __init__(
        self,
        boards: dict[str, str],
        year: int,
        session_cookie: str,
        parent: QWidget,
        *,
        icons: Icons,
    ) -> None:
        """
        Initialize the controls and defer downloads until the tab is visible.

        Args:
            boards: Saved leaderboard IDs mapped to display names.
            year: The selected puzzle year.
            session_cookie: The Advent of Code session cookie used for downloads.
            parent: The main window's Leaderboards tab.
            icons: The app's shared icon collection.
        """
        super().__init__(parent)
        self._boards = boards
        self._session_cookie = session_cookie
        self._icons = icons
        cache_root: str = QStandardPaths.writableLocation(
            QStandardPaths.StandardLocation.GenericCacheLocation
        )
        self._cache_dir: Path = Path(cache_root) / "AdventOfCode" / "leaderboards"
        self._network = QNetworkAccessManager(self)
        self._pending: set[tuple[int, str]] = set()

        self._selector = QComboBox()
        self._selector.setAccessibleName("Private leaderboard")
        self._event_year = QSpinBox()
        self._event_year.setRange(STARTING_YEAR, get_now().year)
        self._event_year.setValue(year)
        self._event_year.setAccessibleName("Leaderboard year")
        add_button = QPushButton("Add")
        self._remove_button = QPushButton("Remove")
        self._refresh_button = QPushButton("Refresh")
        controls = QHBoxLayout()
        controls.addWidget(QLabel("Year"))
        controls.addWidget(self._event_year)
        controls.addWidget(self._selector, 1)
        controls.addWidget(add_button)
        controls.addWidget(self._remove_button)
        controls.addWidget(self._refresh_button)

        self._name = QLineEdit()
        self._owner = QLineEdit()
        self._owner.setReadOnly(True)
        metadata = QFormLayout()
        metadata.addRow("Board name", self._name)
        metadata.addRow("Owner", self._owner)

        self._table = QTableWidget()
        self._star_delegate = _StarDelegate(self._table)
        self._table.setEditTriggers(QAbstractItemView.EditTrigger.NoEditTriggers)
        self._table.setSelectionMode(QAbstractItemView.SelectionMode.SingleSelection)
        self._table.setAlternatingRowColors(True)
        self._table.setShowGrid(False)
        self._table.setIconSize(STAR_SIZE)
        self._table.verticalHeader().setSectionResizeMode(QHeaderView.ResizeMode.Fixed)
        self._table.verticalHeader().setDefaultSectionSize(34)
        self._table.verticalHeader().hide()
        header = self._table.horizontalHeader()
        header.setMinimumSectionSize(34)
        header.setDefaultSectionSize(36)
        header.setMaximumSectionSize(300)
        header_font = header.font()
        header_font.setBold(True)
        header.setFont(header_font)

        legend = QHBoxLayout()
        for stars, label in enumerate(STAR_LABELS):
            icon = QLabel()
            icon.setPixmap(self._icons.progress_star(stars).pixmap(STAR_SIZE))
            legend.addWidget(icon)
            legend.addWidget(QLabel(label))
            legend.addSpacing(12)
        legend.addStretch()

        self._details = QLabel()
        self._details.setTextFormat(Qt.TextFormat.PlainText)
        self._details.setWordWrap(True)
        self._details.setFrameShape(QFrame.Shape.StyledPanel)
        self._details.setMargin(10)
        self._details.hide()
        self._status = QLabel()
        self._status.setTextFormat(Qt.TextFormat.PlainText)
        self._status.setWordWrap(True)

        layout = QVBoxLayout(self)
        layout.setContentsMargins(12, 12, 12, 12)
        layout.setSpacing(10)
        layout.addLayout(controls)
        layout.addLayout(metadata)
        layout.addWidget(self._table, 1)
        layout.addLayout(legend)
        layout.addWidget(self._details)
        layout.addWidget(self._status)

        self._selector.currentIndexChanged.connect(self._select_board)
        self._event_year.valueChanged.connect(self._select_board)
        self._name.editingFinished.connect(self._rename_board)
        add_button.clicked.connect(self._add_board)
        self._remove_button.clicked.connect(self._remove_board)
        self._refresh_button.clicked.connect(self._refresh_board)
        self._table.currentItemChanged.connect(self._show_completion)
        self._fill_selector()

    def set_year(self, year: int) -> None:
        """Use the selected puzzle year and reload the visible tab if it changed.

        Args:
            year: The selected Advent of Code event year.
        """
        self._event_year.setValue(year)

    def showEvent(self, event: QShowEvent) -> None:
        """Load the selected board when the tab becomes visible.

        Args:
            event: The Qt show event for the leaderboard panel.
        """
        super().showEvent(event)
        self._select_board()

    def _fill_selector(self, selected_id: str | None = None) -> None:
        self._selector.blockSignals(True)
        self._selector.clear()
        for board_id, name in sorted(self._boards.items()):
            self._selector.addItem(
                f"{name} ({board_id})" if name else board_id, board_id
            )
        if selected_id is not None:
            self._selector.setCurrentIndex(self._selector.findData(selected_id))
        self._selector.blockSignals(False)
        self._select_board()

    def _add_board(self) -> None:
        board_id, accepted = QInputDialog.getText(self, "Add Leaderboard", "Board ID")
        if not accepted:
            return
        board_id = board_id.strip()
        if not board_id.isascii() or not board_id.isdecimal():
            self._status.setText("Enter the numeric ID of a private leaderboard.")
            return
        self._boards.setdefault(board_id, "")
        self._fill_selector(board_id)

    def _remove_board(self) -> None:
        board_id: str = self._selector.currentData()
        del self._boards[board_id]
        self._fill_selector()

    def _rename_board(self) -> None:
        board_id: str | None = self._selector.currentData()
        if board_id is None:
            return
        name: str = self._name.text().strip()
        self._boards[board_id] = name
        self._selector.setItemText(
            self._selector.currentIndex(), f"{name} ({board_id})" if name else board_id
        )

    def _select_board(self) -> None:
        board_id: str | None = self._selector.currentData()
        self._name.setText(self._boards.get(board_id, "") if board_id else "")
        self._name.setEnabled(board_id is not None)
        self._remove_button.setEnabled(board_id is not None)
        self._refresh_button.setEnabled(board_id is not None)
        self._owner.clear()
        self._table.setRowCount(0)
        self._details.hide()
        self._status.setText(
            "Add a private leaderboard by ID." if board_id is None else ""
        )
        if board_id is not None and self.isVisible():
            self._load_board()

    def _refresh_board(self) -> None:
        self._load_board(refresh=True)

    def _load_board(self, *, refresh: bool = False) -> None:
        board_id: str | None = self._selector.currentData()
        if board_id is None:
            return
        key: tuple[int, str] = (self._event_year.value(), board_id)
        path: Path = self._cache_path(*key)
        try:
            board: _Board = _parse_board(path.read_bytes())
            age: float = time() - path.stat().st_mtime
        except (
            OSError,
            ValueError,
            TypeError,
            KeyError,
            AttributeError,
            OverflowError,
        ):
            self._download(key)
            return

        self._render(board)
        if refresh and age >= CACHE_SECONDS:
            self._download(key)
        elif refresh:
            minutes: int = ceil((CACHE_SECONDS - age) / 60)
            self._status.setText(f"Cached results. Refresh available in {minutes} min.")

    def _cache_path(self, year: int, board_id: str) -> Path:
        return self._cache_dir / f"{year}_{board_id}.json"

    def _download(self, key: tuple[int, str]) -> None:
        if not self._session_cookie:
            self._status.setText(
                "Sign in to Advent of Code in Chrome to load private boards."
            )
            return
        self._status.setText("Downloading leaderboard…")
        if key in self._pending:
            return
        year, board_id = key
        request = QNetworkRequest(
            QUrl(
                f"https://{DOMAIN_NAME}/{year}/leaderboard/private/view/{board_id}.json"
            )
        )
        cookie = QNetworkCookie(b"session", self._session_cookie.encode("utf-8"))
        request.setRawHeader(
            b"Cookie", cookie.toRawForm(QNetworkCookie.RawForm.NameAndValueOnly)
        )
        request.setAttribute(
            QNetworkRequest.Attribute.RedirectPolicyAttribute,
            QNetworkRequest.RedirectPolicy.SameOriginRedirectPolicy,
        )
        request.setTransferTimeout(10000)
        self._pending.add(key)
        reply: QNetworkReply = self._network.get(request)
        reply.finished.connect(lambda: self._download_finished(key, reply))

    def _download_finished(self, key: tuple[int, str], reply: QNetworkReply) -> None:
        self._pending.discard(key)
        active: bool = key == (self._event_year.value(), self._selector.currentData())
        try:
            if reply.error() != QNetworkReply.NetworkError.NoError:
                if active:
                    self._status.setText(
                        "Could not download the leaderboard. Verify the board ID and "
                        "that your Advent of Code account can view it. "
                        f"{reply.errorString()}"
                    )
                return
            try:
                content: bytes = bytes(reply.readAll().data())
                board: _Board = _parse_board(content)
            except (
                OSError,
                ValueError,
                TypeError,
                KeyError,
                AttributeError,
                OverflowError,
            ):
                if active:
                    self._status.setText(
                        "Advent of Code did not return leaderboard data. "
                        "Check your sign-in and board access."
                    )
                return

            cached: bool = self._write_cache(self._cache_path(*key), content)
            if active:
                self._render(board)
                if not cached:
                    self._status.setText(
                        "The leaderboard loaded, but could not be cached."
                    )
        finally:
            reply.deleteLater()

    def _write_cache(self, path: Path, content: bytes) -> bool:
        try:
            self._cache_dir.mkdir(parents=True, exist_ok=True)
        except OSError:
            return False
        cache = QSaveFile(str(path))
        return (
            cache.open(QIODevice.OpenModeFlag.WriteOnly)
            and cache.write(content) == len(content)
            and cache.commit()
        )

    def _render(self, board: _Board) -> None:
        self._owner.setText(board.owner)
        self._details.hide()
        self._status.setText(
            "" if board.ranking else "This leaderboard has no members."
        )
        year: int = self._event_year.value()
        days: range = range(1, get_nb_puzzles_per_year(year) + 1)
        now: datetime = get_now()
        released_days: int = (
            (now.day if now.month == 12 else 0) if year == now.year else len(days)
        )
        summary_headings: list[str] = ["Rank", "Name", "Score", "Stars"]
        headings: list[str] = [*summary_headings, *(str(day) for day in days)]
        self._table.clear()
        self._table.setColumnCount(len(headings))
        self._table.setHorizontalHeaderLabels(headings)
        self._table.setRowCount(len(board.ranking))
        header = self._table.horizontalHeader()
        header.setSectionResizeMode(QHeaderView.ResizeMode.Fixed)
        for column in range(len(summary_headings)):
            header.setSectionResizeMode(column, QHeaderView.ResizeMode.ResizeToContents)
        for column in range(len(summary_headings), len(headings)):
            header.resizeSection(column, header.defaultSectionSize())
            self._table.setItemDelegateForColumn(column, self._star_delegate)

        rank: int = 0
        previous_score: int | None = None
        for row, member in enumerate(board.ranking):
            if member.score != previous_score:
                rank = row + 1
                previous_score = member.score
            self._set_centered_item(row, 0, str(rank))
            name_item = QTableWidgetItem(member.name)
            name_width: int = self._table.fontMetrics().horizontalAdvance(member.name)
            name_item.setSizeHint(QSize(max(180, name_width + 16), 34))
            name_item.setToolTip(f"<qt>{escape(member.name)}</qt>")
            self._table.setItem(row, 1, name_item)
            self._set_centered_item(row, 2, str(member.score))
            self._set_centered_item(row, 3, str(member.stars))
            for column, day in enumerate(days, start=len(summary_headings)):
                self._table.setItem(
                    row, column, self._day_item(member, day, released_days)
                )

    def _day_item(
        self, member: _Member, day: int, released_days: int
    ) -> QTableWidgetItem:
        item = QTableWidgetItem()
        first, second = member.completions.get(day, (None, None))
        stars: int = int(first is not None) + int(second is not None)
        if stars or day <= released_days:
            item.setIcon(self._icons.progress_star(stars))
            status: str = STAR_LABELS[stars]
        else:
            status = "Not released"

        heading: str = f"Day {day} · {member.name}"
        lines: list[str] = [status]
        if first is not None:
            lines.append(f"Part 1   {first.astimezone():%d/%m/%Y %H:%M:%S}")
        if second is not None:
            lines.append(f"Part 2   {second.astimezone():%d/%m/%Y %H:%M:%S}")
        if first is not None and second is not None and second >= first:
            lines.append(f"Difference   {second - first}")
        details: str = "\n".join([heading, *lines])
        item.setToolTip(f"<qt>{escape(details).replace('\n', '<br>')}</qt>")
        item.setData(Qt.ItemDataRole.AccessibleTextRole, f"{heading} · {status}")
        item.setData(Qt.ItemDataRole.UserRole, details)
        return item

    def _set_centered_item(self, row: int, column: int, text: str) -> QTableWidgetItem:
        item = QTableWidgetItem(text)
        item.setTextAlignment(Qt.AlignmentFlag.AlignCenter)
        self._table.setItem(row, column, item)
        return item

    def _show_completion(self, current: QTableWidgetItem | None) -> None:
        details: str | None = (
            current.data(Qt.ItemDataRole.UserRole) if current else None
        )
        self._details.setText(details or "")
        self._details.setVisible(bool(details))
