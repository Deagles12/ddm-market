"""Contract checks for the canonical Market catalog layout and page size."""
from itertools import combinations
from pathlib import Path
import re
import unittest
import xml.etree.ElementTree as ET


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
            self.assertGreaterEqual(x, .184)
            self.assertGreaterEqual(y, .220)
            self.assertLessEqual(x + w, .659)
            self.assertLess(y + h, .752)
        for (x, y, w, h), (a, b, c, d) in combinations(cards, 2):
            self.assertTrue(x + w <= a or a + c <= x or y + h <= b or b + d <= y)


    def bounds(self, name):
        match = re.search(r"WidgetClass " + name + r"\s*\{ " + RECT, LAYOUT)
        self.assertIsNotNone(match, name)
        return tuple(map(float, match.groups()))

    def assert_separate(self, *names):
        for (a, b) in combinations(names, 2):
            x, y, w, h = self.bounds(a)
            j, k, l, m = self.bounds(b)
            self.assertTrue(
                x + w <= j or j + l <= x or y + h <= k or k + m <= y,
                f"{a} overlaps {b}",
            )

    def test_primary_zones_and_navigation_do_not_collide(self):
        self.assert_separate("CategoryPanel", "CatalogSurface", "DetailPanel", "BasketSurface", "FooterRule", "Status")
        self.assert_separate("MarketTab", "InventoryView", "FavoritesView", "OrdersTab", "OverviewTab", "Close", "Refresh", "Balance")
        self.assert_separate("Search", "ClearSearch", "Sort", "MarketFilter", "CatalogHeading", "Card0")
        self.assert_separate("Detail", "Preview", "AttachmentsToggle", "AttachmentSlotsPanel", "History", "Buy", "Sell", *[f"Metric{i}" for i in range(14)])

    def test_action_controls_fit_a_720p_window(self):
        # Normalized layout dimensions only; engine font scaling still needs runtime checking.
        _, _, root_w, root_h = self.bounds("DDMRoot")
        actions = ("CartAdd", "CartRemove", "CartClear", "CartCheckout")
        for name in (*actions, "SelectLoot", "SellBulk", "ClearSearch", "Sort", "MarketFilter"):
            _, _, w, h = self.bounds(name)
            self.assertGreater(w * root_w * 1280, 40, name)
            self.assertGreater(h * root_h * 720, 30, name)
        self.assert_separate("CartContents", "CartSummary", *actions)
        self.assert_separate("InventoryValue", "InventorySelection", "SelectLoot", "SellBulk")

    def test_primary_style_names_real_atlas_entries(self):
        styles = ET.parse(ROOT / "gui/ddm_market.styles")
        style = styles.find("./Widget[@Name='ButtonWidget']/Style[@Name='DDMPrimary']")
        self.assertIsNotNone(style)
        self.assertEqual({s.attrib["Name"] for s in style}, {"Normal", "Pushed", "Focus", "Highlight", "Disabled"})
        atlas = (ROOT / "gui/ddm_icons.imageset").read_text(encoding="ascii")
        for item in style.iter("Item"):
            self.assertIn(f'Name "{item.attrib["Image"]}"', atlas)
        self.assertIn("RefSize 256 128", atlas)


if __name__ == "__main__":
    unittest.main()
