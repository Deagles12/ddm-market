"""Offline editor acceptance contracts. Actual placement runs in DayZ."""
import re
import unittest
from pathlib import Path
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1] / 'DDM_Market'
SERVER = (ROOT / 'scripts/4_World/DDMServer.c').read_text(encoding='utf-8')
NET = (ROOT / 'scripts/4_World/DDMEditorPlayer.c').read_text(encoding='utf-8')
UI = (ROOT / 'scripts/5_Mission/DDMEditorMenu.c').read_text(encoding='utf-8')
LAYOUT = (ROOT / 'gui/editor.layout').read_text(encoding='utf-8')


class MarketEditor(unittest.TestCase):
    def test_bindable_editor_and_layout(self):
        inputs = ET.parse(ROOT / 'inputs.xml')
        self.assertIsNotNone(inputs.find(".//actions/input[@name='UADDMOpenEditor']"))
        self.assertEqual(inputs.find(".//preset/input[@name='UADDMOpenEditor']/btn").get('name'), 'kF7')
        for widget in re.findall(r'FindAnyWidget\("([^"]+)"\)', UI):
            self.assertIn('WidgetClass '+widget+' {', LAYOUT)
        self.assertEqual(LAYOUT.count('{'), LAYOUT.count('}'))

    def test_editor_checks_identity_before_mutation(self):
        handler = SERVER.split('void EditorHandle(', 1)[1].split('protected void EditorReply', 1)[0]
        self.assertLess(handler.index('EditorAuthorized(player, sender)'), handler.index('EditorCapture('))
        auth = SERVER.split('bool EditorAuthorized(', 1)[1].split('protected bool EditorModel', 1)[0]
        self.assertIn('sender.GetId() != player.GetIdentity().GetId()', auth)
        self.assertIn('sender.GetPlainId()', auth)
        self.assertIn('m_EditorAdmins.SteamIDs.Find(id)', auth)
        self.assertIn('m_DDMEditorRequestTime', NET)

    def test_capture_then_delayed_clearance(self):
        self.assertIn('draft.Position = player.GetPosition()', SERVER)
        self.assertIn('facing[1] = 0', SERVER)
        self.assertIn('draft.Due = now + 10000', SERVER)
        self.assertIn('draft.Until = now + 120000', SERVER)
        self.assertIn('vector.Distance(player.GetPosition(), draft.Position) < 3', SERVER)
        self.assertIn('!EditorSpaceClear(draft.Position, draft.Candidate.Id)', SERVER)
        self.assertIn('m_EditorDrafts.Get(draft.Owner) != draft', SERVER)

    def test_independent_trader_quote_revision_and_price_floor(self):
        self.assertIn('player.DDMQuoteZoneRevision != EditorZoneRevision(zone)', SERVER)
        self.assertIn('rule.BuyPrice < product.BuyFloor()', SERVER)
        self.assertIn('Math.Min(basePrice, rule.SellPrice)', SERVER)
        self.assertIn('EditorCapacity(zone, product)', SERVER)

    def test_catalog_append_uses_existing_recovery_journal(self):
        operation = SERVER.split('bool EditorRegisterProduct(', 1)[1].split('protected DDMTraderRule', 1)[0]
        self.assertLess(operation.index('BeginEntry("EDITOR CATALOG ADD'), operation.index('SaveFile(EDITOR_ITEMS, catalog'))
        self.assertLess(operation.index('m_State.ZoneStocks.Insert'), operation.index('Finish("EDITOR")'))
        self.assertNotIn('DeleteSafe()', operation)


if __name__ == '__main__':
    unittest.main()
