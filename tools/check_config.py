"""Offline config validation; does not know DayZ's installed CfgVehicles."""
import argparse, json, math
from pathlib import Path

def validate(c):
    errors=[]
    def check(ok,msg):
        if not ok: errors.append(msg)
    def integer(v,lo,hi): return type(v) is int and lo<=v<=hi
    def number(v,lo,hi): return type(v) in (int,float) and math.isfinite(v) and lo<=v<=hi
    def label(v,n): return isinstance(v,str) and 0<len(v)<=n
    def pos(v): return isinstance(v,list) and len(v)==3 and all(number(x,-1e7,1e7) for x in v) and any(v)
    if not isinstance(c,dict): return ['Root must be an object']
    check(c.get('Version') in (1,2,3,4,5),'Version must be 1, 2, 3, 4 or 5')
    check(type(c.get('Enabled')) is bool,'Enabled must be boolean')
    check(integer(c.get('StartingBalance'),0,10_000_000),'Invalid StartingBalance')
    check(type(c.get('Favorites',True)) is bool,'Favorites must be boolean')
    for flag in ('SmartInventory','CommunityOrders','MarketIntelligence'):
        check(type(c.get(flag,False)) is bool,f'{flag} must be boolean')
    check(integer(c.get('HistoryIntervalMinutes',60),5,1440),'Invalid HistoryIntervalMinutes')
    check(integer(c.get('OrderIntervalMinutes',360),30,10080),'Invalid OrderIntervalMinutes')
    check(integer(c.get('OrderRewardPerItem',5),1,100000),'Invalid OrderRewardPerItem')
    check(integer(c.get('OrderTarget',10),1,10000),'Invalid OrderTarget')
    protected=c.get('ProtectedClasses',[])
    check(isinstance(protected,list) and len(protected)<=256 and all(label(x,80) for x in protected),'Invalid ProtectedClasses')
    check(number(c.get('Radius'),1,30),'Invalid Radius')
    zones=c.get('Zones',[])
    if not isinstance(zones,list): errors.append('Zones must be an array'); zones=[]
    check(len(zones)<=64,'At most 64 zones')
    zone_names=set(); allowed_categories=[]
    for i,z in enumerate(zones):
        check(isinstance(z,dict) and label(z.get('Name'),80) and pos(z.get('Position')) and number(z.get('Radius'),1,30),f'Invalid zone {i}')
        if not isinstance(z,dict): continue
        name=z.get('Name')
        if isinstance(name,str):
            check(name.casefold() not in zone_names,f'Duplicate zone {name}'); zone_names.add(name.casefold())
        check(type(z.get('UseTerminal',False)) is bool,f'Invalid terminal toggle in zone {i}')
        orientation=z.get('Orientation',[0,0,0]); check(isinstance(orientation,list) and len(orientation)==3 and all(number(a,-360,360) for a in orientation),f'Invalid terminal orientation in zone {i}')
        buy=z.get('AllowBuy',True); sell=z.get('AllowSell',True)
        check(type(buy) is bool and type(sell) is bool and (buy or sell),f'Invalid trading permissions in zone {i}')
        cats=z.get('Categories',[])
        if not isinstance(cats,list) or len(cats)>64 or not all(label(x,40) for x in cats): errors.append(f'Invalid categories in zone {i}')
        else:
            normalized=[x.casefold() for x in cats];check(len(set(normalized))==len(normalized),f'Duplicate categories in zone {i}');allowed_categories.extend(normalized)
    if c.get('Enabled') and not zones: check(pos(c.get('Position')),'Enabled requires a position or zones')
    products=c.get('Products'); seen=set()
    if not isinstance(products,list): return errors+['Products must be an array']
    check(1<=len(products)<=2048,'Catalog must contain 1–2048 items')
    for i,p in enumerate(products):
        if not isinstance(p,dict): errors.append(f'Product {i} must be an object'); continue
        cls=p.get('ClassName'); cap=p.get('Capacity'); stock=p.get('InitialStock'); cat=p.get('Category','General')
        check(label(cls,80) and label(p.get('Label'),80) and label(cat,40),f'Invalid product {i} names')
        if isinstance(cls,str):
            check(cls.casefold() not in seen,f'Duplicate class {cls}'); seen.add(cls.casefold())
        check(integer(p.get('BaseBuy'),10,100000) and integer(cap,1,10000) and type(stock) is int and type(cap) is int and 0<=stock<=cap,f'Invalid prices/stock for {cls}')
    available={p.get("Category","General").casefold() for p in products if isinstance(p,dict) and isinstance(p.get("Category","General"),str)}
    for category in set(allowed_categories)-available: errors.append(f"Unknown trader category: {category}")
    return errors

def main():
    a=argparse.ArgumentParser(); a.add_argument('config',type=Path); args=a.parse_args()
    try: errors=validate(json.loads(args.config.read_text(encoding='utf-8-sig')))
    except (OSError,ValueError) as e: errors=[str(e)]
    if errors:
        print('\n'.join(errors)); return 1
    print('OK: offline structure only; CfgVehicles must be validated in DayZ.'); return 0
if __name__=='__main__': raise SystemExit(main())
