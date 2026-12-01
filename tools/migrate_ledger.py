"""Offline catalog migration: never modify source or clear unresolved transactions."""
import argparse, json
from pathlib import Path
from check_config import validate


def migrate(config, ledger, allow_remove=False, allow_clamp=False):
    errors=validate(config)
    if errors: raise ValueError('; '.join(errors))
    if not isinstance(ledger,dict) or ledger.get('Version') not in (1,2,3) or ledger.get('Pending','')!='':
        raise ValueError('Unsupported ledger or unresolved transaction')
    rev=ledger.get('Revision')
    if type(rev) is not int or not 1<=rev<1999999999: raise ValueError('Invalid revision')
    accounts=ledger.get('Accounts'); stocks=ledger.get('Stocks')
    if not isinstance(accounts,list) or not isinstance(stocks,list): raise ValueError('Invalid ledger arrays')
    ids=set(); by_class={}; changes=[]
    for a in accounts:
        if not isinstance(a,dict): raise ValueError('Invalid account')
        id=a.get('Id'); bal=a.get('Balance')
        if not isinstance(id,str) or not id or id in ids or type(bal) is not int or not 0<=bal<=10000000: raise ValueError('Invalid or duplicate account')
        ids.add(id)
    for st in stocks:
        if not isinstance(st,dict): raise ValueError('Invalid stock')
        cls=st.get('ClassName'); count=st.get('Count')
        if not isinstance(cls,str) or not cls or cls.casefold() in by_class or type(count) is not int or not 0<=count<=10000: raise ValueError('Invalid or duplicate stock')
        by_class[cls.casefold()]=(cls,count)
    configured={p['ClassName'].casefold() for p in config['Products']}
    removed=set(by_class)-configured
    if removed and not allow_remove: raise ValueError('Removed classes require --allow-remove: '+', '.join(sorted(removed)))
    for key in sorted(removed): changes.append(f'Remove {by_class[key][0]} ({by_class[key][1]})')
    result=[]
    for p in config['Products']:
        cls=p['ClassName']; existing=by_class.get(cls.casefold())
        if existing is None:
            count=p['InitialStock'];changes.append(f'Add {cls} ({count})')
        else:
            old,count=existing
            if old!=cls: changes.append(f'Rename case {old} -> {cls}')
            if count>p['Capacity']:
                if not allow_clamp: raise ValueError(f'{cls}: capacity below existing stock; requires --allow-clamp')
                changes.append(f'Clamp {cls}: {count} -> {p["Capacity"]}');count=p['Capacity']
        result.append({'ClassName':cls,'Count':count})
    candidate = dict(ledger, Revision=rev+1, Stocks=result)
    canonical = {p['ClassName'].casefold(): p['ClassName'] for p in config['Products']}
    for field in ('History', 'DemandStats'):
        if field in ledger:
            candidate[field] = [dict(row, ClassName=canonical[row['ClassName'].casefold()])
                                for row in ledger[field] if row['ClassName'].casefold() in canonical]
    if 'Orders' in ledger:
        candidate['Orders'] = [dict(order, ClassName=canonical[order['ClassName'].casefold()])
                               for order in ledger['Orders'] if order['ClassName'].casefold() in canonical]
        kept_orders = {order['Id'] for order in candidate['Orders']}
        candidate['Contributions'] = [entry for entry in ledger.get('Contributions',[])
                                      if entry['OrderId'] in kept_orders]
    return candidate, changes


def main():
    a=argparse.ArgumentParser(description=__doc__);a.add_argument('config',type=Path);a.add_argument('ledger',type=Path);a.add_argument('--output',type=Path);a.add_argument('--allow-remove',action='store_true');a.add_argument('--allow-clamp',action='store_true');args=a.parse_args()
    try:
        if (args.ledger.parent/'Pending.json').exists(): raise ValueError('Pending.json exists; reconcile before migration')
        cfg=json.loads(args.config.read_text(encoding='utf-8-sig')); ledger=json.loads(args.ledger.read_text(encoding='utf-8-sig'))
        out, changes=migrate(cfg,ledger,args.allow_remove,args.allow_clamp)
        for change in changes: print(change)
        print(f'Accounts preserved: {len(out["Accounts"])}; products: {len(out["Stocks"])}; revision: {out["Revision"]}')
        if args.output:
            if args.output.resolve() in (args.config.resolve(),args.ledger.resolve()) or args.output.name in ('Pending.json','Ledger.previous.json'): raise ValueError('Output must be a separate new file')
            with args.output.open('x',encoding='utf-8') as f: json.dump(out,f,indent=2);f.write('\n')
            print('Candidate written. Review and back up before installing on a stopped server.')
        else: print('Dry run; no file written.')
    except (OSError,ValueError,TypeError,KeyError) as e: print('ERROR:',e);return 1
    return 0
if __name__=='__main__': raise SystemExit(main())
