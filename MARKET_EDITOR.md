# Market Editor

The editor is included in DDM Market and has no CF or VPP requirement. Press **F7** in game. DayZ Controls → DDM Market allows rebinding the key.

## Grant access once

Enter the administrators' SteamID64 values in the server profile's `DDM_Market/Admins.json`:

```json
{"SteamIDs":["76561198000000000"]}
```

A fresh profile generates an empty list. Use actual SteamID64 values from the accounts that will edit the market. The server reads this list at startup. Editing traders, assortments and prices afterward takes effect immediately.

## Create and edit

1. Stand at the desired location and face the direction the trader should face.
2. Press F7 and choose **Create Trader**. The server records your position and horizontal direction immediately.
3. Enter a name, pick Male, Female or Terminal, and optionally enter comma-separated clothing classnames. Choose **Confirm Spawn**, close the editor and move at least 3 metres away.
4. The server waits at least ten seconds and checks the site each second until it is clear. The placement times out after two minutes. Reopen the editor and use **Cancel** to discard a pending placement. Disconnecting cancels a confirmed placement.
5. Choose a trader and **Edit Selected**. Use the name/classname search and category field, then choose **Filter**. Select an item, choose **Edit Selected Item**, set the toggles and choose **Apply Rule**.
6. **Add From Hands** takes the classname from your server-side hands and leaves the item there. **Add Class** accepts a supported installed classname. A new global item starts with zero stock, capacity 20 and a recommended base price based on its inventory size. Open Prices / Stock to set the initial and maximum stock before adding a new class.

**Move Here** and **Duplicate** capture the position using the same flow. A duplicate gets a new ID and shares the global ledger. **Delete** takes two clicks and keeps a deletion record, so the ID cannot reappear as an unrelated trader after a restart. Enable/disable and item rules leave existing stock, history and balances intact.

## Pricing and storage

A zero price inherits the global pricing rule. A fixed buy price must respect the global floor. A sell override is an upper cap on the calculated payment, so it cannot bypass demand and order reward limits. A zero max-stock override uses global capacity. A smaller max applies to purchases *from players* at this trader and does not discard shared stock above that cap. Initial stock remains a global catalog setting. A per-trader rule can retain an initial-stock value as metadata. The server uses the initial value only when adding a new class to the global catalog. It never refills shared stock when you edit or duplicate a trader.

The editor supports inventory classes with public scope and without a counted quantity. Clothing slots are owned by the world trader. Use unique compatible clothing slots. Settings and balances keep their existing compatibility locations:

| File | Purpose |
|---|---|
| `Config.json` | Existing global settings and legacy zones. |
| `Admins.json` | Dedicated SteamID64 allowlist. |
| `Items.json` | Global catalog when extended by the editor. In its absence the catalog comes from Config.json. |
| `Traders/<id>.json` | One trader, including appearance, position and item rules. |
| `Ledger.json` | Shared stock, wallet, demand, price history and order records. |
| `Pending.json`, `Ledger.previous.json` | Transaction recovery markers and backup. |

Price, stock, demand and reward records share the existing ledger write. Trader files carry their own revisions, which invalidate quotes only for the trader edited. A trader save stages and validates the candidate and keeps the previous JSON as a backup. Back up the profile with the server stopped. If a catalog update is interrupted, use `python tools/inspect_recovery.py <profile-folder>` before reconciliation. Do not reuse an old ledger with a newer catalog unless catalog and stock have been migrated together.

## Verification

See `tests/RUNTIME_CHECKLIST.md` and `tests/RESULTS.txt` for build IDs and the precise runtime coverage.
