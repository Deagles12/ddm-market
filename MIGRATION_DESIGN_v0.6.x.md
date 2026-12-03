# DDM Market v0.6.x Regional Inventory Migration Design

## Overview

This document describes the complete migration from global single-stock to per-zone independent inventories with deterministic demand-aware pricing, configurable supply transfers, and price history per zone.

---

## 1. Data Structure Changes (DDMData.c)

### New Classes

```c
class DDMZoneStock {
    int ZoneIndex;
    string ClassName;
    int Count;
    void DDMZoneStock(int zone = 0, string cls = "", int count = 0) { ZoneIndex = zone; ClassName = cls; Count = count; }
}

class DDMZonePricePoint {
    int ZoneIndex;
    string ClassName;
    int Price;
    int Time;
    void DDMZonePricePoint(int zone = 0, string cls = "", int price = 0, int time = 0) { ZoneIndex = zone; ClassName = cls; Price = price; Time = time; }
}
```

### Extended Classes

```c
class DDMZone {
    // ... existing fields ...
    int InitialStockOverride = -1;  // -1 = use product default
    int CapacityOverride = 0;       // 0 = use product default
}

class DDMLedger {
    int Version = 4;  // v4 = zone-aware
    // ... existing fields ...
    ref array<ref DDMZoneStock> ZoneStocks = new array<ref DDMZoneStock>();
    ref array<ref DDMZonePricePoint> ZoneHistory = new array<ref DDMZonePricePoint>();
    // Stocks and History arrays deprecated (kept for v3 compatibility during migration)
}
```

---

## 2. Ledger Schema v4

### JSON Structure

```json
{
  "Version": 4,
  "Revision": 42,
  "Pending": "",
  "News": [...],
  "DemandStats": [...],
  "Accounts": [{"Id": "7656119...", "Balance": 500}],
  "ZoneStocks": [
    {"ZoneIndex": 0, "ClassName": "CanOpener", "Count": 12},
    {"ZoneIndex": 1, "ClassName": "CanOpener", "Count": 8}
  ],
  "ZoneHistory": [
    {"ZoneIndex": 0, "ClassName": "CanOpener", "Price": 85, "Time": 123456},
    {"ZoneIndex": 1, "ClassName": "CanOpener", "Price": 92, "Time": 123456}
  ],
  "Orders": [...],
  "Contributions": [...]
}
```

### Key Properties

- **ZoneStocks**: One entry per (zone, product) pair. Count = current available stock.
- **ZoneHistory**: Price points tagged with ZoneIndex for per-zone price charts.
- **Accounts**: Remains global (shared wallet per VISION.md).
- **Backward Compatibility**: v3 ledgers auto-migrate on server startup via `MigrateV3ToV4()`.

---

## 3. Migration Algorithm (tools/migrate_ledger.py)

### Usage

```bash
# Dry run (default)
python migrate_ledger.py Config.json Ledger.json

# Write candidate ledger
python migrate_ledger.py Config.json Ledger.json --output Ledger_v4_candidate.json

# Choose split policy
python migrate_ledger.py Config.json Ledger.json --zone-split proportional --output out.json
```

### Split Policies

| Policy | Description |
|--------|-------------|
| `proportional` (default) | Distributes global stock across zones proportionally, respects per-zone `InitialStockOverride`/`CapacityOverride` |
| `first` | All stock goes to zone 0, others start empty |
| `even` | Equal split across all zones |

### Safety Guarantees

- **Never modifies source files** — writes to new output file only
- **Refuses if `Pending.json` exists** — unresolved transactions must be reconciled first
- **Validates config & ledger** before migration
- **Preserves all accounts** — wallet balances unchanged
- **Case-insensitive class matching** with rename tracking
- **Dry-run by default** — explicit `--output` required to write

### Migration Steps

