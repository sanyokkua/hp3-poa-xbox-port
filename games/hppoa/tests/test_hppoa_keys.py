# SPDX-License-Identifier: MIT
# Copyright (c) 2026 sanyokkua and contributors
"""The Controls table of games/hppoa/options.cpp: no default key on two buttons (Enter on A and Start would act and
open the pause menu at once), and every text fits the panel's column (129 of 960 points in a small window, about 17
letters). The arrows are the D-pad and the left stick."""
import re
import unittest
from pathlib import Path

SRC = Path(__file__).resolve().parents[1] / "options.cpp"
ROW = re.compile(r'\{(XB_\w+), "([^"]*)", "([^"]*)", (?:nullptr|"([^"]*)")\}')


class Keys(unittest.TestCase):
    def setUp(self):
        table = SRC.read_text().split("g_controls[] = {", 1)[1].split("\n};", 1)[0]
        self.rows = [m.groups() for m in map(ROW.search, table.splitlines()) if m]
        self.assertEqual(len(self.rows), table.count("{XB_"))

    def test_no_key_on_two_buttons(self):
        seen = {}
        for control, _, keys, other in self.rows:
            if control.startswith("XB_LSTICK"):
                continue
            for key in keys.split("|") + (other.split("|") if other else []):
                self.assertNotIn(key, seen, f"{key} is on {control} and {seen.get(key)}")
                seen[key] = control
        self.assertEqual((seen["Return"], seen["Keypad Enter"], seen["P"]), ("XB_A", "XB_A", "XB_START"))

    def test_texts_fit(self):
        for control, text, _, _ in self.rows:
            self.assertTrue(0 < len(text) <= 17, f"{control}: {text!r} has {len(text)} letters")

    def test_help_names_the_start_key(self):
        self.assertIn("P is Start: it passes the title screen and pauses", SRC.read_text())


if __name__ == "__main__":
    unittest.main()
