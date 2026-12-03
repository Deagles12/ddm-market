# DDM Market - Development Progress

## Current State (v0.6.0+)

### ✅ Implemented
- **Core Market**: Multi-zone, trader/terminal support, dynamic pricing with demand scoring
- **Persistence**: Hot/cold ledger split, staged writes, crash recovery, idempotency protection
- **Transactions**: Single buy, cart (max 8), bulk sell from cargo, quote TTL validation, **weapon+attachment bundles**
- **Smart Inventory**: Cargo sell detection, protected items, equipped detection
- **Community Orders**: Supply orders with contribution tracking and rewards
- **Market Bulletin**: Hot items, loot value, price movers, news
- **UI**: Card catalog (6 cards/page), detail panel with 3D preview, metrics rack, categories, cart/checkout, favorites, sort modes
- **Admin Editor**: Trader placement, assortment rules, pricing overrides
- **Search**: Tokenized index with category/zone filtering, cache layer
- **3D Preview with Attachments**: Weapon preview with auto-attached compatible attachments (optics, muzzle, handguard, buttstock, flashlight, wrap), toggleable
- **Equipment Try-On**: Clothing/armor preview on player model (SurvivorM_Mirek), toggleable
- **Fast Local Search**: Client-side instant filtering without RPC (debounced server sync at 550ms)
- **Optimized RPC/Allocations**: Reusable buffers in `Reply()` (matches, inventoryRows, inventoryByClass, ordering, categories), reduced allocations in hot paths
- **Weapon + Attachments Bundle Purchase**: 
  - Attachment slot UI in detail panel (6 slots: optics, muzzle, handguard, buttstock, flashlight, wrap)
  - Cycle through compatible attachments per slot
  - Real-time preview updates
  - Bundle price calculation and display
  - Server-side bundle delivery with stock validation and atomic transaction
  - Idempotency protection for bundle purchases

### 🔄 In Progress / Missing (Priority Order)

| Priority | Feature | Status | Notes |
|----------|---------|--------|-------|
| 1 | **3D Preview with Attachments** | ✅ Done | Weapon attachments auto-attached from config |
| 2 | **Weapon Customization** | ✅ Done | Attachment slots from config, preview toggle, selection UI |
| 3 | **Equipment Try-On** | ✅ Done | Player model preview for clothing/armor |
| 4 | **Fast Local Search** | ✅ Done | Client-side instant filtering, debounced server sync |
| 5 | **Optimized RPC/Allocation** | ✅ Done | Reusable buffers in Reply(), reduced allocations |
| 6 | **Weapon + Attachments Bundle Purchase** | ✅ Done | Full client-server implementation with atomic delivery |

### 📦 Architecture Decisions
- **Delta snapshots** for network efficiency (full + incremental)
- **Staged persistence** (hot/cold split, 5s flush interval)
- **Idempotency keys** per-player per-operation
- **Quote TTL** 30s with revision/stock validation
- **Preview cache** (5 entities LRU) with physics disabled
- **Attachment slot detection** from CfgWeapons config
- **Clothing slot detection** from CfgVehicles inventorySlot/itemType
- **Reusable RPC buffers** in DDMServer.Reply() to reduce GC pressure
- **Local filter mode** with "Local filter: N items" page label
- **New protocol op BUY_BUNDLE (5)** for weapon+attachment purchases
- **DDMBundleItem** data structure for future preset saving

### 🎯 Next Steps (Future Sessions)
1. **Attachment pricing** - Add attachment prices to total, validate stock for each (partially done)
2. **Preset saving** - Save/load attachment configurations per weapon
3. **Benchmark suite optimization** - Reduce test runtime from 104s
4. **Cart bundle support** - Allow adding weapon+attachment bundles to cart

### 📁 Key Files
- `DDM_Market/scripts/5_Mission/DDMMenu.c` - Main UI, preview, cart, attachments, try-on, local filter, bundle purchase
- `DDM_Market/gui/market.layout` - UI layout with attachment/try-on toggles, attachment slots panel
- `DDM_Market/scripts/4_World/DDMServer.c` - Server logic, persistence, optimized Reply(), BuyBundle()
- `DDM_Market/scripts/4_World/DDMPlayer.c` - Client RPC, snapshots, bundle attachment serialization
- `DDM_Market/scripts/3_Game/DDMData.c` - Data structures, protocol, DDMBundleItem