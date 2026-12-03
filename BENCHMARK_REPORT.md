# DDM Market Benchmark Report

**Generated:** {{TIMESTAMP}}Z
**Platform:** {{PLATFORM}}
**Python Version:** {{PYTHON_VERSION}}
**DayZ Version:** {{DAYZ_VERSION}}
**Mod Version:** {{MOD_VERSION}}
**Benchmark Mode:** {{MODE}} (offline|server|client|full)

---

## Executive Summary

| Metric | Target | Measured | Status |
|--------|--------|----------|--------|
| Server Tick Time (p99) | ≤ 33.33 ms | {{TICK_P99}} ms | {{TICK_STATUS}} |
| Server Memory (p99) | ≤ 500 MB | {{MEM_P99}} MB | {{MEM_STATUS}} |
| Economy Tick (p99) | ≤ 50 ms | {{ECON_P99}} ms | {{ECON_STATUS}} |
| Hot Save Duration (p99) | ≤ 100 ms | {{SAVE_HOT_P99}} ms | {{SAVE_HOT_STATUS}} |
| Cold Save Duration (p99) | ≤ 500 ms | {{SAVE_COLD_P99}} ms | {{SAVE_COLD_STATUS}} |
| RPC Full Payload (p99) | ≤ 8192 bytes | {{RPC_FULL_P99}} bytes | {{RPC_FULL_STATUS}} |
| RPC Delta Payload (p99) | ≤ 512 bytes | {{RPC_DELTA_P99}} bytes | {{RPC_DELTA_STATUS}} |
| Round-trip Latency (p99) | ≤ 100 ms | {{RTT_P99}} ms | {{RTT_STATUS}} |
| Bandwidth (p99) | ≤ 100 KB/s | {{BW_P99}} KB/s | {{BW_STATUS}} |
| Quote TTL Hit Rate | ≥ 80% | {{QUOTE_HIT}}% | {{QUOTE_STATUS}} |
| Search 1K (p99) | ≤ 10 ms | {{SEARCH_1K_P99}} ms | {{SEARCH_1K_STATUS}} |
| Search 5K (p99) | ≤ 25 ms | {{SEARCH_5K_P99}} ms | {{SEARCH_5K_STATUS}} |
| Search 10K (p99) | ≤ 50 ms | {{SEARCH_10K_P99}} ms | {{SEARCH_10K_STATUS}} |
| Cache Hit Rate | ≥ 85% | {{CACHE_HIT}}% | {{CACHE_STATUS}} |
| Buy Single (p99) | ≤ 50 ms | {{BUY_SINGLE_P99}} ms | {{BUY_SINGLE_STATUS}} |
| Buy Cart (p99) | ≤ 100 ms | {{BUY_CART_P99}} ms | {{BUY_CART_STATUS}} |
| Buy Bulk (p99) | ≤ 200 ms | {{BUY_BULK_P99}} ms | {{BUY_BULK_STATUS}} |
| Sell Single (p99) | ≤ 50 ms | {{SELL_SINGLE_P99}} ms | {{SELL_SINGLE_STATUS}} |
| Sell Bulk (p99) | ≤ 150 ms | {{SELL_BULK_P99}} ms | {{SELL_BULK_STATUS}} |
| Concurrent Throughput | ≥ 20 TPS | {{CONCURRENT_TPS}} TPS | {{CONCURRENT_STATUS}} |
| Idempotency Overhead (p99) | ≤ 5 ms | {{IDEMP_P99}} ms | {{IDEMP_STATUS}} |
| Hot Ledger Write (p99) | ≤ 5 ms | {{HOT_LEDGER_P99}} ms | {{HOT_LEDGER_STATUS}} |
| Cold Ledger Write (p99) | ≤ 50 ms | {{COLD_LEDGER_P99}} ms | {{COLD_LEDGER_STATUS}} |
| Journal Write (p99) | ≤ 10 ms | {{JOURNAL_P99}} ms | {{JOURNAL_STATUS}} |
| Recovery Time | ≤ 30 s | {{RECOVERY}} s | {{RECOVERY_STATUS}} |
| UI Update Frame (p99) | ≤ 2 ms | {{UI_UPDATE_P99}} ms | {{UI_UPDATE_STATUS}} |
| UI ApplyDirty (p99) | ≤ 5 ms | {{UI_DIRTY_P99}} ms | {{UI_DIRTY_STATUS}} |
| Preview Load Cold (p99) | ≤ 200 ms | {{PREVIEW_COLD_P99}} ms | {{PREVIEW_COLD_STATUS}} |
| Preview Load Cached (p99) | ≤ 50 ms | {{PREVIEW_CACHED_P99}} ms | {{PREVIEW_CACHED_STATUS}} |
| UI Memory (p99) | ≤ 50 MB | {{UI_MEM_P99}} MB | {{UI_MEM_STATUS}} |

