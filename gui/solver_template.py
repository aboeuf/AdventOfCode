"""Create and register starter C++ solvers in the project source tree."""

import re
from itertools import groupby
from pathlib import Path

from PySide6.QtCore import QIODevice, QLockFile, QSaveFile


def solver_source(cpp_dir: Path, year: int, day: int) -> Path:
    """
    Return the source path for a solver.

    Args:
        cpp_dir: The project's cpp_solvers directory.
        year: Advent of Code event year.
        day: Puzzle day within the event.

    Returns:
        The path of the solver implementation, whether or not it exists.
    """
    return cpp_dir / "src" / str(year) / f"solver_{year}_{day:02d}.cpp"


def create_solver(cpp_dir: Path, year: int, day: int) -> Path:
    """
    Create a solver template and add it to the build and runtime registry.

    Args:
        cpp_dir: The project's cpp_solvers directory.
        year: Advent of Code event year.
        day: Puzzle day within the event.

    Returns:
        The path of the generated C++ source file.

    Raises:
        OSError: A source already exists, or the files could not be updated.
        ValueError: A registration already exists or a file layout is unsupported.
    """
    lock = QLockFile(str(cpp_dir / ".solver-template.lock"))
    if not lock.tryLock(0):
        raise OSError("Could not lock the solver directory for editing.")
    try:
        return _create_solver(cpp_dir, year, day)
    finally:
        lock.unlock()


def _create_solver(cpp_dir: Path, year: int, day: int) -> Path:
    source: Path = solver_source(cpp_dir, year, day)
    if source.exists():
        raise FileExistsError(f"A solver source already exists at {source}")

    cmake_file: Path = cpp_dir / "CMakeLists.txt"
    header_file: Path = cpp_dir / "include" / "solvers.hpp"
    registry_file: Path = cpp_dir / "src" / "aoc.cpp"
    symbol: str = source.stem
    puzzle_namespace: str = f"puzzle_{year}_{day:02d}"
    declaration: str = f"Result {symbol}(const std::string &input);"
    relative_source: str = source.relative_to(cpp_dir).as_posix()
    original: dict[Path, str] = {
        path: path.read_text(encoding="utf-8")
        for path in (cmake_file, header_file, registry_file)
    }
    if (
        relative_source in original[cmake_file]
        or symbol in original[header_file]
        or symbol in original[registry_file]
    ):
        raise ValueError(f"{symbol} already has a registration in the source tree.")
    updated: dict[Path, str] = {
        cmake_file: _sort_solver_lines(
            original[cmake_file],
            r"    src/\d{4}/solver_\d{4}_\d{2}\.cpp",
            f"    {relative_source}",
        ),
        header_file: _sort_solver_lines(
            original[header_file],
            r"Result solver_\d{4}_\d{2}\([^\n]*\);",
            declaration,
            group_years=True,
        ),
        registry_file: _register(original[registry_file], year, day, symbol),
    }
    source.parent.mkdir(parents=True, exist_ok=True)
    applied: list[Path] = []
    created: bool = False
    try:
        with source.open("x", encoding="utf-8") as file:
            created = True
            file.write(f"""#include <solvers.hpp>

namespace {puzzle_namespace} {{

class Mock {{
public:
  Mock(const std::string &input) {{
    const auto lines = aoc::splitLines(input);
    m_nb_lines = std::size(lines);
  }}

  std::size_t nbLines() const {{ return m_nb_lines; }}

private:
  std::size_t m_nb_lines;
}};

}} // namespace {puzzle_namespace}

namespace aoc {{

Result {symbol}(const std::string &input) {{
  const auto mock = {puzzle_namespace}::Mock(input);
  auto res = Result("template implementation");
  res.part_one_solution = std::to_string(mock.nbLines());
  res.part_two_solution = std::to_string(mock.nbLines());
  return res;
}}

}} // namespace aoc
""")
        for path, content in updated.items():
            if path.read_text(encoding="utf-8") != original[path]:
                raise OSError(f"{path.name} changed while creating the solver.")
            _save(path, content)
            applied.append(path)
    except OSError as error:
        try:
            for path in reversed(applied):
                if path.read_text(encoding="utf-8") != updated[path]:
                    raise OSError(f"{path.name} changed during rollback.")
                _save(path, original[path])
            if created:
                source.unlink()
        except OSError as rollback_error:
            raise OSError(
                f"{error} Could not roll back all changes: {rollback_error}"
            ) from error
        raise
    return source


def _sort_solver_lines(
    text: str, pattern: str, addition: str, *, group_years: bool = False
) -> str:
    matches: list[re.Match[str]] = list(re.finditer(rf"(?m)^{pattern}$", text))
    if not matches:
        raise ValueError("Could not find the solver list.")
    start: int = matches[0].start()
    end: int = matches[-1].end()
    if re.sub(rf"(?m)^{pattern}$", "", text[start:end]).strip():
        raise ValueError("Unexpected text between solver entries.")

    entries: list[str] = sorted([addition, *(match[0] for match in matches)])
    if group_years:
        entries_by_year = groupby(entries, key=lambda line: line.split("_")[1])
        ordered: str = "\n\n".join("\n".join(group) for _, group in entries_by_year)
    else:
        ordered = "\n".join(entries)
    return text[:start] + ordered + text[end:]


def _register(text: str, year: int, day: int, symbol: str) -> str:
    opening: str = (
        "const auto solvers = std::unordered_map<int, std::unordered_map<int, Solver>>{"
    )
    before, _, suffix = text.partition(opening)
    body, closing, after = suffix.partition("};")
    if not closing:
        raise ValueError("Could not find the C++ solver registry.")

    day_pattern: str = r"\{\s*(\d+)\s*,\s*(solver_\d{4}_\d{2})\s*\}"
    year_pattern: str = (
        rf"\{{\s*(\d{{4}})\s*,\s*\{{((?:\s*{day_pattern}\s*,?)+)\}}\s*\}}"
    )
    if re.sub(year_pattern, "", body).strip(" ,\t\n"):
        raise ValueError("Unexpected text in the C++ solver registry.")

    solvers: dict[int, dict[int, str]] = {}
    for event in re.finditer(year_pattern, body):
        event_year: int = int(event[1])
        entries: list[tuple[str, str]] = re.findall(day_pattern, event[2])
        days: dict[int, str] = {int(number): name for number, name in entries}
        if event_year in solvers or len(days) != len(entries):
            raise ValueError(
                f"Duplicate entries in the C++ solver registry for {event_year}."
            )
        solvers[event_year] = days
    days = solvers.setdefault(year, {})
    if day in days:
        raise ValueError(f"A C++ solver is already registered for {year} day {day}.")
    days[day] = symbol

    events: list[str] = []
    for event_year, days in sorted(solvers.items()):
        day_entries: list[str] = [
            f"{{{number}, {name}}}" for number, name in sorted(days.items())
        ]
        separator: str = ", " if len(day_entries) <= 2 else ",\n      "
        gap: str = " " if len(day_entries) <= 2 else "\n     "
        events.append(f"    {{{event_year},{gap}{{{separator.join(day_entries)}}}}}")
    return before + opening + "\n" + ",\n".join(events) + closing + after


def _save(path: Path, text: str) -> None:
    content: bytes = text.encode("utf-8")
    file = QSaveFile(str(path))
    if (
        not file.open(QIODevice.OpenModeFlag.WriteOnly)
        or file.write(content) != len(content)
        or not file.commit()
    ):
        raise OSError(f"Could not update {path.name}. {file.errorString()}")
