# Dedicated runtime checklist — NOT RUN

| Scenario | Expected |
|---|---|
| First boot with Enabled false | Config generated; market disabled |
| Valid enabled config | [DDM] Ready |
| Outside zone / dead / unconscious | No trade |
| Two different clients | Own balance; shared stock |
| Wrong sender/target | No mutation |
| Buy valid item | One inventory item, exact balance debit, stock -1 |
| Full inventory | No charge; no ground drop |
| Insufficient balance / zero stock | No mutation |
| Sell pristine correct item in hands | Item removed before credit; stock +1 |
| Sell wrong class, damaged, attachments or cargo | No mutation |
| Two clients use same old quote | Second stale quote rejected |
| Replay quote / invalid class / unknown op | No duplicate trade |
| RPC spam | Rate-limited; no duplicate trade |
| Close menu while sale pending | Server completes independently; reopen refreshes |
| Disconnect during deletion | Verify item and ledger after reconnect |
| Restart cleanly | Balance and stock restored |
| Kill server before/after inventory mutation or ledger save | Check Pending and compare both persistence layers; no production use until reconciled |
| Corrupt ledger / invalid config | Fail closed; do not overwrite |
| F6 open, ESC close, repeat | No stuck input / mouse; no UI leak |
| 64 catalog items | No clipping, proper scroll/search |

## 0.2.0 additions (all PENDING until run in DayZ)
- Build PBO and check both clients use the v0.2 RPC IDs. Verify UI focus/close, F6, page buttons, search after typing, zero results, last page, selection after purchase, stale quote rejection.
- Configure 33+ distinct valid classes on a clean test ledger; verify 32 rows per page, all results, case-insensitive category/class search. Try a request for a class outside the quoted page. Check 2048 entries only after engine validation, not by fabricating classes.
- Two nonoverlapping zones: buy in one, confirm changed stock in the other, reject requests outside both. Verify existing v1 config and ledger with matching classes, no balance reset.
- Kill server before journal creation, after journal creation, during item change, after ledger write and before marker cleanup. Inspect actual persisted inventory, pending marker and ledger; reconcile manually. Test backup write failure, disk full and ledger missing with backup present. Do not test on production.
- Compare server frame times, RPC sizes and disk latency against v0.1 and Expansion under identical catalog/client workload. No performance claim without measurements.

## 0.3.0 additions — NOT RUN
- Two specialized zones, verify exact category filter and permissions; try forged BUY/SELL against forbidden class or operation.
- Obtain quote in zone A, move to zone B, attempt old quote; reject. Overlapping zones choose nearest, same distance chooses first configured.
- Load preview of each valid catalog class, confirm no server entity/loot/physics, switch item and page, close/reopen, disconnect, die. Test on retail dedicated client (not just diag). Check preview flag/API availability and layout clipping.
- Migrate a copied ledger using dry run and candidate, verify account balances unchanged, stock and revision correct; start test server with matched config/candidate. Verify removal/clamp flags and pending guard.
- Test v1/v2 profile upgrade on copies: zone defaults and unchanged ledger; clients must use same 0.3 protocol.

## 0.4.0 additions — NOT RUN
- Exact-source compile: check ActionConstructor.RegisterActions, PlayerBase.SetActions, CCTObject, DDMPrice, map.Set, ECE flags, RPC field order, CfgVehicles/vanilla locker asset.
- Spawn terminal in an accessible test location, verify replication, collision, interaction, orientation and no duplicate after clean restart. Disable terminal or remove it on test server: trade must not proceed in its zone. F6 outside all zones must fail.
- Basket: repeat one class; verify increasing price; mix classes; fail if insufficient wallet, stock, category, current quote, or wrong trader. Reject counts 0/9 and malformed payloads. Replay same token and verify no duplicate.
- Fill inventory partway through checkout: exact ordered subset delivered, only delivered items charged, correct remaining stock. Zero available space = no charge. Two clients racing for last stock: stale quote rejected.
- Crash during cart delivery, before and after ledger commit, and before journal cleanup. Verify marker and reconcile inventory; do not mechanically retry or remove journal.
- Search, page, close or timeout clears basket; no retry after lost response. Verify UI clipping at multiple resolutions and cart estimate equals actual server total on complete checkout.
- Compare one eight-unit batch versus eight single operations; measure I/O latency, frame times, RPC load. No confirmed performance advantage until measured.

## Розширені сценарії ринку

- Увімкнути опції окремо і разом. Звірити загальну вартість інвентарю, кількість придатного луту та захист предмета в руках, екіпірованого, пошкодженого або з вмістом.
- Перевірити, що сортування застосовується на двох сторінках і в режимі Inventory. Порівняти виручку на комірку для предметів різного розміру.
- Позначити обране, перезапустити клієнт, відкрити меню, перевірити збереження позначки. Перевірити кнопку Favorites на поточній сторінці.
- Звірити суму кошика після переходу між сторінками та пошуками. Перевірити часткову доставку і відхилений checkout зі збереженням недоставлених позицій.
- Продати предмет активного замовлення. Звірити зміну запасу, балансу з бонусом, внеску й прогресу в одному записі Ledger. Перевірити на другому клієнті та після рестарту.
- Зміну ціни зафіксувати у двох пробах. Перевірити напрям та порядок записів у картці товару.

## Market Editor runtime acceptance