**Overall Status:** {{OVERALL_STATUS}} ({{PASSED}}/{{TOTAL}} benchmarks passed)

---

## Detailed Results

### 1. Server Performance

#### 1.1 Tick Time
```
Benchmark: DDM_Benchmark_TickTime
Iterations: {{TICK_ITERATIONS}}
Target: 60 FPS (16.67 ms/frame), 30 FPS floor (33.33 ms/frame)

Results:
  Mean:    {{TICK_MEAN}} ms
  StdDev:  {{TICK_STDDEV}} ms
  Min:     {{TICK_MIN}} ms
  p50:     {{TICK_P50}} ms
  p95:     {{TICK_P95}} ms
  p99:     {{TICK_P99}} ms
  Max:     {{TICK_MAX}} ms

Analysis: {{TICK_ANALYSIS}}
```

#### 1.2 CPU Time per Frame
```
Benchmark: DDM_Benchmark_CPUTime
Iterations: {{CPU_ITERATIONS}}

Results:
  Mean:    {{CPU_MEAN}} ms
  p50:     {{CPU_P50}} ms
  p95:     {{CPU_P95}} ms
  p99:     {{CPU_P99}} ms

Analysis: {{CPU_ANALYSIS}}
```

#### 1.3 Memory Usage
```
Benchmark: DDM_Benchmark_Memory
Duration: {{MEM_DURATION}} sec
Interval: {{MEM_INTERVAL}} sec
Samples:  {{MEM_SAMPLES}}

Results:
  Mean:    {{MEM_MEAN}} MB
  p50:     {{MEM_P50}} MB
  p95:     {{MEM_P95}} MB
  p99:     {{MEM_P99}} MB
  Peak:    {{MEM_MAX}} MB

Analysis: {{MEM_ANALYSIS}}
```

#### 1.4 Economy Tick Duration
```
Benchmark: DDM_Benchmark_EconomyTick
Iterations: {{ECON_ITERATIONS}}

Results:
  Mean:    {{ECON_MEAN}} ms
  p50:     {{ECON_P50}} ms
  p95:     {{ECON_P95}} ms
  p99:     {{ECON_P99}} ms

Analysis: {{ECON_ANALYSIS}}
```

#### 1.5 Save Duration
```
Benchmark: DDM_Benchmark_Save
Hot Save Iterations: {{SAVE_HOT_ITER}}
Cold Save Iterations: {{SAVE_COLD_ITER}}

Hot Save Results:
  Mean:    {{SAVE_HOT_MEAN}} ms
  p50:     {{SAVE_HOT_P50}} ms
  p95:     {{SAVE_HOT_P95}} ms
  p99:     {{SAVE_HOT_P99}} ms

Cold Save Results:
  Mean:    {{SAVE_COLD_MEAN}} ms
  p50:     {{SAVE_COLD_P50}} ms
  p95:     {{SAVE_COLD_P95}} ms
  p99:     {{SAVE_COLD_P99}} ms

Analysis: {{SAVE_ANALYSIS}}
```

---

### 2. Network Performance

#### 2.1 RPC Payload Sizes
```
Benchmark: DDM_Benchmark_RPCPayload
Full Payload Iterations: {{RPC_FULL_ITER}}
Delta Payload Iterations: {{RPC_DELTA_ITER}}

Full Payload Results:
  Mean:    {{RPC_FULL_MEAN}} bytes
  p50:     {{RPC_FULL_P50}} bytes
  p95:     {{RPC_FULL_P95}} bytes
  p99:     {{RPC_FULL_P99}} bytes

Delta Payload Results:
  Mean:    {{RPC_DELTA_MEAN}} bytes
  p50:     {{RPC_DELTA_P50}} bytes
  p95:     {{RPC_DELTA_P95}} bytes
  p99:     {{RPC_DELTA_P99}} bytes

Analysis: {{RPC_ANALYSIS}}
```

#### 2.2 Round-trip Latency
```
Benchmark: DDM_Benchmark_RTT (Client)
Iterations: {{RTT_ITERATIONS}}

Results:
  Mean:    {{RTT_MEAN}} ms
  p50:     {{RTT_P50}} ms
  p95:     {{RTT_P95}} ms
  p99:     {{RTT_P99}} ms

Analysis: {{RTT_ANALYSIS}}
```

