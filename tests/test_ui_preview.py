"""Host-side contracts for the client inspector. Not an engine rendering test."""
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1] / "DDM_Market"
MENU = (ROOT / "scripts/5_Mission/DDMMenu.c").read_text(encoding="utf8")
LAYOUT = (ROOT / "gui/market.layout").read_text(encoding="utf8")


def bounds(name):
    m = re.search(r"WidgetClass " + name + r" \{ position ([.\d]+) ([.\d]+) size ([.\d]+) ([.\d]+)", LAYOUT)
    return tuple(map(float, m.groups()))


class PreviewContract(unittest.TestCase):
    def test_runtime_geometry_is_confined_to_inspector(self):
        x, y, width, height = bounds("Preview")
        self.assertIn(f"m_Preview.SetPos({x}, {y}, false);", MENU)
        self.assertIn(f"m_Preview.SetSize({width}, height, true);", MENU)
        self.assertEqual(MENU.count("m_Preview.SetSize("), 1)
        self.assertEqual(MENU.count("m_Preview.SetPos("), 1)
        _, top, _, title_height = bounds("Detail")
        self.assertLessEqual(top + title_height, y)
        for button in ("TryOn", "AttachmentsToggle"):
            self.assertLessEqual(x + width, bounds(button)[0])
        normal, stats, shelf = map(float, re.findall(r"previewHeight = ([.\d]+);", MENU))
        self.assertEqual(normal, height)
        for h, obstacle in [(normal, "TradeSummary"), (stats, "DetailSpecs"), (shelf, "AttachmentSlotsPanel")]:
            self.assertLessEqual(y + h, bounds(obstacle)[1])

    def test_card_queue_rewinds_on_change_and_does_not_rescan_idle_cards(self):
        queue = MENU.split("protected void QueueCardPreview", 1)[1].split("protected bool Supports", 1)[0]
        load = MENU.split("protected void LoadNextCardPreview", 1)[1].split("protected EntityAI CreateLocalPreview", 1)[0]
        self.assertIn("index < m_NextCardPreview) m_NextCardPreview = index;", queue)
        self.assertIn("while (m_NextCardPreview < m_CardPreviews.Count())", load)
        self.assertLess(load.index("m_NextCardPreview++;"), load.index("continue;"))
        self.assertIn("m_NextCardPreview = m_CardPreviews.Count();", MENU)

    def test_try_on_resets_native_view_and_checks_inventory(self):
        toggle = MENU.split("protected void ToggleTryOn", 1)[1].split("protected bool IsClothing", 1)[0]
        self.assertIn("!m_TryOnEntity.GetInventory() ||", toggle)
        self.assertIn("m_Preview.SetView(m_TryOnEntity.GetViewIndex());", toggle)
