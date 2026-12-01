"""Generate a reviewable DDM catalog from CE XML and CfgVehicles metadata."""
import argparse
import json
import re
import xml.etree.ElementTree as ET
from pathlib import Path

from check_config import validate

CLASS = re.compile(r'^[A-Za-z][A-Za-z0-9_]{0,79}$')
UNSAFE = re.compile(r'admin|debug|dummy|test|placeholder|_base$', re.I)
PRESETS = {
    'vanilla':   (100, 45, 60, 130),
    'hardcore':  (155, 20, 40, 175),
    'pvp':       (90,  65, 55, 145),
    'roleplay':  (110, 35, 65, 160),
}
CATEGORY_VALUE = {
    'tools': 80, 'food': 40, 'clothes': 75, 'containers': 110,
    'weapons': 350, 'explosives': 500, 'meds': 110,
    'vehiclesparts': 130, 'magazines': 120,
}


def load(path):
    return json.loads(path.read_text(encoding='utf-8-sig'))


def ce_types(paths):
    types = {}
    for path in paths:
        root = ET.parse(path).getroot()
        if root.tag != 'types':
            raise ValueError(f'{path} is not a types.xml document')
        for item in root.findall('type'):
            name = item.get('name', '')
            if CLASS.fullmatch(name):
                types[name.casefold()] = item
    return types


def metadata(path):
    raw = load(path)
    rows = raw['Classes'] if isinstance(raw, dict) else raw
    if not isinstance(rows, list):
        raise ValueError('Expected class metadata from CatalogProbe.json')
    return {row['ClassName'].casefold(): row for row in rows}


def eligible(row):
    return (row.get('Scope') == 2 and row.get('Inventory') in (True, 1)
            and row.get('Vehicle') in (False, 0) and row.get('QuantityMax', 0) <= 0
            and CLASS.fullmatch(row.get('ClassName', '')))


def read_int(item, tag, default=0):
    try:
        return max(0, min(1000000, int(item.findtext(tag, default))))
    except (ValueError, TypeError):
        return default


def build_catalog(types, classes, preset='vanilla', rules=None):
    rules = rules or {}
    scale, stock_pct, sell_pct, top = PRESETS[preset]
    allow = {value.casefold() for value in rules.get('Whitelist', [])}
    block = {value.casefold() for value in rules.get('Blacklist', [])}
    overrides = {key.casefold(): value for key, value in rules.get('Overrides', {}).items()}
    products, skipped = [], {}
    for key, item in sorted(types.items()):
        if key in block or (allow and key not in allow):
            skipped['Excluded by list'] = skipped.get('Excluded by list', 0) + 1
            continue
        game = classes.get(key)
        nominal = read_int(item, 'nominal')
        minimum = read_int(item, 'min')
        lifetime = read_int(item, 'lifetime')
        if not game or not eligible(game) or UNSAFE.search(key) or (nominal == 0 and key not in allow):
            skipped['Unavailable, unsafe or unspawned'] = skipped.get('Unavailable, unsafe or unspawned', 0) + 1
            continue
        category_node = item.find('category')
        category = category_node.get('name', 'General') if category_node is not None else 'General'
        category = category[:40] or 'General'
        usage = len({entry.get('name') for entry in item.findall('usage') if entry.get('name')})
        tiers = len({entry.get('name') for entry in item.findall('value') if entry.get('name')})
        slots = max(1, min(100, int(game.get('Slots', 1))))
        base = CATEGORY_VALUE.get(category.casefold(), 95)
        if preset == 'pvp' and category.casefold() in ('weapons', 'magazines'):
            base = base * 75 // 100
        ce_modifier = max(65, min(185, 125 + 30 // (nominal + 1) + min(tiers, 5) * 4
                                  - min(15, minimum) - min(8, usage) * 2 + min(12, lifetime // 3600)))
        base = max(10, min(100000, (base + slots * 4) * scale * ce_modifier // 10000))
        cap = max(3, min(1000, (nominal + minimum) // 2 + 3))
        row = {'ClassName': game['ClassName'], 'Label': game.get('Label') or game['ClassName'],
               'Category': category, 'BaseBuy': base, 'Capacity': cap,
               'InitialStock': cap * stock_pct // 100, 'MinBuy': base * 75 // 100,
               'MaxBuy': base * top // 100, 'SellPercent': sell_pct}
        permitted = {'Label', 'Category', 'BaseBuy', 'Capacity', 'InitialStock', 'MinBuy', 'MaxBuy', 'SellPercent'}
        override = overrides.get(key, {})
        if set(override) - permitted:
            raise ValueError(f'Unsupported override in {game["ClassName"]}')
        row.update(override)
        row['Label'] = row['Label'][:80]
        products.append(row)
    cfg = {'Version': 6, 'Enabled': False, 'Position': [0, 0, 0], 'Radius': 8,
           'StartingBalance': 500, 'DynamicDemand': True, 'CommunityOrders': True,
           'MarketIntelligence': True, 'SmartInventory': True, 'Demand': {'MaxPercent': top},
           'Products': products, 'Zones': []}
    errors = validate(cfg)
    if errors:
        raise ValueError('; '.join(errors))
    categories = sorted({row['Category'] for row in products})
    return cfg, {'Products': len(products), 'Skipped': skipped,
                 'SuggestedTraderCategories': categories}


def write_candidate(path, candidate):
    with path.open('x', encoding='utf-8') as handle:
        json.dump(candidate, handle, indent=2, ensure_ascii=False)
        handle.write('\n')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('types', type=Path, nargs='+')
    parser.add_argument('--metadata', type=Path)
    parser.add_argument('--preset', choices=PRESETS, default='vanilla')
    parser.add_argument('--rules', type=Path)
    group = parser.add_mutually_exclusive_group()
    group.add_argument('--output', type=Path)
    group.add_argument('--probe-output', type=Path)
    args = parser.parse_args()
    try:
        types = ce_types(args.types)
        if args.probe_output:
            write_candidate(args.probe_output, {'Names': [item.get('name') for item in types.values()]})
            return 0
        if not args.metadata:
            raise ValueError('Provide --metadata from the DayZ probe or use --probe-output first')
        cfg, report = build_catalog(types, metadata(args.metadata), args.preset, load(args.rules) if args.rules else None)
        print(json.dumps(report, indent=2))
        if args.output:
            write_candidate(args.output, cfg)
        else:
            print('Dry run. No files changed.')
        return 0
    except (OSError, ValueError, KeyError, TypeError, ET.ParseError) as exc:
        print(f'ERROR: {exc}')
        return 1


if __name__ == '__main__':
    raise SystemExit(main())