1. Load target config (with editor catalog override if present)
2. Load v1–v3 ledger, validate structure
3. Build `by_class` map from global `Stocks`
4. For each product in config:
   - Compute per-zone initial counts per policy
   - Emit `ZoneStocks` entries
5. Replicate `History` entries to each zone → `ZoneHistory`
6. Rewrite `DemandStats`, `Orders`, `Contributions` with canonical class names
7. Drop legacy `Stocks` and `History` arrays
8. Bump `Version` to 4, increment `Revision`

---

## 4. Server Changes (DDMServer.c)

### Zone-Aware Stock Operations

```c
// New internal index
protected ref map<int, ref map<string, ref DDMZoneStock>> m_ZoneStocks;

// Get stock for a zone/product
protected int GetZoneStock(int zone, DDMProduct product)

// Atomic increment/decrement with state sync
protected void IncrementZoneStock(int zone, DDMProduct product, int delta)
protected void DecrementZoneStock(int zone, DDMProduct product, int delta)
```

### Modified Trade Flow

| Operation | Before | After |
|-----------|--------|-------|
| `Buy` | `p.Stock--` | `DecrementZoneStock(zone, p, 1)` |
| `Sell` | `p.Stock++` | `IncrementZoneStock(zone, p, 1)` |
| `BuyCart` | `p.Stock--` per item | `DecrementZoneStock(zone, p, 1)` per item |
| `SellBulk` | `p.Stock++` per item | `IncrementZoneStock(zone, p, 1)` per item |

### Quote & Snapshot Changes

- `ResolveZone(player)` returns zone index (or -1 legacy, -2 outside)
- Quote token binds to `player.DDMQuoteZone` + `DDMQuoteZoneRevision`
- Snapshot sends **zone-specific** `stock`, `tradeCapacity`, `offerBuy`, `offerSell`
- Price history displayed from `p.PriceHistory` (aggregated from zone history on load)

### Demand Scoring

- Scarcity now uses **total stock across all zones** for global demand signal
- Per-zone pricing still uses local stock via `EditorBuyPrice(zone, p, stock)`
- `ProductSortScore` sums zone stocks for "sort by availability"

### Config Validation Additions

```c
if (zone.InitialStockOverride < -1 || zone.InitialStockOverride > 10000) return false;
if (zone.CapacityOverride < 0 || zone.CapacityOverride > 10000) return false;
```

### State Validation

```c
int expectedStockEntries = m_Config.Products.Count() * Math.Max(1, m_Config.Zones.Count());
if (m_State.ZoneStocks.Count() != expectedStockEntries) return false;
```

---

## 5. Config Changes (DDMConfig.json)

### Per-Zone Overrides

```json
{
  "Version": 6,
  "Zones": [
    {
      "Name": "Northwest Trader",
      "Position": [4500, 0, 8000],
      "Radius": 8,
      "UseTerminal": true,
      "InitialStockOverride": 15,
      "CapacityOverride": 30,
      "Classes": ["CanOpener", "Compass"],
      "Categories": ["Tools", "Navigation"]
    },
    {
      "Name": "Southeast Trader",
      "Position": [11000, 0, 2000],
      "Radius": 8,
      "UseTerminal": true,
      "InitialStockOverride": -1,
      "CapacityOverride": 0,
      "Categories": ["Tools", "Navigation"]
    }
  ]
}
```

| Field | Default | Meaning |
|-------|---------|---------|
| `InitialStockOverride` | -1 | Starting stock for all products in this zone. -1 = use product `InitialStock` |
| `CapacityOverride` | 0 | Max stock cap for all products in this zone. 0 = use product `Capacity` |

---

## 6. API Compatibility

### Client Protocol (Unchanged)

- Client sends `zone` implicitly via quote token
- `DDMQuoteZone` + `DDMQuoteZoneRevision` validated on every trade
- Snapshot still returns flat `DDMRow` array with zone-appropriate values

### RPC Field Mapping (Snapshot)

