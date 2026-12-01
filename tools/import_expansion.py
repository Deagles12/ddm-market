"""Convert Expansion Market JSON into a disabled DDM candidate and compatibility report."""
import argparse
import json
import math
from pathlib import Path

from check_config import validate
from generate_catalog import UNSAFE, eligible, load, metadata, write_candidate


def number(value, low, high):
    if type(value) not in (int, float) or not math.isfinite(value) or not low <= value <= high:
        raise ValueError(f'Invalid number in Expansion configuration: {value!r}')
    return value


def vector(value):
    if isinstance(value, str):
        value = [float(part) for part in value.split()]
    if not isinstance(value, list) or len(value) != 3:
        raise ValueError('Trader zone Position must have three coordinates')
    return [number(v, -1e7, 1e7) for v in value]


def import_market(categories, classes, settings=None, zones=None, traders=None, links=None):
    notes = []
    products = {}
    category_items = {}
    settings = settings or {}
    zones = zones or {}
    traders = traders or {}
    links = links or {}
    global_sell = int(number(settings.get('SellPricePercent', 60), 0, 100))
    for stem, group in sorted(categories.items()):
        items = group.get('Items')
        if not isinstance(items, list):
            raise ValueError(f'{stem}: expected an Expansion Items array')
        category = (group.get('DisplayName') or stem)[:40]
        if category.startswith('#'):
            category = stem[:40]
        pct = number(group.get('InitStockPercent', 75), 0, 100)
        if group.get('IsExchange'):
            notes.append(f'{stem}: currency exchange category skipped')
            continue
        keys = category_items.setdefault(stem.casefold(), [])
        for item in items:
            cls = item['ClassName']
            key = cls.casefold()
            game = classes.get(key)
            if not game or not eligible(game) or UNSAFE.search(key):
                notes.append(f'{cls}: unavailable, excluded or quantity-based class')
                continue
            if key in products:
                notes.append(f'{cls}: duplicate category entry skipped')
                continue
            low = int(number(item['MinPriceThreshold'], 2, 200000))
            high = int(number(item['MaxPriceThreshold'], low, 200000))
            stock_min = int(number(item['MinStockThreshold'], 0, 10000))
            stock_max = int(number(item['MaxStockThreshold'], stock_min, 10000))
            if stock_max < 1:
                notes.append(f'{cls}: zero capacity skipped')
                continue
            sale = item.get('SellPricePercent', -1)
            if sale == -1:
                sale = global_sell
            sale = min(95, int(number(sale, 1, 100)))
            products[key] = {'ClassName': game['ClassName'], 'Label': cls[:80], 'Category': category,
                             'BaseBuy': max(10, min(100000, (low + high) // 2)), 'MinBuy': low,
                             'MaxBuy': high, 'SellPercent': sale,
                             'InitialStock': max(stock_min, int(stock_max * pct / 100)), 'Capacity': stock_max}
            keys.append(key)
            if stock_min > 0:
                notes.append(f'{cls}: MinStockThreshold preserved as a minimum initial stock; no equivalent restocking floor')
            for field in ('Variants', 'SpawnAttachments'):
                if item.get(field):
                    notes.append(f'{cls}: {field} not imported')
            if item.get('QuantityPercent', -1) not in (-1, 100):
                notes.append(f'{cls}: QuantityPercent not imported')
    for name, trader in traders.items():
        notes.append(f'{name}: NPC, currency, quest, reputation and faction settings not imported')
        if name not in links.values():
            notes.append(f'{name}: supply a zone-to-trader link to import its assortment')

    converted = []
    aggregate_stock = {}
    for name, zone in sorted(zones.items()):
        radius = float(number(zone['Radius'], 1, 100000))
        if radius > 30:
            notes.append(f'{name}: radius reduced from {radius:g} to 30 m')
        if any(zone.get(k, 100) not in (-1, 100) for k in ('PricePercent','BuyPricePercent','SellPricePercent')):
            notes.append(f'{name}: per-zone price multipliers not imported')
        for cls, count in zone.get('Stock', {}).items():
            key = cls.casefold()
            if key in products:
                aggregate_stock[key] = aggregate_stock.get(key, 0) + int(number(count, 0, 1000000))
        result={'Name': name[:80], 'Position': vector(zone['Position']), 'Radius': min(radius, 30),
                'AllowBuy': True, 'AllowSell': True}
        if name in links:
            trader = traders[links[name]]
            assortment = {}
            for spec in trader.get('Categories', []):
                category, sep, mode = spec.partition(':')
                for key in category_items.get(category.casefold(), []):
                    assortment[key] = int(mode) if sep else 1
            for cls, mode in trader.get('Items', {}).items():
                if cls.casefold() in products:
                    assortment[cls.casefold()] = int(mode)
            visible = {key: mode for key, mode in assortment.items() if mode in (0,1,2)}
            if not visible:
                notes.append(f'{name}: empty compatible assortment; zone omitted')
                continue
            result['Classes'] = [products[key]['ClassName'] for key in sorted(visible)]
            modes=set(visible.values())
            result['AllowBuy'] = modes != {2}
            result['AllowSell'] = modes != {0}
            if len(modes) > 1 and modes != {1}:
                notes.append(f'{name}: mixed per-item permissions cannot be represented; zone omitted for manual review')
                continue
        else:
            notes.append(f'{name}: no trader link; zone uses the full catalog')
        converted.append(result)
    for key, stock in aggregate_stock.items():
        products[key]['InitialStock'] = min(stock, products[key]['Capacity'])
    if aggregate_stock:
        notes.append('Zone stocks combined into shared inventory and clamped to capacity.')
    cfg = {'Version': 6, 'Enabled': False, 'Position': [0,0,0], 'Radius': 8,
           'StartingBalance': 500, 'Products': list(products.values()), 'Zones': converted}
    errors = validate(cfg)
    if errors:
        raise ValueError('; '.join(errors))
    return cfg, notes


def folder(path):
    return {file.stem:load(file) for file in sorted(path.glob('*.json'))} if path else {}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('categories', type=Path)
    parser.add_argument('--metadata', type=Path, required=True)
    for key in ('settings','zones','traders','links','output'):
        parser.add_argument('--'+key, type=Path)
    args=parser.parse_args()
    try:
        cfg, notes=import_market(folder(args.categories), metadata(args.metadata),
                                  load(args.settings) if args.settings else None,
                                  folder(args.zones), folder(args.traders),
                                  load(args.links) if args.links else None)
        print(json.dumps({'Products':len(cfg['Products']),'Zones':len(cfg['Zones']),'Compatibility':notes},indent=2))
        if args.output:
            write_candidate(args.output,cfg)
        else:
            print('Dry run. Source files unchanged.')
        return 0
    except (OSError,ValueError,TypeError,KeyError) as exc:
        print(f'ERROR: {exc}')
        return 1


if __name__ == '__main__':
    raise SystemExit(main())
