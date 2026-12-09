"""Contract checks for the canonical Market catalog layout and page size."""
from itertools import combinations
from pathlib import Path
import re
import unittest


ROOT = Path(__file__).resolve().parents[1] / "DDM_Market"
LAYOUT = (ROOT / "gui/market.layout").read_text(encoding="utf-8")
PROTOCOL = (ROOT / "scripts/3_Game/DDMData.c").read_text(encoding="utf-8")
RECT = r"position ([\d.]+) ([\d.]+) size ([\d.]+) ([\d.]+)"


class CatalogDensity(unittest.TestCase):
    def test_page_size_matches_cards_and_bindings(self):
        page_size = int(re.search(r"\bMAX_ROWS\s*=\s*(\d+);", PROTOCOL)[1])
        self.assertEqual(page_size, 12)
        indexes = [int(n) for n in re.findall(r"ButtonWidgetClass Card(\d+)\s*\{", LAYOUT)]
        self.assertEqual(indexes, list(range(page_size)))
        for name in (r"Card(\d+)Active", r"CardGlyph(\d+)", r"CardTitle(\d+)", r"CardPrice(\d+)"):
            self.assertEqual([int(n) for n in re.findall(r"WidgetClass " + name + r"\s*\{", LAYOUT)], indexes)

    def test_cards_fit_three_by_four_without_overlap(self):
        cards = [
            tuple(map(float, m))
            for m in re.findall(r"ButtonWidgetClass Card\d+\s*\{ " + RECT, LAYOUT)
        ]
        self.assertEqual(len({c[0] for c in cards}), 3)
        self.assertEqual(len({c[1] for c in cards}), 4)
        for x, y, w, h in cards:
            self.assertGreaterEqual(x, .154)
            self.assertGreaterEqual(y, .175)
            self.assertLessEqual(x + w, .682001)
            self.assertLess(y + h, .795)
        for (x, y, w, h), (a, b, c, d) in combinations(cards, 2):
            self.assertTrue(x + w <= a or a + c <= x or y + h <= b or b + d <= y)


if __name__ == "__main__":
    unittest.main()