#### 2.3 Bandwidth Usage
```
Benchmark: DDM_Benchmark_Bandwidth
Duration: {{BW_DURATION}} sec

Results:
  Mean:    {{BW_MEAN}} KB/s
  p50:     {{BW_P50}} KB/s
  p95:     {{BW_P95}} KB/s
  p99:     {{BW_P99}} KB/s
  Peak:    {{BW_MAX}} KB/s
  Total:   {{BW_TOTAL}} MB

Analysis: {{BW_ANALYSIS}}
```

#### 2.4 Quote TTL Effectiveness
```
Benchmark: DDM_Benchmark_QuoteTTL
Lookups: {{QUOTE_LOOKUPS}}

Results:
  Hits:     {{QUOTE_HITS}}
  Misses:   {{QUOTE_MISSES}}
  Hit Rate: {{QUOTE_HIT_RATE}}%

Analysis: {{QUOTE_ANALYSIS}}
```

---

### 3. Search Performance

#### 3.1 Query Time vs Catalog Size
```
Benchmark: DDM_Benchmark_Search
Iterations per size: {{SEARCH_ITER}}

1K Items:
  Mean:    {{SEARCH_1K_MEAN}} ms
  p50:     {{SEARCH_1K_P50}} ms
  p95:     {{SEARCH_1K_P95}} ms
  p99:     {{SEARCH_1K_P99}} ms

5K Items:
  Mean:    {{SEARCH_5K_MEAN}} ms
  p50:     {{SEARCH_5K_P50}} ms
  p95:     {{SEARCH_5K_P95}} ms
  p99:     {{SEARCH_5K_P99}} ms

10K Items:
  Mean:    {{SEARCH_10K_MEAN}} ms
  p50:     {{SEARCH_10K_P50}} ms
  p95:     {{SEARCH_10K_P95}} ms
  p99:     {{SEARCH_10K_P99}} ms

Analysis: {{SEARCH_ANALYSIS}}
```

#### 3.2 Cache Hit Rate
```
Benchmark: DDM_Benchmark_CacheHitRate
Iterations: {{CACHE_ITER}}

Results:
  Hit Rate: {{CACHE_HIT_RATE}}%

Analysis: {{CACHE_ANALYSIS}}
```

#### 3.3 Index Build Time
```
Benchmark: DDM_Benchmark_Search (Index Build)
Catalog Size: 10K

Results:
  Mean:    {{INDEX_BUILD_MEAN}} ms
  p50:     {{INDEX_BUILD_P50}} ms
  p95:     {{INDEX_BUILD_P95}} ms
  p99:     {{INDEX_BUILD_P99}} ms

Analysis: {{INDEX_BUILD_ANALYSIS}}
```

---

### 4. Transaction Performance

#### 4.1 Buy Latency
```
Benchmark: DDM_Benchmark_Buy
Iterations per type: {{BUY_ITER}}

Single Item:
  Mean:    {{BUY_SINGLE_MEAN}} ms
  p50:     {{BUY_SINGLE_P50}} ms
  p95:     {{BUY_SINGLE_P95}} ms
  p99:     {{BUY_SINGLE_P99}} ms

Cart (5 items):
  Mean:    {{BUY_CART_MEAN}} ms
  p50:     {{BUY_CART_P50}} ms
  p95:     {{BUY_CART_P95}} ms
  p99:     {{BUY_CART_P99}} ms

Bulk (20 items):
  Mean:    {{BUY_BULK_MEAN}} ms
  p50:     {{BUY_BULK_P50}} ms
  p95:     {{BUY_BULK_P95}} ms
  p99:     {{BUY_BULK_P99}} ms

Analysis: {{BUY_ANALYSIS}}
```

#### 4.2 Sell Latency
```
Benchmark: DDM_Benchmark_Sell
Iterations per type: {{SELL_ITER}}

Single Item:
  Mean:    {{SELL_SINGLE_MEAN}} ms
  p50:     {{SELL_SINGLE_P50}} ms
  p95:     {{SELL_SINGLE_P95}} ms
  p99:     {{SELL_SINGLE_P99}} ms

Bulk (20 items):
  Mean:    {{SELL_BULK_MEAN}} ms
  p50:     {{SELL_BULK_P50}} ms
  p95:     {{SELL_BULK_P95}} ms
  p99:     {{SELL_BULK_P99}} ms

Analysis: {{SELL_ANALYSIS}}
```

#### 4.3 Concurrent Throughput
```
Benchmark: DDM_Benchmark_ConcurrentTX
Threads: {{CONCURRENT_THREADS}}
TX/Thread: {{CONCURRENT_TX_PER_THREAD}}

Results:
  Duration:    {{CONCURRENT_DURATION}} ms
  Throughput:  {{CONCURRENT_TPS}} TPS

Analysis: {{CONCURRENT_ANALYSIS}}
```

