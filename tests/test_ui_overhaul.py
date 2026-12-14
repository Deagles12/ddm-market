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
    def test_layout_palette_and_feed_hierarchy(self):
        # All explicit widget tints use design tokens, including the subdued rules.
        allowed = {"111315", "191C1F", "22262A", "30353A", "3D4349",
                   "F0F1F2", "A3ABB4", "D5A15D", "2867B2", "FFFFFF"}
        for channels in re.findall(r"color ([.\d]+) ([.\d]+) ([.\d]+) 1\b", LAYOUT):
            rgb = "".join(f"{round(float(channel) * 255):02X}" for channel in channels)
            self.assertIn(rgb, allowed)
        self.assert_separate("BulletinTitle", "BulletinSubtitle", "BulletinStat", "BulletinStatLabel")
        self.assert_separate("BulletinTitle", "BulletinRule", "BulletinSection")
        self.assert_separate(*("Contract" + column + "0" for column in
                               ("Name", "Progress", "People", "Time", "Bonus")))
        self.assertNotRegex(LAYOUT, r"ImageWidgetClass (North|South|East) \{")
        self.assertRegex(LAYOUT, r"ButtonWidgetClass SellAll [^\n]*style DDMSellAll")

    def test_selected_card_check_contrasts_with_amber_badge(self):
        marks = re.findall(r"ImageWidgetClass Tick [^}]+", LAYOUT)
        self.assertEqual(len(marks), 24)
        self.assertTrue(all('image:check" color 0.066667 0.074510 0.082353 1' in mark for mark in marks))

    def test_blank_catalog_explains_recovery_and_suppresses_trade_actions(self):
        menu = (ROOT / "scripts/5_Mission/DDMMenu.c").read_text(encoding="utf-8")
        self.assertIn("TextWidgetClass EmptyCatalogHint", LAYOUT)
        self.assertIn("Clear search or choose another category.", menu)
        self.assertIn('countLabel = "1 item type";', menu)
        for name in ("m_CartStage", "m_Buy", "m_Sell", "m_SellAll"):
            self.assertIn(f"{name}.Show(hasSelection)", menu)
        self.assertIn("m_Favorite.Show(hasSelection && m_Snapshot && m_Snapshot.Favorites)", menu)

    def test_bulletin_titles_split_on_the_full_wire_separator(self):
        menu = (ROOT / "scripts/5_Mission/DDMMenu.c").read_text(encoding="utf-8")
        method = menu.split("protected void ReadBulletinNotice(", 1)
        self.assertEqual(len(method), 2, "Overview has no dedicated parser")
        parser = method[1].split("protected void PaintTraderFeed()", 1)[0]
        self.assertIn('line.IndexOf(" | ")', parser)
        self.assertIn('fields.IndexOf(" | ")', parser)
        self.assertIn('line.Substring(split + 3,', parser)
        self.assertNotIn('.Split(', parser)
        self.assertIn('unitSlots == "1 slots"', parser)

    def test_page_size_matches_cards_and_bindings(self):
        page_size = int(re.search(r"\bMAX_ROWS\s*=\s*(\d+);", PROTOCOL)[1])
        self.assertEqual(page_size, 24)
        indexes = [int(n) for n in re.findall(r"ButtonWidgetClass Card(\d+)\s*\{", LAYOUT)]
        self.assertEqual(indexes, list(range(page_size)))
        for name in (r"Card(\d+)Active", r"CardTitle(\d+)", r"CardPrice(\d+)"):
            self.assertEqual([int(n) for n in re.findall(r"WidgetClass " + name + r"\s*\{", LAYOUT)], indexes)

        self.assertEqual(len(re.findall(r"ItemPreviewWidgetClass CardPreview\s*\{", LAYOUT)), page_size)
        self.assertNotRegex(LAYOUT, r"CardGlyph\d+[^\n]+visible 1")

    def test_native_fallback_fits_six_by_four_without_overlap(self):
        cards = [
            tuple(map(float, m))
            for m in re.findall(r"ButtonWidgetClass Card\d+\s*\{ " + RECT, LAYOUT)
        ]
        self.assertEqual(len({c[0] for c in cards}), 6)
        self.assertEqual(len({c[1] for c in cards}), 4)
        left, top, width, height = self.bounds("CatalogSurface")
        _, nav_y, _, _ = self.bounds("Next")
        for x, y, w, h in cards:
            self.assertGreaterEqual(x, left)
            self.assertGreaterEqual(y, top)
            self.assertLessEqual(x + w, left + width)
            self.assertLess(y + h, min(top + height, nav_y))
        for (x, y, w, h), (a, b, c, d) in combinations(cards, 2):
            self.assertTrue(x + w <= a or a + c <= x or y + h <= b or b + d <= y)


    def bounds(self, name):
        match = re.search(r"WidgetClass " + name + r"\s*\{ " + RECT, LAYOUT)
        self.assertIsNotNone(match, name)
        x, y, w, h = map(float, match.groups())
        end_of_line = LAYOUT.index("\n", match.end())
        if "vexactsize 1" in LAYOUT[match.end():end_of_line]:
            # Convert engine-pixel constraints to fractions of the 720p root.
            h /= self.bounds("DDMRoot")[3] * 720
        return x, y, w, h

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
        self.assert_separate("Search", "ClearSearch", "Sort", "MarketFilter", "CatalogTitle", "CatalogCount", "Card0")
        # Specs children use the DetailSpecs coordinate space, not the Inspector's.
        self.assert_separate("Detail", "Preview", "AttachmentsToggle", "TradeSummary", "StatsToggle", "History", "Buy", "Sell", "SellAll", "SellAllHint")
        self.assert_separate(*[f"Metric{i}" for i in range(14)])
        menu = (ROOT / "scripts/5_Mission/DDMMenu.c").read_text(encoding="utf-8")
        _, top, _, normal_height = self.bounds("Preview")
        _, shelf, _, shelf_height = self.bounds("AttachmentSlotsPanel")
        attachment_height = float(re.search(r"if \(attachmentShelf\) previewHeight = ([\d.]+)", menu)[1])
        stats_height = float(re.search(r"if \(m_ShowStats\) previewHeight = ([\d.]+)", menu)[1])
        self.assertLessEqual(top + attachment_height, shelf)
        self.assertLessEqual(shelf + shelf_height, self.bounds("TradeSummary")[1])
        self.assertLessEqual(top + normal_height, self.bounds("TradeSummary")[1])
        self.assertLessEqual(top + stats_height, self.bounds("DetailSpecs")[1])
        self.assert_separate("DetailSpecs", "StatsToggle", "History")
        self.assertIn("bool attachmentShelf = !m_ShowStats", menu)
        self.assertIn("m_AttachmentSlotsPanel.Show(attachmentShelf)", menu)
        for i in range(14):
            x, y, w, h = self.bounds(f"Metric{i}")
            self.assertLessEqual(x + w, 1.001)
            self.assertLessEqual(y + h, 1.001)
        self.assertEqual(len(re.findall(r"TextWidgetClass MetricLabel\s*\{", LAYOUT)), 14)

    def test_action_controls_fit_a_720p_window(self):
        # Normalized layout dimensions only; engine font scaling still needs runtime checking.
        _, _, root_w, root_h = self.bounds("DDMRoot")
        actions = ("CartClear", "CartCheckout")
        for name in (*actions, "SelectLoot", "SellBulk", "ClearSearch", "Sort", "MarketFilter"):
            _, _, w, h = self.bounds(name)
            self.assertGreater(w * root_w * 1280, 40, name)
            self.assertGreater(h * root_h * 720, 30, name)
        self.assert_separate("CartContents", "CartSummary", *actions)
        self.assert_separate("CartRemove", "CartQuantity", "CartAdd", "CartMax", "CartStage", "Buy", "Sell", "SellAll")
        _, _, panel_w, panel_h = self.bounds("DetailPanel")
        for name in ("CartRemove", "CartAdd"):
            _, _, w, h = self.bounds(name)
            self.assertGreaterEqual(w * root_w * panel_w * 1280, 32, name)
            self.assertGreaterEqual(h * root_h * panel_h * 720, 30, name)
        self.assertLessEqual(self.bounds("CartRemove")[0], self.bounds("CartQuantity")[0])
        self.assertLessEqual(self.bounds("CartQuantity")[0], self.bounds("CartAdd")[0])
        self.assert_separate("InventoryValue", "InventorySelection", "SelectLoot", "SellBulk")

    def test_visual_assets_keep_alpha_and_nonwhite_card_hover(self):
        self.assertEqual(len(re.findall(r"ButtonWidgetClass Card\d+[^\n]+style DDMCard", LAYOUT)), 24)
        self.assertRegex(LAYOUT, r'ImageWidgetClass CartGlyph[^\n]+mode blend "src alpha" 1')
        styles = ET.parse(ROOT / "gui/ddm_market.styles")
        card = styles.find("./Widget[@Name='ButtonWidget']/Style[@Name='DDMCard']")
        self.assertIsNotNone(card)
        palettes = {state.attrib["Name"]: state.find("./Item[@Name='Center']").attrib["Image"] for state in card}
        self.assertEqual(palettes["Highlight"], "fill_hover")
        self.assertEqual(palettes["Pushed"], "fill_active")
        self.assertEqual(palettes["Disabled"], "fill_disabled")
        atlas = (ROOT / "gui/ddm_icons.imageset").read_text(encoding="ascii")
        self.assertIn("mpix 2", atlas)
        self.assertIn("DDM_Market/gui/ddm_icons@2x.edds", atlas)
        self.assertTrue((ROOT / "gui/ddm_icons@2x.edds").is_file())

    def test_primary_style_names_real_atlas_entries(self):
        styles = ET.parse(ROOT / "gui/ddm_market.styles")
        style = styles.find("./Widget[@Name='ButtonWidget']/Style[@Name='DDMPrimary']")
        self.assertIsNotNone(style)
        self.assertEqual({s.attrib["Name"] for s in style}, {"Normal", "Pushed", "Focus", "Highlight", "Disabled"})
        atlas = (ROOT / "gui/ddm_icons.imageset").read_text(encoding="ascii")
        for item in style.iter("Item"):
            self.assertIn(f'Name "{item.attrib["Image"]}"', atlas)
        self.assertIn("RefSize 256 256", atlas)


if __name__ == "__main__":
    unittest.main()
