# Changelog

## Unreleased

- Refuse overlapping journals and verify the promoted journal before item changes. Remove the unused speculative refund path.
- Reject inconsistent bulk sale plans, prune expired request records and re-arm delayed persistence after direct saves.
- Filter the current snapshot, guard missing try-on inventories and distinguish Buy (green), Sell (red) and Sell all (blue).
- Build only from DDM_Market/. Remove the outdated addon mirror and validate both icon scales and the catalog grid in CI.

## 0.6.0 development

- Added bounded demand statistics, configurable prices, coordinated orders, market bulletin and price history.
- Added offline Central Economy configuration generation, four presets, Expansion import and a read-only recovery report.
- Added the F7 Market Editor with an independent SteamID64 allowlist, delayed placement, male and female trader models, persistent trader files and per-trader quote revisions.
- Added trader assortments, per-item buy/sell flags, price and capacity overrides, category toggles and additions from hands or classname.
- The bundled editor and regular market do not require CF or VPP. Server and clients must use the same PBO protocol version.
- Restyled the Market and Editor in black and white, with a 256×128 icon atlas, compact item metrics, pointer hints, and a green Buy label only while hovered.
- The selected item's catalog facts come from the installed game configuration. Current ammunition, condition, quantity and liquid are displayed only when the matching item is in the player's hands; market price, stock and demand come from the server snapshot.
- Rebuilt the Market menu as a compact graphite layout with a category rail, two-column product cards, automatic selected-item preview, and separate inventory and basket actions. The shared atlas supplies fine borders and control states.
