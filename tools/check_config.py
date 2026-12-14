"""Offline config validation; does not know DayZ's installed CfgVehicles."""
import argparse, json, math
from pathlib import Path

def validate(c):
    errors=[]
    def check(ok,msg):
        if not ok: errors.append(msg)
    def integer(v,lo,hi): return type(v) is int and lo<=v<=hi
    def number(v,lo,hi): return type(v) in (int,float) and lo<=v<=hi and math.isfinite(v)
    def label(v,n): return isinstance(v,str) and 0<len(v)<=n
    def pos(v): return isinstance(v,list) and len(v)==3 and all(number(x,-1e7,1e7) for x in v) and any(v)
    if not isinstance(c,dict): return ['Root must be an object']
    check(integer(c.get('Version'),1,6),'Version must be 1, 2, 3, 4, 5 or 6')
    check(type(c.get('Enabled')) is bool,'Enabled must be boolean')
    check(integer(c.get('StartingBalance'),0,10_000_000),'Invalid StartingBalance')
    check(type(c.get('Favorites',True)) is bool,'Favorites must be boolean')
    for flag in ('SmartInventory','CommunityOrders','MarketIntelligence','DynamicDemand','MarketBulletin'):
        check(type(c.get(flag,False)) is bool,f'{flag} must be boolean')
    settings=c.get('Demand', {})
    check(isinstance(settings,dict),'Demand must be an object')
    if isinstance(settings,dict):
        weights=[settings.get(key,default) for key,default in
                 [('StockWeight',35),('TurnoverWeight',35),('BuyerWeight',15),('ShortageWeight',15)]]
        check(all(integer(v,0,100) for v in weights) and sum(weights)==100, 'Demand weights must sum to 100')
        for key, default, lower, upper in (
            ('WindowMinutes',60,5,1440),('PriceInterval',5,1,1440),('MinPercent',75,10,100),
            ('MaxPercent',175,100,200),('ScorePriceImpact',75,0,100),('MaxStepPercent',5,1,25),
            ('SellPercent',60,10,95)):
            check(integer(settings.get(key,default),lower,upper), f'Invalid Demand.{key}')
    for key, default, lower, upper in (
        ('OrderLifetimeMinutes',1440,30,10080),('OrderMaxActive',3,1,5),
        ('OrderMaxContribution',10,1,1000),('OrderBudget',10000,1,10000000),
        ('OrderMinDemand',35,0,100)):
        check(integer(c.get(key,default),lower,upper),f'Invalid {key}')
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
    zone_names=set(); allowed_categories=[]; trader_classes=[]
    for i,z in enumerate(zones):
        check(isinstance(z,dict) and label(z.get('Name'),80) and pos(z.get('Position')) and number(z.get('Radius'),1,30),f'Invalid zone {i}')
        if not isinstance(z,dict): continue
        check(integer(z.get('CapacityOverride',0),0,10000),f'Invalid CapacityOverride in zone {i}')
        check(integer(z.get('InitialStockOverride',-1),-1,10000),f'Invalid InitialStockOverride in zone {i}')
        name=z.get('Name')
        if isinstance(name,str):
            check(name.casefold() not in zone_names,f'Duplicate zone {name}'); zone_names.add(name.casefold())
        check(type(z.get('UseTerminal',False)) is bool,f'Invalid terminal toggle in zone {i}')
        orientation=z.get('Orientation',[0,0,0]); check(isinstance(orientation,list) and len(orientation)==3 and all(number(a,-360,360) for a in orientation),f'Invalid terminal orientation in zone {i}')
        buy=z.get('AllowBuy',True); sell=z.get('AllowSell',True)
        check(type(buy) is bool and type(sell) is bool and (buy or sell),f'Invalid trading permissions in zone {i}')
        assortment=z.get('Classes',[])
        if not isinstance(assortment,list) or len(assortment)>10000 or not all(label(x,80) for x in assortment):
            errors.append(f'Invalid class assortment in zone {i}')
        elif len(set(assortment)) != len(assortment):
            errors.append(f'Duplicate class in zone {i}')
        else:
            trader_classes.extend(assortment)
        cats=z.get('Categories',[])
        if not isinstance(cats,list) or len(cats)>64 or not all(label(x,40) for x in cats): errors.append(f'Invalid categories in zone {i}')
        else:
            normalized=[x.casefold() for x in cats];check(len(set(normalized))==len(normalized),f'Duplicate categories in zone {i}');allowed_categories.extend(normalized)
    if c.get('Enabled') and not zones: check(pos(c.get('Position')),'Enabled requires a position or zones')
    # Mirror DDMProduct.BuyFloor/BuyCeiling. Static DDMPrice.At is
    # 75% at full capacity and 125% at zero; dynamic defaults differ.
    low, high = 75, 125
    if c.get('DynamicDemand') is True and isinstance(settings, dict):
        low = settings.get('MinPercent', 75)
        high = settings.get('MaxPercent', 175)
    valid_range = integer(low,10,100) and integer(high,100,200)
    products=c.get('Products'); seen=set()
    if not isinstance(products,list): return errors+['Products must be an array']
    check(1<=len(products)<=10000,'Catalog must contain 1РІР‚вЂњ10000 items')
    for i,p in enumerate(products):
        if not isinstance(p,dict): errors.append(f'Product {i} must be an object'); continue
        cls=p.get('ClassName'); cap=p.get('Capacity'); stock=p.get('InitialStock'); cat=p.get('Category','General')
        check(label(cls,80) and label(p.get('Label'),80) and label(cat,40),f'Invalid product {i} names')
        if isinstance(cls,str):
            check(cls.casefold() not in seen,f'Duplicate class {cls}'); seen.add(cls.casefold())
        floor=p.get('MinBuy',0); ceiling=p.get('MaxBuy',0)
        base = p.get('BaseBuy')
        valid_bounds = integer(floor,0,200000) and floor!=1 and integer(ceiling,0,200000)
        if valid_bounds and valid_range and integer(base,10,100000):
            effective_floor = floor or base * low // 100
            effective_ceiling = ceiling or base * high // 100
            valid_bounds = 2 <= effective_floor <= effective_ceiling
        check(valid_bounds,f'Invalid price bounds for {cls}')
        check(integer(p.get('SellPercent',0),0,95),f'Invalid sell percentage for {cls}')
        check(integer(p.get('BaseBuy'),10,100000) and integer(cap,1,10000) and type(stock) is int and type(cap) is int and 0<=stock<=cap,f'Invalid prices/stock for {cls}')
    available={p.get("Category","General").casefold() for p in products if isinstance(p,dict) and isinstance(p.get("Category","General"),str)}
    for category in set(allowed_categories)-available: errors.append(f"Unknown trader category: {category}")
    product_classes={p.get('ClassName') for p in products if isinstance(p,dict) and isinstance(p.get('ClassName'),str)}
    for cls in sorted(set(trader_classes)-product_classes):
        errors.append(f'Unknown trader class: {cls}')
    return errors

def main():
    a=argparse.ArgumentParser(); a.add_argument('config',type=Path); args=a.parse_args()
    try: errors=validate(json.loads(args.config.read_text(encoding='utf-8-sig')))
    except (OSError,ValueError) as e: errors=[str(e)]
    if errors:
        print('\n'.join(errors)); return 1
    print('OK: offline structure only; CfgVehicles must be validated in DayZ.'); return 0
if __name__=='__main__': raise SystemExit(main())