#### 4.4 Idempotency Overhead
```
Benchmark: DDM_Benchmark_Idempotency
Iterations: {{IDEMP_ITER}}
Unique Keys: {{IDEMP_UNIQUE}}

Results:
  Mean:    {{IDEMP_MEAN}} ms
  p50:     {{IDEMP_P50}} ms
  p95:     {{IDEMP_P95}} ms
  p99:     {{IDEMP_P99}} ms

Analysis: {{IDEMP_ANALYSIS}}
```

---

### 5. Persistence Performance

#### 5.1 Hot Ledger Write
```
Benchmark: DDM_Benchmark_HotLedgerWrite
Iterations: {{HOT_LEDGER_ITER}}

Results:
  Mean:    {{HOT_LEDGER_MEAN}} ms
  p50:     {{HOT_LEDGER_P50}} ms
  p95:     {{HOT_LEDGER_P95}} ms
  p99:     {{HOT_LEDGER_P99}} ms

Analysis: {{HOT_LEDGER_ANALYSIS}}
```

#### 5.2 Cold Ledger Write
```
Benchmark: DDM_Benchmark_ColdLedgerWrite
Iterations: {{COLD_LEDGER_ITER}}

Results:
  Mean:    {{COLD_LEDGER_MEAN}} ms
  p50:     {{COLD_LEDGER_P50}} ms
  p95:     {{COLD_LEDGER_P95}} ms
  p99:     {{COLD_LEDGER_P99}} ms

Analysis: {{COLD_LEDGER_ANALYSIS}}
```

#### 5.3 Journal Write
```
Benchmark: DDM_Benchmark_JournalWrite
Iterations: {{JOURNAL_ITER}}

Results:
  Mean:    {{JOURNAL_MEAN}} ms
  p50:     {{JOURNAL_P50}} ms
  p95:     {{JOURNAL_P95}} ms
  p99:     {{JOURNAL_P99}} ms

Analysis: {{JOURNAL_ANALYSIS}}
```

#### 5.4 Recovery Time
```
Benchmark: DDM_Benchmark_Recovery

Results:
  Duration: {{RECOVERY_DURATION}} ms ({{RECOVERY_DURATION_S}} s)

Analysis: {{RECOVERY_ANALYSIS}}
```

---

### 6. UI Performance (Client)

#### 6.1 Update() Frame Time
```
Benchmark: DDM_Benchmark_UI_Update
Frames: {{UI_UPDATE_FRAMES}}

Results:
  Mean:    {{UI_UPDATE_MEAN}} ms
  p50:     {{UI_UPDATE_P50}} ms
  p95:     {{UI_UPDATE_P95}} ms
  p99:     {{UI_UPDATE_P99}} ms

Analysis: {{UI_UPDATE_ANALYSIS}}
```

#### 6.2 ApplyDirty() Time
```
Benchmark: DDM_Benchmark_UI_ApplyDirty
Iterations: {{UI_DIRTY_ITER}}

Results:
  Mean:    {{UI_DIRTY_MEAN}} ms
  p50:     {{UI_DIRTY_P50}} ms
  p95:     {{UI_DIRTY_P95}} ms
  p99:     {{UI_DIRTY_P99}} ms

Analysis: {{UI_DIRTY_ANALYSIS}}
```

#### 6.3 Preview Load Time
```
Benchmark: DDM_Benchmark_UI_Preview
Iterations per type: {{PREVIEW_ITER}}

Cold Load:
  Mean:    {{PREVIEW_COLD_MEAN}} ms
  p50:     {{PREVIEW_COLD_P50}} ms
  p95:     {{PREVIEW_COLD_P95}} ms
  p99:     {{PREVIEW_COLD_P99}} ms

Cached Load:
  Mean:    {{PREVIEW_CACHED_MEAN}} ms
  p50:     {{PREVIEW_CACHED_P50}} ms
  p95:     {{PREVIEW_CACHED_P95}} ms
  p99:     {{PREVIEW_CACHED_P99}} ms

Analysis: {{PREVIEW_ANALYSIS}}
```

#### 6.4 UI Memory Usage
```
Benchmark: DDM_Benchmark_UI_Memory
Samples: {{UI_MEM_SAMPLES}}

Results:
  Mean:    {{UI_MEM_MEAN}} MB
  p50:     {{UI_MEM_P50}} MB
  p95:     {{UI_MEM_P95}} MB
  p99:     {{UI_MEM_P99}} MB
  Peak:    {{UI_MEM_MAX}} MB

Analysis: {{UI_MEM_ANALYSIS}}
```

