"""Regression guard for the first promotion of hot/cold ledger files."""
from pathlib import Path
import re
import unittest


SERVER = (
    Path(__file__).resolve().parents[1] / "DDM_Market/scripts/4_World/DDMServer.c"
).read_text(encoding="utf-8")


class LedgerPromotion(unittest.TestCase):
    def test_first_promotion_does_not_delete_a_missing_target(self):
        source = SERVER.split("protected bool PromoteStaged(", 1)[1].split(
            "protected bool SplitLedger()", 1
        )[0]
        target_guard = re.search(r"if \(FileExist\(targetPath\)\)\s*\{([^{}]*)\}", source)
        self.assertIsNotNone(target_guard)
        delete = "if (!DeleteFile(targetPath)) return false;"
        self.assertEqual(source.count(delete), 1)
        self.assertIn(delete, target_guard[1])
        self.assertLess(target_guard[1].index("CopyFile(targetPath, backupPath)"), target_guard[1].index(delete))
        self.assertIn("if (!CopyFile(stagePath, targetPath)) return false;", source[target_guard.end():])


    def test_legacy_conversion_precedes_split_writes(self):
        load = SERVER.split("protected bool LoadLedger()", 1)[1].split("protected bool VerifyLedgerHot", 1)[0]
        self.assertLess(load.index("NormalizeLegacyForSplit(legacy)"), load.index("if (!SaveHot() || !SaveCold())"))
        self.assertLess(load.index("VerifyLedgerHot(m_StateHot) || !VerifyLedgerCold(m_StateCold)", load.index("NormalizeLegacyForSplit(legacy)")), load.index("if (!SaveHot() || !SaveCold())"))

    def test_single_zone_conversion_keeps_stock_counts_and_price_history(self):
        convert = SERVER.split("protected bool NormalizeLegacyForSplit", 1)[1].split("protected bool SaveJournal", 1)[0]
        self.assertIn("m_Config.Zones.Count() > 1", convert)
        self.assertIn("new DDMZoneStock(0, product.ClassName, count)", convert)
        self.assertIn("new DDMZonePricePoint(0, point.ClassName, point.Price, point.Time)", convert)
        self.assertNotIn("Math.Clamp(count", convert)

    def test_any_split_artifact_blocks_legacy_or_empty_initialization(self):
        load = SERVER.split("protected bool LoadLedger()", 1)[1].split("protected bool VerifyLedgerHot", 1)[0]
        self.assertLess(load.index("if (HasSplitLedgerEvidence()) return LoadActiveSplitLedger();"), load.index("if (FileExist(STATE))"))
        evidence = SERVER.split("protected bool HasSplitLedgerEvidence()", 1)[1].split("protected bool", 1)[0]
        for path in ("SPLIT_LEDGER_MARKER", "STATE_HOT", "STATE_COLD", "STATE_HOT_STAGE", "STATE_COLD_STAGE", "BACKUP_HOT", "BACKUP_COLD"):
            self.assertIn("FileExist(" + path + ")", evidence)

    def test_split_startup_reads_only_current_complete_pair_and_retrofits_marker(self):
        active = SERVER.split("protected bool LoadActiveSplitLedger()", 1)[1].split("protected bool", 1)[0]
        self.assertIn("LoadFile(STATE_HOT,", active)
        self.assertIn("LoadFile(STATE_COLD,", active)
        self.assertIn("VerifyLedgerHot(hot)", active)
        self.assertIn("VerifyLedgerCold(cold)", active)
        self.assertIn("EnsureSplitLedgerMarker()", active)
        self.assertIn("market locked", active)
        self.assertNotIn("LoadFile(BACKUP", active)
        self.assertNotIn("PromoteStaged(", active)

    def test_irrelevant_legacy_backup_does_not_block_valid_split_ledger(self):
        self.assertNotIn("if (!FileExist(STATE) && FileExist(BACKUP))", SERVER)
        load = SERVER.split("protected bool LoadLedger()", 1)[1].split("protected bool HasSplitLedgerEvidence()", 1)[0]
        self.assertLess(load.index("HasSplitLedgerEvidence()"), load.index("FileExist(BACKUP) || FileExist(STATE_STAGE)"))

    def test_marker_precedes_initial_split_write(self):
        load = SERVER.split("protected bool LoadLedger()", 1)[1].split("protected bool VerifyLedgerHot", 1)[0]
        self.assertLess(load.index("EnsureSplitLedgerMarker()", load.index("if (FileExist(STATE))")), load.index("if (!SaveHot() || !SaveCold())"))


if __name__ == "__main__":
    unittest.main()
