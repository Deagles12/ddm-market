"""Economy contracts and offline tooling. These tests do not execute Enforce."""
import datetime
import json
import random
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
from generate_catalog import build_catalog, write_candidate
from import_expansion import import_market
from inspect_recovery import report

DATA = (ROOT / 'DDM_Market/scripts/3_Game/DDMData.c').read_text(encoding='utf-8')
SERVER = (ROOT / 'DDM_Market/scripts/4_World/DDMServer.c').read_text(encoding='utf-8')


class LivingEconomy(unittest.TestCase):
    def test_minimum_purchase_exceeds_base_sale_plus_order_bonus(self):
        self.assertIn('int ceiling = BuyFloor() * percent / 100;', DATA)
        self.assertIn('floor - 1 - floor * percent / 100', SERVER)
        rng = random.Random(6)
        for floor in list(range(2, 600)) + [rng.randrange(2, 200001) for _ in range(1200)] + [200000]:
            for percent in range(1, 96):
                sale_ceiling = floor * percent // 100
                unit_bonus = max(0, floor - 1 - sale_ceiling)
                self.assertLess(sale_ceiling + unit_bonus, floor)

    def test_order_payout_shares_and_persistence_contract(self):
        target, budget = 9, 100
        contributions = [4, 3, 2]
        unit = min(6, 5, budget // target)
        self.assertLessEqual(sum(n * unit for n in contributions), budget)
        self.assertEqual([n * unit for n in contributions], [20, 15, 10])
        self.assertIn('share.PaymentId != ""', SERVER)
        self.assertIn('order.Paid = true;', SERVER)
        self.assertIn('oldOrder.Paid = true;', SERVER)

    def test_epoch_days_match_calendar(self):
        for year in (1970, 1999, 2000, 2024, 2026, 2100):
            for month in (1, 2, 3, 12):
                day = datetime.date(year, month, 15)
                old = year - 1
                offsets = (0,31,59,90,120,151,181,212,243,273,304,334)
                value = (year-1970)*365 + old//4-old//100+old//400-477 + offsets[month-1]+14
                if month>2 and year % 4 == 0 and (year % 100 or year % 400 == 0):
                    value += 1
                self.assertEqual(value, (day-datetime.date(1970,1,1)).days)

    def test_generator_rejects_non_tradeable_classes_and_applies_presets(self):
        item=ET.fromstring('<type name="Compass"><nominal>12</nominal><min>3</min><category name="tools"/></type>')
        game={'ClassName':'Compass','Scope':2,'Inventory':True,'Vehicle':False,'QuantityMax':0,'Slots':2}
        invalid=dict(game,ClassName='Car',Vehicle=True)
        catalog={'compass':item,'car':item}
        classes={'compass':game,'car':invalid}
        vanilla, counts=build_catalog(catalog,classes,'vanilla')
        hardcore,_=build_catalog(catalog,classes,'hardcore')
        self.assertEqual(counts['Products'],1)
        self.assertLess(vanilla['Products'][0]['BaseBuy'],hardcore['Products'][0]['BaseBuy'])
        self.assertFalse(vanilla['Enabled'])

    def test_actual_expansion_field_mapping_does_not_overwrite(self):
        game={'ClassName':'Compass','Scope':2,'Inventory':True,'Vehicle':False,'QuantityMax':0}
        market={'tools':{'DisplayName':'Tools','InitStockPercent':40,'Items':[{
            'ClassName':'compass','MinStockThreshold':2,'MaxStockThreshold':5,'MinPriceThreshold':40,
            'MaxPriceThreshold':80,'SellPricePercent':-1,'Variants':['Compass2']} ]}}
        cfg, notes=import_market(market,{'compass':game},zones={'north':{'Position':'5 1 6','Radius':50,'Stock':{'compass':4}}},
                                 traders={'tools':{'Categories':['tools:2'],'Items':{}}},links={'north':'tools'})
        self.assertEqual(cfg['Products'][0]['InitialStock'],4)
        self.assertEqual(cfg['Zones'][0]['Classes'],['Compass'])
        self.assertFalse(cfg['Zones'][0]['AllowBuy'])
        self.assertTrue(any('Variants' in note for note in notes))
        with tempfile.TemporaryDirectory() as directory:
            path=Path(directory)/'candidate.json'
            write_candidate(path,cfg)
            with self.assertRaises(FileExistsError):
                write_candidate(path,cfg)

    def test_recovery_preserves_ambiguous_markers(self):
        with tempfile.TemporaryDirectory() as directory:
            root=Path(directory)
            files={'Ledger.json':{'Revision':9,'Pending':'BUY'},'Pending.json':{'Revision':9,'Entry':'BUY'}}
            for name, content in files.items():
                (root/name).write_text(json.dumps(content),encoding='utf-8')
            before={file.name:file.read_bytes() for file in root.iterdir()}
            self.assertEqual(report(root)['Classification'],'inventory_mutation_possible')
            self.assertEqual(before,{file.name:file.read_bytes() for file in root.iterdir()})


if __name__ == '__main__':
    unittest.main()