---

## Comparison Baseline: Expansion Market

| Metric | DDM Market | Expansion Market | Delta | Notes |
|--------|------------|------------------|-------|-------|
| Tick Time (p99) | {{TICK_P99}} ms | {{EXP_TICK_P99}} ms | {{TICK_DELTA}} ms | |
| Memory (p99) | {{MEM_P99}} MB | {{EXP_MEM_P99}} MB | {{MEM_DELTA}} MB | |
| Search 10K (p99) | {{SEARCH_10K_P99}} ms | {{EXP_SEARCH_10K_P99}} ms | {{SEARCH_10K_DELTA}} ms | |
| Buy Single (p99) | {{BUY_SINGLE_P99}} ms | {{EXP_BUY_SINGLE_P99}} ms | {{BUY_SINGLE_DELTA}} ms | |
| Concurrent TPS | {{CONCURRENT_TPS}} | {{EXP_CONCURRENT_TPS}} | {{CONCURRENT_DELTA}} | |
| Recovery Time | {{RECOVERY_DURATION_S}} s | {{EXP_RECOVERY_S}} s | {{RECOVERY_DELTA}} s | |

---

## Environment Details

### Server Configuration
```
DayZ Version: {{DAYZ_VERSION}}
Server Config: {{SERVER_CONFIG}}
Mods Loaded: {{MODS_LIST}}
Player Count: {{PLAYER_COUNT}}
Active Traders: {{TRADER_COUNT}}
Catalog Size: {{CATALOG_SIZE}}
```

### Hardware
```
CPU: {{CPU_MODEL}}
RAM: {{RAM_GB}} GB
Storage: {{STORAGE_TYPE}}
Network: {{NETWORK_SPEED}}
OS: {{OS_VERSION}}
```

### Client Configuration (if applicable)
```
Client Count: {{CLIENT_COUNT}}
Resolution: {{RESOLUTION}}
Graphics Preset: {{GRAPHICS_PRESET}}
```

---

## Recommendations

### Critical (FAIL)
{{CRITICAL_RECOMMENDATIONS}}

### Warnings (Near Threshold)
{{WARNING_RECOMMENDATIONS}}

### Optimizations (PASS but improvable)
{{OPTIMIZATION_RECOMMENDATIONS}}

---

## Appendix: Raw Data

### JSON Export
```json
{{JSON_DATA}}
```

### Command Reference
```bash
# Offline benchmarks (no DayZ needed)
python tools/benchmark_suite.py offline --output-json results.json --output-md results.md

# In-game server benchmarks (requires dedicated server)
python tools/benchmark_suite.py server --host 127.0.0.1 --port 2302

# In-game client benchmarks (requires 2+ clients)
python tools/benchmark_suite.py client --host 127.0.0.1 --port 2302

# Full suite
python tools/benchmark_suite.py full --host 127.0.0.1 --port 2302

# Custom thresholds
python tools/benchmark_suite.py offline --thresholds custom_thresholds.json
```

### In-Game Commands (ScriptConsole)
```
# Server commands
DDM_Benchmark_TickTime 1000
DDM_Benchmark_CPUTime 1000
DDM_Benchmark_Memory 5 300
DDM_Benchmark_EconomyTick 100
DDM_Benchmark_Save hot 10
DDM_Benchmark_Save cold 5
DDM_Benchmark_RPCPayload full 100
DDM_Benchmark_RPCPayload delta 100
DDM_Benchmark_Bandwidth 60
DDM_Benchmark_QuoteTTL 1000
DDM_Benchmark_Search 1000 100
DDM_Benchmark_Search 5000 100
DDM_Benchmark_Search 10000 100
DDM_Benchmark_Buy single 50
DDM_Benchmark_Buy cart 50
DDM_Benchmark_Buy bulk 50
DDM_Benchmark_Sell single 50
DDM_Benchmark_Sell bulk 50
DDM_Benchmark_ConcurrentTX 10 100
DDM_Benchmark_Idempotency 10000
DDM_Benchmark_HotLedgerWrite 100
DDM_Benchmark_ColdLedgerWrite 20
DDM_Benchmark_JournalWrite 100
DDM_Benchmark_Recovery

# Client commands
DDM_Benchmark_UI_Update 1000
DDM_Benchmark_UI_ApplyDirty 100
DDM_Benchmark_UI_Preview cold 20
DDM_Benchmark_UI_Preview cached 20

# Help
DDM_Benchmark_Help
DDM_Benchmark_RunAll
```

---

*Report generated by DDM Market Benchmark Suite v1.0*
*Template version: 1.0*