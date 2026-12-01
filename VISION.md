# DDM Market — Product vision

Status: proposed product requirements, not implemented features. Current baseline: 0.4.0-alpha.

## Product thesis
DDM Market is a standalone player-driven economic simulation for DayZ. A shop is only one interface to the economy. The objective is to make scarcity, logistics, production and trade create meaningful survival gameplay, while allowing server owners to operate predictable and auditable economies.

## Differentiators
- Regional inventories with stable market IDs, independent stock and demand signals.
- Demand-aware pricing: time-decayed sales data, stock pressure, configurable price floors/ceilings, bounded daily moves and anti-manipulation safeguards. Keep a simple fixed-price mode.
- Supply chains: finite sources, configurable shipment capacity, travel/delivery delay and stock transfers; simulated by default, optional physical cargo integrations later.
- Dynamic procurement contracts: player deliveries replenish actual regional stock; escrow, caps, expiry, idempotent settlement.
- Player buy/sell orders: escrow of funds/items, exact condition and quantity, partial fills, expiry, cancellation and audit.
- Optional player-owned shops and production recipes, with explicit resource inputs, outputs and limits.
- Economy intelligence: transaction-derived price history, regional comparisons, money sources/sinks, concentration, turnover and anomaly reports; avoid unbounded in-memory history.
- Offline deterministic economy simulator: replay seeded workloads, evaluate scarcity, arbitrage, inflation and failure scenarios before enabling changes.
- Optional economic events and policy controls: bounded effects, duration, cooldown, explicit admin override and audit.

Competitor feature parity (NPC, inventory sale, physical currencies, condition/quantity, attachments, cross-page cart, vehicles, banks, migration) remains necessary, but is not the core differentiation. Do not claim a feature is industry-first without verification.

## Release order and gates
1. 0.4.x: exact-source Enforce compile, signed test build, two-client runtime QA and persistence fault injection. Resolve global transaction contention and ambiguous inventory/ledger states before adding real-money-like gameplay systems. Do not claim atomicity across DayZ persistence and JSON without proof.
2. 0.5.x: core parity: NPC interaction, inventory sale, stacks/condition, multi-page cart; per-account and per-market isolation where safe.
3. 0.6.x: regional inventory migration, deterministic stock/demand pricing, price history and configurable supply transfers. Global wallet may remain shared; market inventories must be independently keyed.
4. 0.7.x: procurement contracts and logistics, tested with conservation of stock and currency, expiration and restart recovery.
5. 0.8.x: player order book and escrow; businesses/production only once item custody and recovery are validated.
6. 0.9.x: admin tools, import from existing market systems, simulator, operational metrics and performance comparison.
7. 1.0: production release only when correctness and deployment gates pass. Versions are indicative, not deadlines.

## Engineering acceptance criteria
- Server authoritative; validate all IDs, identity, session, distance, stock, quantities, ownership, price and permissions.
- Replay/duplicate requests must not create extra items or money; no silent balance or stock changes. Define failure/recovery behavior and test disconnects, restarts, partial fulfillment and crash windows.
- Deterministic simulation with integer currency, bounded arithmetic, explicit sources/sinks, conserved transfers and reproducible event logs.
- No unbounded scans or per-frame global simulation. Scheduled bounded batches, dirty-state updates, bounded queues and caches; instrumentation for tick cost, RPC and persistence I/O.
- Optional modules must impose no recurring work when disabled; no mandatory CF/Expansion dependencies.
- Stable versioned config, dry-run migration, backups, rollback instructions; no deletion of ambiguous pending transactions.
- Benchmark against Expansion/TraderX under comparable map, hardware, player workload and catalog. Report server tick/frame time, RPC bytes, p50/p95 checkout, memory, persistence latency and failures. Targets are not measured achievements.
- Runtime QA is a release gate. Python model/structural tests are valuable but do not replace Enforce compilation or DayZ testing.

## First showcase
A northern market runs short on fuel, while a southern supplier holds stock. Demand raises northern prices within configured bounds. A procurement contract appears, a player transfers real fuel, and completion updates northern stock, player balance and history once. A restart or duplicate RPC cannot pay the contract twice. The administrator can reproduce the scenario offline and inspect the audit.

This document is a design direction; features require implementation and validation.