| Field | Source (v0.6.x) |
|-------|-----------------|
| `Stock` | `GetZoneStock(zone, product)` |
| `Capacity` | `EditorCapacity(zone, product)` |
| `Buy` | `EditorBuyPrice(zone, product, stock)` |
| `Sell` | `EditorSellPrice(zone, product, stock+1)` |
| `TradeCapacity` | `EditorCapacity(zone, product)` |
| `History[]` | `product.PriceHistory` (zone-aggregated) |

### Backward Compatibility

- **Legacy single-zone configs** (`m_Config.Enabled` + `Position`/`Radius`): treated as zone -1 with global stock (migrates to zone 0 on first run)
- **v3 ledgers**: auto-migrate to v4 on server startup (`MigrateV3ToV4()`)
- **Editor traders**: each becomes a config zone with `UseTerminal = true`, inherits overrides from trader rules (`MaxStock`, `InitialStock`)

---

## 7. Migration Checklist (Production)

### Pre-Migration

- [ ] Stop DayZ server
- [ ] Backup `$profile:DDM_Market/` entire directory
- [ ] Verify `Pending.json` does **not** exist
- [ ] Review `Config.json` — add `InitialStockOverride`/`CapacityOverride` per zone if desired
- [ ] Run migration dry-run:

```bash
python tools/migrate_ledger.py \
  $profile:DDM_Market/Config.json \
  $profile:DDM_Market/Ledger.json \
  --zone-split proportional
```

### Migration

- [ ] Review output changes (printed to stdout)
- [ ] Write candidate:

```bash
python tools/migrate_ledger.py \
  $profile:DDM_Market/Config.json \
  $profile:DDM_Market/Ledger.json \
  --zone-split proportional \
  --output $profile:DDM_Market/Ledger_v4_candidate.json
```

- [ ] Inspect candidate JSON: verify `ZoneStocks` count = `Products × Zones`
- [ ] Replace ledger: `mv Ledger_v4_candidate.json Ledger.json`
- [ ] Start server — observe `[DDM] Migrating ledger v3 -> v4` log

### Post-Migration

- [ ] Verify each trader shows correct independent stock
- [ ] Test buy/sell at multiple zones — stocks diverge
- [ ] Confirm price history shows per-zone data (Market Intelligence)
- [ ] Check wallet balances unchanged
- [ ] Run 1+ EconomyTick cycles — verify `Revision` increments cleanly

### Rollback

```bash
# Stop server
cp $profile:DDM_Market/Ledger.previous.json $profile:DDM_Market/Ledger.json
# Restore config if changed
# Start server
```

> **Never delete `Ledger.previous.json` or `Pending.json`** — they are the rollback anchors.

---

## 8. Future Extensions (Post v0.6.x)

| Feature | Design Hook |
|---------|-------------|
| Inter-zone supply transfers | Add `DDMTransfer` to ledger, `TransferTick()` in `EconomyTick` |
| Zone-specific demand config | Extend `DDMZone` with `DemandConfig` override |
| Trader-to-trader routes | Graph edges in config, transfer cost/time |
| Regional price indexes | Aggregate `ZoneHistory` → `DDMRegionIndex` |

---

## 9. File Summary

| File | Change Type |
|------|-------------|
| `DDMData.c` | **Modified** — new `DDMZoneStock`, `DDMZonePricePoint`, `DDMLedger` v4, `DDMZone` overrides |
| `DDMServer.c` | **Modified** — zone-aware stock index, `GetZoneStock`/`IncrementZoneStock`/`DecrementZoneStock`, v3→v4 migration, quote binding |
| `tools/migrate_ledger.py` | **Modified** — v4 output, `--zone-split` policy, `ZoneStocks`/`ZoneHistory` generation |
| `DDMConfig.json` | **User-edited** — add `InitialStockOverride`/`CapacityOverride` per zone |

---

**Status**: Ready for implementation review. All changes are backward-compatible, migration is offline-safe with dry-run, and rollback is single-file restore.