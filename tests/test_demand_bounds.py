"""Offline validation and source contracts; not a DayZ runtime test."""
import json
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
from check_config import validate


class EffectiveBounds(unittest.TestCase):
    def config(self, **overrides):
        cfg = json.loads((ROOT / 'examples/Config.json').read_text(encoding='utf-8-sig'))
        cfg['Products'][0].update(BaseBuy=80, MinBuy=0, MaxBuy=0)
        cfg['Products'][0].update(overrides)
        return cfg

    def test_static_bounds_use_full_and_empty_stock(self):
        for update in (dict(MinBuy=101), dict(MaxBuy=59)):
            self.assertTrue(any('price bounds' in e for e in validate(self.config(**update))))
        self.assertEqual([], validate(self.config(MinBuy=100)))
        self.assertEqual([], validate(self.config(MaxBuy=60)))

    def test_dynamic_floor_must_be_at_least_two(self):
        cfg = self.config(BaseBuy=10)
        cfg.update(DynamicDemand=True, Demand={'MinPercent': 10})
        self.assertTrue(any('price bounds' in e for e in validate(cfg)))
        cfg['Products'][0]['MinBuy'] = 2
        self.assertEqual([], validate(cfg))

    def test_dynamic_ceiling_defaults_and_rounding(self):
        cfg = self.config(BaseBuy=81, MinBuy=142)
        cfg['DynamicDemand'] = True
        self.assertTrue(any('price bounds' in e for e in validate(cfg)))
        cfg['Products'][0]['MinBuy'] = 141
        self.assertEqual([], validate(cfg))
        cfg['Demand'] = {'MaxPercent': 125}
        self.assertTrue(any('price bounds' in e for e in validate(cfg)))

    def test_zone_stock_override_sentinels_and_limits(self):
        cfg = self.config()
        zone = dict(Name='Market', Position=[10, 1, 10], Radius=8)
        cfg['Zones'] = [zone]
        for capacity, stock in ((0, -1), (10000, 10000)):
            zone.update(CapacityOverride=capacity, InitialStockOverride=stock)
            self.assertEqual([], validate(cfg))
        for capacity, stock in ((-1, 0), (10001, 0), (0, -2), (0, 10001), (True, 0)):
            zone.update(CapacityOverride=capacity, InitialStockOverride=stock)
            self.assertTrue(validate(cfg))

    def test_invalid_fields_report_errors_without_arithmetic(self):
        cfg = self.config(BaseBuy=None, MinBuy=[])
        cfg.update(DynamicDemand=True, Demand={'MinPercent': '75'}, Radius=10**400)
        self.assertIn('Invalid Radius', validate(cfg))
        cfg = self.config()
        cfg['Version'] = True
        self.assertTrue(validate(cfg))


class DemandStock(unittest.TestCase):
    def test_global_stock_signal_saturates_without_changing_ledger(self):
        server = (ROOT / 'DDM_Market/scripts/4_World/DDMServer.c').read_text(encoding='utf-8')
        refresh = server.split('protected bool RefreshDemand()', 1)[1].split('protected bool EnsureCommunityOrder', 1)[0]
        self.assertIn('DemandStock(product)', refresh)
        helper = server.split('protected int DemandStock(', 1)[1].split('\n  }', 1)[0]
        self.assertIn('GetZoneStock(', helper)
        self.assertNotIn('.Find(', helper)
        self.assertIn('return product.Capacity;', helper)
        for capacity in (1, 20, 10000):
            for zones in (1, 2, 64):
                for count in (0, capacity // 4, capacity // 2, capacity):
                    stock = min(capacity, count * zones)
                    scarcity = 100 - stock * 100 // capacity
                    self.assertTrue(0 <= scarcity <= 100)
                    if count * zones <= capacity:
                        self.assertEqual(scarcity, 100 - count * zones * 100 // capacity)

    def test_observe_trade_and_refresh_share_zone_zero_fallback(self):
        server = (ROOT / 'DDM_Market/scripts/4_World/DDMServer.c').read_text(encoding='utf-8')
        observe = server.split('protected void ObserveTrade(', 1)[1].split('\n  }', 1)[0]
        self.assertIn('DemandStock(product)', observe)
        self.assertIn('Math.Max(1, m_Config.Zones.Count())', server.split('protected int DemandStock(', 1)[1].split('\n  }', 1)[0])

    def test_effective_catalog_is_checked_before_ledger(self):
        server = (ROOT / 'DDM_Market/scripts/4_World/DDMServer.c').read_text(encoding='utf-8')
        init = server.split('void Init()', 1)[1].split('if (!LoadLedger()', 1)[0]
        checks = init.split('if (!EditorLoadInputs()', 1)[1]
        for guard in ('!ValidDemandConfig()', 'configuredKey == ""', 'configuredKey.ToLower()',
                      'configuredClasses.Contains(configuredKey)', '.Capacity < 1', '.Capacity > 10000',
                      '.InitialStock >', '.BaseBuy > 100000', '.SellPercent > 95',
                      '.BuyFloor() < 2', '.BuyCeiling()', '.MaxBuy > DDMProtocol.MAX_PRICE'):
            self.assertIn(guard, checks)
