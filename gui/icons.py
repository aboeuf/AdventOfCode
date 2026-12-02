"""Load the icons shared by the Advent of Code interface."""

import os

from PySide6.QtGui import QIcon

from gui.paths import ICONS_DIR


class Icons(dict):
    def __init__(self):
        super().__init__()
        for filename in os.listdir(ICONS_DIR):
            self[filename.split(".")[0]] = QIcon(os.path.join(ICONS_DIR, filename))

    def progress_star(self, stars: int) -> QIcon:
        """
        Return the shared progress icon for a puzzle day.

        Args:
            stars: Number of parts completed, from zero to two.

        Returns:
            The red, orange, or green star for that completion count.
        """
        return self[("red_star", "orange_star", "green_star")[stars]]
