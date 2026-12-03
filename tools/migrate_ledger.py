"""Offline catalog migration: never modify source or clear unresolved transactions."""
import argparse, json
from pathlib import Path
from check_config import validate


def load_target_config(config_path, ledger_path, items_path=None):
    config = json.loads(config_path.read_text(encoding='utf-8-sig'))
    if items_path is None:
        profile_items = ledger_path.with_name('Items.json')
        if not profile_items.exists():
            if profile_items.with_suffix('.json.bak').exists():
                raise ValueError(f'{profile_items} is missing but its backup exists; review the catalog or pass --items')
            return config
        items_path = profile_items
    catalog = json.loads(items_path.read_text(encoding='utf-8-sig'))
    if not isinstance(catalog, dict) or not isinstance(catalog.get('Products'), list) or not catalog['Products']:
        raise ValueError(f'{items_path}: expected a non-empty Products array')
    if not isinstance(config, dict):
        raise ValueError(f'{config_path}: expected a config object')
    return dict(config, Products=catalog['Products'])


def migrate(config, ledger, allow_remove=False, allow_clamp=False, zone_split=None):
    errors = validate(config)
    if errors: raise ValueError('; '.join(errors))
    if not isinstance(ledger, dict) or ledger.get('Version') not in (1, 2, 3) or ledger.get('Pending', '') != '':
        raise ValueError('Unsupported ledger or unresolved transaction')
    rev = ledger.get('Revision')
    if type(rev) is not int or not 1 <= rev < 1999999999: raise ValueError('Invalid revision')
    accounts = ledger.get('Accounts'); stocks = ledger.get('Stocks')
    if not isinstance(accounts, list) or not isinstance(stocks, list): raise ValueError('Invalid ledger arrays')
    ids = set(); by_class = {}; changes = []
    for a in accounts:
        if not isinstance(a, dict): raise ValueError('Invalid account')
        id = a.get('Id'); bal = a.get('Balance')
        if not isinstance(id, str) or not id or id in ids or type(bal) is not int or not 0 <= bal <= 10000000: raise ValueError('Invalid or duplicate account')
        ids.add(id)
    for st in stocks:
        if not isinstance(st, dict): raise ValueError('Invalid stock')
        cls = st.get('ClassName'); count = st.get('Count')
        if not isinstance(cls, str) or not cls or cls.casefold() in by_class or type(count) is not int or not 0 <= count <= 10000: raise ValueError('Invalid or duplicate stock')
        by_class[cls.casefold()] = (cls, count)
    configured = {p['ClassName'].casefold() for p in config['Products']}
    removed = set(by_class) - configured
    if removed and not allow_remove: raise ValueError('Removed classes require --allow-remove: ' + ', '.join(sorted(removed)))
    for key in sorted(removed): changes.append(f'Remove {by_class[key][0]} ({by_class[key][1]})')

    num_zones = len(config.get('Zones', []))
    zone_split_policy = zone_split or 'proportional'

    zone_stocks = []
    zone_history = []

    for p in config['Products']:
        cls = p['ClassName']
        capacity = p['Capacity']
        existing = by_class.get(cls.casefold())
        if existing is None:
            count = p['InitialStock']
            changes.append(f'Add {cls} ({count})')
        else:
            old, count = existing
            if old != cls: changes.append(f'Rename case {old} -> {cls}')
            if count > capacity:
                if not allow_clamp: raise ValueError(f'{cls}: capacity below existing stock; requires --allow-clamp')
                changes.append(f'Clamp {cls}: {count} -> {capacity}'); count = capacity

        if num_zones == 0:
            zone_stocks.append({'ZoneIndex': 0, 'ClassName': cls, 'Count': count})
        else:
            per_zone = [0] * num_zones
            if zone_split_policy == 'proportional':
                for i, zone in enumerate(config['Zones']):
                    init_override = zone.get('InitialStockOverride', -1)
                    cap_override = zone.get('CapacityOverride', 0)
                    eff_cap = cap_override if cap_override > 0 else capacity
                    if init_override >= 0:
                        per_zone[i] = min(init_override, eff_cap)
                    elif eff_cap > 0:
                        per_zone[i] = min(count // num_zones + (1 if i < count % num_zones else 0), eff_cap)
            elif zone_split_policy == 'first':
                per_zone[0] = count
            elif zone_split_policy == 'even':
                for i in range(num_zones):
                    per_zone[i] = count // num_zones + (1 if i < count % num_zones else 0)
            else:
                raise ValueError(f'Unknown zone_split policy: {zone_split_policy}')

            for i, zcount in enumerate(per_zone):
                zone_stocks.append({'ZoneIndex': i, 'ClassName': cls, 'Count': zcount})
                changes.append(f'Zone {i} {cls} -> {zcount}')

    canonical = {p['ClassName'].casefold(): p['ClassName'] for p in config['Products']}

    if 'History' in ledger and ledger['History']:
        for row in ledger['History']:
            key = row['ClassName'].casefold()
            if key in canonical:
                for i in range(num_zones if num_zones > 0 else 1):
                    zone_history.append({'ZoneIndex': i, 'ClassName': canonical[key], 'Price': row['Price'], 'Time': row['Time']})

    candidate = dict(ledger, Version=4, Revision=rev + 1, ZoneStocks=zone_stocks, ZoneHistory=zone_history)

    for field in ('DemandStats',):
        if field in ledger:
            candidate[field] = [dict(row, ClassName=canonical[row['ClassName'].casefold()])
                                for row in ledger[field] if row['ClassName'].casefold() in canonical]

    if 'Orders' in ledger:
        candidate['Orders'] = [dict(order, ClassName=canonical[order['ClassName'].casefold()])
                               for order in ledger['Orders'] if order['ClassName'].casefold() in canonical]
        kept_orders = {order['Id'] for order in candidate['Orders']}
        candidate['Contributions'] = [entry for entry in ledger.get('Contributions', [])
                                      if entry['OrderId'] in kept_orders]

    candidate.pop('Stocks', None)
    candidate.pop('History', None)

    return candidate, changes


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('config', type=Path)
    parser.add_argument('ledger', type=Path)
    parser.add_argument('--items', type=Path, help='Target editor catalog; defaults to Items.json beside the ledger when present')
    parser.add_argument('--output', type=Path)
    parser.add_argument('--allow-remove', action='store_true')
    parser.add_argument('--allow-clamp', action='store_true')
    parser.add_argument('--zone-split', choices=['proportional', 'first', 'even'], default='proportional',
                        help='How to split global stock across zones (default: proportional with overrides)')
    args = parser.parse_args()
    try:
        if (args.ledger.parent / 'Pending.json').exists(): raise ValueError('Pending.json exists; reconcile before migration')
        cfg = load_target_config(args.config, args.ledger, args.items)
        ledger = json.loads(args.ledger.read_text(encoding='utf-8-sig'))
        out, changes = migrate(cfg, ledger, args.allow_remove, args.allow_clamp, args.zone_split)
        for change in changes: print(change)
        print(f'Accounts preserved: {len(out["Accounts"])}; zone-stocks: {len(out["ZoneStocks"])}; zone-history: {len(out["ZoneHistory"])}; revision: {out["Revision"]}')
        if args.output:
            if args.output.resolve() in (args.config.resolve(), args.ledger.resolve()) or args.output.name.casefold() in ('pending.json', 'ledger.previous.json', 'items.json', 'items.json.bak'):
                raise ValueError('Output must be a separate new file')
            with args.output.open('x', encoding='utf-8') as f: json.dump(out, f, indent=2); f.write('\n')
            print('Candidate written. Review and back up before installing on a stopped server.')
        else: print('Dry run; no file written.')
    except (OSError, ValueError, TypeError, KeyError) as e: print('ERROR:', e); return 1
    return 0

if __name__ == '__main__': raise SystemExit(main())