- In a clean client profile, rebind F7 once in DayZ Controls and verify both keys open the menu as configured.
- Connect with an unlisted Steam account and verify the editor shows Access denied and does not show trader data.
- Connect with an allowed account. Capture a trader position and facing, then walk away before confirming. Confirm and verify the NPC uses the recorded position and facing.
- Remain within 3 m past the ten-second mark, then leave. Verify the trader only appears when the space is clear. Repeat with a second player blocking the spot, then with cancel, disconnect and timeout.
- Create male and female traders with valid outfits. Check both models and Trade actions on a second client, and try to remove clothing, interact with cargo or damage the trader.
- Move a trader, duplicate its configuration, and verify the underlying stock and balance remain shared. Check that deleting requires confirmation and the deleted record stays inactive after restart.
- Add an eligible item from hands and by classname. Verify a new item appears in Items.json and ledger with the requested stock and the held item remains untouched.
- Apply individual, category and all-catalog rules. Verify purchase-only and sale-only offers, price bounds, unchanged existing stock, and stale quote rejection at the edited trader.
- Lock or deny writes to the selected trader file in an isolated profile. Verify the editor reports failure and the existing working configuration remains active.

## Local release smoke test

1. Start the matching dedicated server without mods on a copied mission and a fresh profile. For a separate server installation, include the official `battleye` directory. Record the DayZ version, command line, console output and RPT: a generic `Server creation failed` can mask `BattlEye initialization failed`, which appeared only in the server console on the local test host. Require `Player connect enabled` in the vanilla control before interpreting a modded startup failure.
2. Start the same server with the release PBO on a separate profile. Require `[DDM] Ready`. Connect a matching DayZ client with that PBO; use a configured market zone, a test catalog with a stocked item, and an allowlisted editor account.
3. At the market, press F6, select the stocked item, buy one, and record item count, wallet, stock and ledger revision. With the pristine, empty purchased item in hands, refresh and sell it back. Verify inventory, wallet and stock again. Close and reopen F6, then restart the server cleanly and recheck the ledger and inventory.
4. Press F7, open an existing trader, load an item rule, and change the filter so that item disappears. Saving must not change the hidden rule. Reload the item, apply a rule, and confirm that the market reflects the new permissions; restart and check that the rule persists.
5. On a separate copy of the test profile and character storage, interrupt the server after an inventory mutation but before journal cleanup. On restart require the market to stay locked if `Pending.json` exists. Run `python tools/inspect_recovery.py <profile>/DDM_Market` and compare the ledger, backup and journal with actual inventory. Treat the physical inventory outcome as an observation; the journal does not guarantee which inventory state DayZ persisted.

## Market UI redesign, phase 1 — NOT RUN

On a disposable dedicated server and retail client with matching builds, compare against the pre-redesign build using the same trader, profile and catalog. Record the build/PBO hash, display resolution, UI scale and client/server RPT errors.

- [ ] On 1920×1080 and 1280×720 at default UI scale, and on 2560×1440 or an ultrawide display if available, verify the catalogue has more usable space than before. Check row text, scrolling and selection with a full page and long item names. Repeat at a larger supported UI scale; no overlap, clipped controls or off-screen buttons.
- [ ] Select two different catalogue items. The right-hand pane updates preview, price and stock for each; the primary purchase action is prominent and acts on the selected item through the existing flow. Verify the empty-selection, out-of-stock and insufficient-funds states do not leave an actionable stale item.
- [ ] Type a query, including one with zero results, then click the new clear-search button. The input clears and the unsearched catalogue returns without reopening. Clear again when empty; verify unrelated filters do not reset unless that is also baseline behavior.
- [ ] Compare tab switches, filters, pagination and cart behavior to baseline: add/remove, switch tabs/pages, search/clear, checkout and rejected checkout. Verify existing selection/cart retention or reset rules, and reopen/close without stuck input.
- [ ] Confirm no RPC or economy code/protocol changes in the diff. In runtime, compare request flow and resulting inventory, stock, prices and balance with baseline for a successful purchase and a rejected one. Clearing search must not send a purchase or checkout request.

Static checks do not establish DayZ layout rendering, input/focus behavior or transaction parity. This checklist remains NOT RUN until the matching builds are exercised in DayZ; mark unavailable display configurations separately.

## Market UI redesign, 12-card catalog - NOT RUN

- [ ] With matching client/server PBOs and 25 eligible items, verify page counts 12 / 12 / 1. Click the 12th card, next/previous and the final card; the details must always match the visible selection.
- [ ] Cover 0, 1, 11, 12 and 13 matching results and a search that shrinks from page 3 to page 1. Clear search, change category and repeat with Inventory and Favorites.
- [ ] At 1280x720 and 1920x1080, test long item names, large prices, owned counts and stock labels at default and larger supported UI scales. Card and page controls must not collide.
- [ ] Confirm no mixed-version testing: the row limit is shared between client and server; the old six-row client does not support a 12-row response.

## Legacy ledger migration smoke test

When the saved ledger is v3 and the catalog matches a single (or implicit) zone, the first server start must convert stock and price history into zone 0 before writing both v4 files. Compare every account, item count and historical price point against a copy of the original; verify the original is unchanged and that a second start loads the split files. Add separate v1/v2 fixtures to confirm older orders remain paid or expired as appropriate. Multi-zone legacy ledgers and mismatches must fail closed; use the offline migration tool on a copy and choose the stock split explicitly.
