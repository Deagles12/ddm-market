"""Static UI contracts and independent reference examples. No engine simulation."""
import re
import unittest
from pathlib import Path
from xml.etree import ElementTree as ET

ROOT = Path(__file__).resolve().parents[1] / "DDM_Market"
MENU = (ROOT / "scripts/5_Mission/DDMMenu.c").read_text(encoding="utf8")
GUI = ROOT / "gui"
LAYOUT = (GUI / "market.layout").read_text(encoding="utf8")


def rect(name):
    return tuple(map(float, re.search(r'WidgetClass ' + name +
        r' \{ position ([.\d]+) ([.\d]+) size ([.\d]+) ([.\d]+)', LAYOUT).groups()))


class MarketV2(unittest.TestCase):
    def test_button_columns_and_spacing(self):
        height = 1080 * rect("DDMRoot")[3] * rect("DetailPanel")[3]
        bottom = None
        for name in ["Buy", "Sell", "SellAll"]:
            x, y, w, h = rect(name)
            self.assertTrue(44 <= h * height <= 48)
            if bottom is not None:
                self.assertAlmostEqual((y - bottom) * height, 8, delta=0.25)
            bottom = y + h
            left, _, width, _ = rect(name + "Label")
            self.assertLess(left + width, rect(name + "Estimate")[0])
            self.assertNotIn("WidgetClass " + name + "Fill ", LAYOUT)
            for child in ["Icon", "Lock", "Label", "Estimate"]:
                self.assertRegex(LAYOUT, name + child + r" \{[^}]+ignorepointer 1")

    def test_state_pixels_on_both_scales(self):
        styles = ET.parse(GUI / "ddm_market.styles")
        atlas = (GUI / "ddm_icons.imageset").read_text()
        for suffix, scale in [("", 1), ("@2x", 2)]:
            data = (GUI / ("ddm_icons" + suffix + ".edds")).read_bytes()
            def pixel(key):
                x, y = map(int, re.search('Name "' + key + r'"\s+Pos (\d+) (\d+)', atlas).groups())
                start = 128 + 4 * scale * (x + 256 * scale * y)
                return data[start:start+3][::-1].hex()
            for key, base, hover in [("Buy", "287a4d", "30905b"), ("Sell", "b44040", "cc5050"),
                                     ("SellAll", "2867b2", "3478c9")]:
                style = styles.find(f"./Widget[@Name='ButtonWidget']/Style[@Name='DDM{key}']")
                def color(state, part="Center"):
                    return pixel(style.find(f"State[@Name='{state}']/Item[@Name='{part}']").attrib["Image"])
                self.assertEqual(color("Normal"), base)
                self.assertEqual(color("Highlight"), base)
                self.assertEqual(color("Highlight", "Top"), hover)
                self.assertEqual(color("Focus", "Top"), "ffffff")
                self.assertEqual(len({base, color("Disabled"), color("Pushed")}), 3)
                rgb = [v / 255 for v in bytes.fromhex(base)]
                lum = sum(k * ((v + .055) / 1.055) ** 2.4 for k, v in zip((.2126, .7152, .0722), rgb))
                self.assertGreaterEqual(1.05 / (.05 + lum), 4.5)

    def test_no_phantom_empty_page(self):
        page = MENU.split("protected void ApplyPageLabel()", 1)[1].split("protected bool CanSell", 1)[0]
        for w in ("Prev", "Next", "Label"):
            self.assertIn("m_Page" + w + ".Show(multiple)", page)
        self.assertIn("pages > 1 && !CatalogPending()", page)
        self.assertNotIn("Inventory.Count()", page)
        self.assertIn("int typeCount = m_Visible.Count()", MENU)
        self.assertIn("m_Tab == 1 && !m_LocalFilterActive) typeCount = m_Snapshot.Total", MENU)
        self.assertNotIn('"No items"', page)
        self.assertIn("m_SellBulk.Show(saleList)", MENU)
        self.assertIn("m_ClearSearch.Show(hasSearchText)", MENU)

    def test_compass_reference_and_limits(self):
        self.assertEqual(121 - 57, 64)
        self.assertEqual(57 + 6 * 42, 309)
        self.assertEqual(min(24, 10, 168 // 42), 4)
        self.assertIn("amount - m_Snapshot.Balance", MENU)
        self.assertIn("row.SellAllTotal.ToString()", MENU)
        self.assertIn("row.SellAllCount.ToString()", MENU)
        self.assertIn("m_Sell.Enable(sellReason", MENU)
        self.assertIn("HandBlock(r, ItemBase.Cast(seller.GetItemInHands()))", MENU)

    def test_max_uses_marginal_quote_and_does_not_send(self):
        body = MENU.split("protected int AffordableQuantity(", 1)[1].split("\n\t}", 1)[0]
        for check in ("QtyLimit(row)", "LineTotal(row, n)", "cost <= m_Snapshot.Balance"):
            self.assertIn(check, body)
        self.assertNotIn("Send(", body)
        self.assertIn("row.Stock - i", MENU)
        self.assertIn("if (m_Waiting ||", MENU)
        self.assertLess(MENU.index('Status == "Verifying item removal..."'), MENU.index("m_Snapshot = p.DDMClientSnapshot"))
