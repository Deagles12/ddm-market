#!/usr/bin/env python3
"""
DDM Market Benchmark Suite
Comprehensive offline and in-game performance benchmarking for DDM Market mod.
"""

import json
import time
import statistics
import sys
import os
import subprocess
import argparse
import platform
from datetime import datetime
from typing import Dict, List, Any, Optional, Callable
from dataclasses import dataclass, field, asdict
from collections import defaultdict
import threading
import random
import hashlib


@dataclass
class BenchmarkResult:
    """Single benchmark measurement result."""
    name: str
    mode: str
    iterations: int
    values: List[float]
    unit: str
    p50: float = 0.0
    p95: float = 0.0
    p99: float = 0.0
    mean: float = 0.0
    stddev: float = 0.0
    min_val: float = 0.0
    max_val: float = 0.0
    timestamp: str = ""
    metadata: Dict[str, Any] = field(default_factory=dict)
    passed: bool = True
    threshold: Optional[float] = None

    def __post_init__(self):
        if not self.timestamp:
            self.timestamp = datetime.utcnow().isoformat() + 'Z'
        if self.values:
            self._calculate_percentiles()

    def _calculate_percentiles(self):
        sorted_vals = sorted(self.values)
        n = len(sorted_vals)
        self.min_val = sorted_vals[0]
        self.max_val = sorted_vals[-1]
        self.mean = statistics.mean(sorted_vals)
        self.stddev = statistics.stdev(sorted_vals) if n > 1 else 0.0
        # Use proper percentile calculation with interpolation
        self.p50 = self._percentile(sorted_vals, 0.5)
        self.p95 = self._percentile(sorted_vals, 0.95)
        self.p99 = self._percentile(sorted_vals, 0.99)

    def _percentile(self, sorted_vals, p):
        """Calculate percentile with linear interpolation."""
        n = len(sorted_vals)
        if n == 1:
            return sorted_vals[0]
        index = (n - 1) * p
        lower = int(index)
        upper = min(lower + 1, n - 1)
        weight = index - lower
        return sorted_vals[lower] * (1 - weight) + sorted_vals[upper] * weight


@dataclass
class BenchmarkThresholds:
    """Performance thresholds for PASS/FAIL criteria."""
    # Server Performance
    tick_time_p50_ms: float = 16.67  # 60 FPS target
    tick_time_p99_ms: float = 33.33  # 30 FPS floor
    cpu_time_per_frame_ms: float = 10.0
    memory_usage_mb: float = 500.0
    economy_tick_duration_ms: float = 50.0
    save_duration_hot_ms: float = 100.0
    save_duration_cold_ms: float = 500.0

    # Network Performance
    rpc_payload_full_bytes: float = 8192.0
    rpc_payload_delta_bytes: float = 512.0
    round_trip_latency_ms: float = 100.0
    bandwidth_kbps: float = 100.0
    quote_ttl_hit_rate: float = 0.8

    # Search Performance
    query_time_1k_ms: float = 10.0
    query_time_5k_ms: float = 25.0
    query_time_10k_ms: float = 50.0
    cache_hit_rate: float = 0.85
    index_build_10k_ms: float = 1000.0

    # Transaction Performance
    buy_latency_single_ms: float = 50.0
    buy_latency_cart_ms: float = 100.0
    buy_latency_bulk_ms: float = 200.0
    sell_latency_single_ms: float = 50.0
    sell_latency_bulk_ms: float = 150.0
    concurrent_throughput_tps: float = 20.0
    idempotency_overhead_ms: float = 5.0

    # Persistence Performance
    hot_ledger_write_ms: float = 5.0
    cold_ledger_write_ms: float = 50.0
    journal_write_ms: float = 10.0
    recovery_time_s: float = 30.0

    # UI Performance
    update_frame_time_ms: float = 2.0
    apply_dirty_ms: float = 5.0
    preview_load_cold_ms: float = 200.0
    preview_load_cached_ms: float = 50.0
    ui_memory_mb: float = 50.0


DEFAULT_THRESHOLDS = BenchmarkThresholds()


class MetricsCollector:
    """Collects and aggregates benchmark metrics."""

    def __init__(self):
        self.results: List[BenchmarkResult] = []
        self.lock = threading.Lock()

    def add_result(self, result: BenchmarkResult):
        with self.lock:
            self.results.append(result)

    def get_results(self) -> List[BenchmarkResult]:
        with self.lock:
            return list(self.results)

    def export_json(self, path: str):
        data = {
            "timestamp": datetime.utcnow().isoformat() + 'Z',
            "platform": platform.platform(),
            "python_version": sys.version,
            "results": [asdict(r) for r in self.results]
        }
        with open(path, 'w') as f:
            json.dump(data, f, indent=2)

    def export_markdown(self, path: str):
        with open(path, 'w', encoding='utf-8') as f:
            f.write("# DDM Market Benchmark Report\n\n")
            f.write(f"**Generated:** {datetime.utcnow().isoformat()}Z\n")
            f.write(f"**Platform:** {platform.platform()}\n\n")

            for result in self.results:
                status = "PASS" if result.passed else "FAIL"
                f.write(f"## {result.name} [{status}]\n\n")
                f.write(f"- **Mode:** {result.mode}\n")
                f.write(f"- **Iterations:** {result.iterations}\n")
                f.write(f"- **Unit:** {result.unit}\n")
                f.write(f"- **Mean:** {result.mean:.2f} {result.unit}\n")
                f.write(f"- **StdDev:** {result.stddev:.2f} {result.unit}\n")
                f.write(f"- **Min/Max:** {result.min_val:.2f} / {result.max_val:.2f} {result.unit}\n")
                f.write(f"- **p50:** {result.p50:.2f} {result.unit}\n")
                f.write(f"- **p95:** {result.p95:.2f} {result.unit}\n")
                f.write(f"- **p99:** {result.p99:.2f} {result.unit}\n")
                if result.threshold:
                    f.write(f"- **Threshold:** {result.threshold} {result.unit}\n")
                f.write(f"- **Timestamp:** {result.timestamp}\n")
                if result.metadata:
                    f.write(f"- **Metadata:** {json.dumps(result.metadata)}\n")
                f.write("\n")


def measure_time(func: Callable) -> float:
    """Measure execution time in milliseconds."""
    start = time.perf_counter()
    func()
    end = time.perf_counter()
    return (end - start) * 1000.0


def run_iterations(func: Callable, iterations: int, warmup: int = 3) -> List[float]:
    """Run function multiple times with warmup."""
    # Warmup
    for _ in range(warmup):
        func()

    # Measured runs
    results = []
    for _ in range(iterations):
        results.append(measure_time(func))
    return results


class OfflineBenchmarks:
    """Pure Python benchmarks - no DayZ required."""

    def __init__(self, collector: MetricsCollector, thresholds: BenchmarkThresholds):
        self.collector = collector
        self.thresholds = thresholds

    def benchmark_search_index(self):
        """Benchmark search index operations."""
        import bisect

        # Simulate catalog sizes
        for size in [1000, 5000, 10000]:
            # Build index
            items = [{"id": i, "name": f"item_{i}", "price": random.randint(1, 10000), "category": f"cat_{i % 20}"} for i in range(size)]

            # Index by name (sorted list for bisect)
            names = sorted([item["name"] for item in items])

            def build_index():
                return sorted([item["name"] for item in items])

            def query_index():
                target = f"item_{random.randint(0, size-1)}"
                idx = bisect.bisect_left(names, target)
                return idx < len(names) and names[idx] == target

            # Index build time
            build_times = run_iterations(build_index, 10)
            result = BenchmarkResult(
                name=f"Search Index Build ({size} items)",
                mode="offline",
                iterations=10,
                values=build_times,
                unit="ms",
                threshold=self.thresholds.index_build_10k_ms if size == 10000 else None,
                metadata={"catalog_size": size}
            )
            result.passed = result.p99 <= (result.threshold or float('inf'))
            self.collector.add_result(result)

            # Query time
            query_times = run_iterations(query_index, 100)
            threshold = {
                1000: self.thresholds.query_time_1k_ms,
                5000: self.thresholds.query_time_5k_ms,
                10000: self.thresholds.query_time_10k_ms
            }[size]
            result = BenchmarkResult(
                name=f"Search Query ({size} items)",
                mode="offline",
                iterations=100,
                values=query_times,
                unit="ms",
                threshold=threshold,
                metadata={"catalog_size": size}
            )
            result.passed = result.p99 <= threshold
            self.collector.add_result(result)

    def benchmark_cache_hit_rate(self):
        """Benchmark LRU cache performance."""
        from functools import lru_cache

        cache = {}
        cache_hits = 0
        cache_misses = 0

        @lru_cache(maxsize=1000)
        def cached_lookup(key):
            time.sleep(0.001)  # Simulate DB lookup
            return {"data": key * 2}

        def test_cache():
            nonlocal cache_hits, cache_misses
            key = random.randint(0, 999)
            # Check if key would be in cache by checking cache_info
            info = cached_lookup.cache_info()
            # We can't directly check, so simulate hit/miss tracking
            if key in cache:
                cache_hits += 1
            else:
                cache_misses += 1
                cache[key] = True
            cached_lookup(key)

        # Fill cache first
        for i in range(1000):
            cached_lookup(i)
            cache[i] = True

        run_iterations(test_cache, 10000)
        total = cache_hits + cache_misses
        hit_rate = cache_hits / total if total > 0 else 0

        result = BenchmarkResult(
            name="Cache Hit Rate",
            mode="offline",
            iterations=10000,
            values=[hit_rate * 100],
            unit="%",
            threshold=self.thresholds.cache_hit_rate * 100,
            metadata={"hits": cache_hits, "misses": cache_misses}
        )
        result.passed = hit_rate >= self.thresholds.cache_hit_rate
        self.collector.add_result(result)

    def benchmark_serialization(self):
        """Benchmark JSON/msgpack serialization."""
        import json

        # Test data structures
        small = {"id": 1, "name": "test", "price": 100}
        medium = {"items": [{"id": i, "name": f"item_{i}", "price": i*10} for i in range(100)]}
        large = {"catalog": [{"id": i, "name": f"item_{i}", "price": i*10, "tags": ["a","b","c"]} for i in range(1000)]}

        for name, data in [("Small", small), ("Medium", medium), ("Large", large)]:
            def serialize():
                return json.dumps(data)

            def deserialize():
                return json.loads(json.dumps(data))

            ser_times = run_iterations(serialize, 100)
            deser_times = run_iterations(deserialize, 100)

            for op_name, times in [("Serialize", ser_times), ("Deserialize", deser_times)]:
                result = BenchmarkResult(
                    name=f"JSON {op_name} ({name})",
                    mode="offline",
                    iterations=100,
                    values=times,
                    unit="ms",
                    metadata={"data_size": len(json.dumps(data))}
                )
                self.collector.add_result(result)

    def benchmark_memory_usage(self):
        """Benchmark memory allocation patterns."""
        import gc
        import sys

        gc.collect()
        baseline = sys.getsizeof({})

        def allocate_objects():
            objs = []
            for i in range(10000):
                objs.append({"id": i, "data": "x" * 100})
            return objs

        def allocate_and_free():
            objs = allocate_objects()
            del objs
            gc.collect()

        times = run_iterations(allocate_and_free, 50)
        result = BenchmarkResult(
            name="Memory Allocation (10k objects)",
            mode="offline",
            iterations=50,
            values=times,
            unit="ms",
            metadata={"object_count": 10000}
        )
        self.collector.add_result(result)

    def benchmark_concurrent_transactions(self):
        """Benchmark transaction processing simulation."""
        import threading
        from queue import Queue

        results_queue = Queue()
        lock = threading.Lock()
        processed = 0

        def worker():
            nonlocal processed
            for _ in range(100):
                with lock:
                    processed += 1
                time.sleep(0.0001)  # Simulate work

        def run_concurrent():
            nonlocal processed
            processed = 0
            threads = [threading.Thread(target=worker) for _ in range(10)]
            start = time.perf_counter()
            for t in threads:
                t.start()
            for t in threads:
                t.join()
            return (time.perf_counter() - start) * 1000

        times = run_iterations(run_concurrent, 20)
        tps = 1000 / (statistics.mean(times) / 1000)  # transactions per second

        result = BenchmarkResult(
            name="Concurrent Transaction Throughput",
            mode="offline",
            iterations=20,
            values=[tps],
            unit="TPS",
            threshold=self.thresholds.concurrent_throughput_tps,
            metadata={"threads": 10, "tx_per_thread": 100}
        )
        result.passed = tps >= self.thresholds.concurrent_throughput_tps
        self.collector.add_result(result)

    def benchmark_idempotency(self):
        """Benchmark idempotency key checking overhead."""
        seen_keys = set()

        def check_idempotency():
            key = hashlib.sha256(str(random.random()).encode()).hexdigest()[:32]
            is_new = key not in seen_keys
            seen_keys.add(key)
            return is_new

        times = run_iterations(check_idempotency, 10000)
        result = BenchmarkResult(
            name="Idempotency Key Check",
            mode="offline",
            iterations=10000,
            values=times,
            unit="ms",
            threshold=self.thresholds.idempotency_overhead_ms,
            metadata={"unique_keys": len(seen_keys)}
        )
        result.passed = result.p99 <= self.thresholds.idempotency_overhead_ms
        self.collector.add_result(result)

    def run_all(self):
        print("Running offline benchmarks...")
        self.benchmark_search_index()
        self.benchmark_cache_hit_rate()
        self.benchmark_serialization()
        self.benchmark_memory_usage()
        self.benchmark_concurrent_transactions()
        self.benchmark_idempotency()
        print("Offline benchmarks complete.")


class InGameBenchmarkClient:
    """Client for communicating with in-game benchmark commands."""

    def __init__(self, host: str = "127.0.0.1", port: int = 2302):
        self.host = host
        self.port = port
        self.connected = False

    def connect(self) -> bool:
        """Attempt to connect to DayZ server via RCON or similar."""
        # Placeholder - would use RCON or dayz-mcp bridge
        return False

    def run_command(self, command: str) -> Dict[str, Any]:
        """Execute benchmark command in-game."""
        # Placeholder - would execute via dayz-mcp or RCON
        return {"success": False, "error": "Not connected"}

    def get_metrics(self) -> Dict[str, Any]:
        """Fetch current performance metrics from server."""
        return self.run_command("DDM_Benchmark_GetMetrics")


class InGameBenchmarks:
    """In-game benchmarks requiring DayZ server/client."""

    def __init__(self, collector: MetricsCollector, thresholds: BenchmarkThresholds, client: InGameBenchmarkClient):
        self.collector = collector
        self.thresholds = thresholds
        self.client = client

    def benchmark_server_tick(self):
        """Measure server tick time percentiles."""
        if not self.client.connected:
            self._add_skipped("Server Tick Time", "Not connected to server")
            return

        # Would execute: DDM_Benchmark_TickTime 1000
        # Collect p50, p95, p99 from DiagMenu or script
        result = BenchmarkResult(
            name="Server Tick Time",
            mode="server",
            iterations=1000,
            values=[],  # Filled from in-game
            unit="ms",
            threshold=self.thresholds.tick_time_p99_ms,
            metadata={"source": "DiagMenu/ScriptConsole"}
        )
        self.collector.add_result(result)

    def benchmark_memory(self):
        """Measure server memory usage."""
        if not self.client.connected:
            self._add_skipped("Server Memory", "Not connected to server")
            return

        result = BenchmarkResult(
            name="Server Memory Usage",
            mode="server",
            iterations=100,
            values=[],
            unit="MB",
            threshold=self.thresholds.memory_usage_mb,
            metadata={"source": "DiagMenu/ScriptConsole"}
        )
        self.collector.add_result(result)

    def benchmark_economy_tick(self):
        """Measure Central Economy tick duration."""
        if not self.client.connected:
            self._add_skipped("Economy Tick", "Not connected to server")
            return

        result = BenchmarkResult(
            name="Economy Tick Duration",
            mode="server",
            iterations=100,
            values=[],
            unit="ms",
            threshold=self.thresholds.economy_tick_duration_ms,
            metadata={"source": "ScriptConsole"}
        )
        self.collector.add_result(result)

    def benchmark_save_duration(self):
        """Measure save duration (hot vs cold)."""
        if not self.client.connected:
            for save_type in ["hot", "cold"]:
                threshold = self.thresholds.save_duration_hot_ms if save_type == "hot" else self.thresholds.save_duration_cold_ms
                self._add_skipped(f"Save Duration ({save_type})", "Not connected to server")
            return

        for save_type in ["hot", "cold"]:
            threshold = self.thresholds.save_duration_hot_ms if save_type == "hot" else self.thresholds.save_duration_cold_ms
            result = BenchmarkResult(
                name=f"Save Duration ({save_type})",
                mode="server",
                iterations=10,
                values=[],
                unit="ms",
                threshold=threshold,
                metadata={"save_type": save_type, "source": "ScriptConsole"}
            )
            self.collector.add_result(result)

    def benchmark_rpc_payload(self):
        """Measure RPC payload sizes."""
        if not self.client.connected:
            for payload_type in ["full", "delta"]:
                threshold = self.thresholds.rpc_payload_full_bytes if payload_type == "full" else self.thresholds.rpc_payload_delta_bytes
                self._add_skipped(f"RPC Payload Size ({payload_type})", "Not connected to server")
            return

        for payload_type in ["full", "delta"]:
            threshold = self.thresholds.rpc_payload_full_bytes if payload_type == "full" else self.thresholds.rpc_payload_delta_bytes
            result = BenchmarkResult(
                name=f"RPC Payload Size ({payload_type})",
                mode="server",
                iterations=100,
                values=[],
                unit="bytes",
                threshold=threshold,
                metadata={"payload_type": payload_type, "source": "ScriptConsole"}
            )
            self.collector.add_result(result)

    def benchmark_round_trip_latency(self):
        """Measure client-server-client round trip."""
        if not self.client.connected:
            self._add_skipped("Round Trip Latency", "Not connected to server")
            return

        result = BenchmarkResult(
            name="Round Trip Latency",
            mode="client",
            iterations=100,
            values=[],
            unit="ms",
            threshold=self.thresholds.round_trip_latency_ms,
            metadata={"source": "Client timestamp delta"}
        )
        self.collector.add_result(result)

    def benchmark_bandwidth(self):
        """Measure bandwidth usage."""
        if not self.client.connected:
            self._add_skipped("Bandwidth Usage", "Not connected to server")
            return

        result = BenchmarkResult(
            name="Bandwidth Usage",
            mode="server",
            iterations=60,
            values=[],
            unit="KB/s",
            threshold=self.thresholds.bandwidth_kbps,
            metadata={"duration_sec": 60, "source": "ScriptConsole"}
        )
        self.collector.add_result(result)

    def benchmark_quote_ttl(self):
        """Measure quote TTL cache effectiveness."""
        if not self.client.connected:
            self._add_skipped("Quote TTL Hit Rate", "Not connected to server")
            return

        result = BenchmarkResult(
            name="Quote TTL Hit Rate",
            mode="server",
            iterations=1000,
            values=[],
            unit="%",
            threshold=self.thresholds.quote_ttl_hit_rate * 100,
            metadata={"source": "ScriptConsole"}
        )
        self.collector.add_result(result)

    def benchmark_search_performance(self):
        """Measure in-game search query performance."""
        if not self.client.connected:
            for size in [1000, 5000, 10000]:
                threshold = {
                    1000: self.thresholds.query_time_1k_ms,
                    5000: self.thresholds.query_time_5k_ms,
                    10000: self.thresholds.query_time_10k_ms
                }[size]
                self._add_skipped(f"In-Game Search Query ({size} items)", "Not connected to server")
            return

        for size in [1000, 5000, 10000]:
            threshold = {
                1000: self.thresholds.query_time_1k_ms,
                5000: self.thresholds.query_time_5k_ms,
                10000: self.thresholds.query_time_10k_ms
            }[size]
            result = BenchmarkResult(
                name=f"In-Game Search Query ({size} items)",
                mode="server",
                iterations=100,
                values=[],
                unit="ms",
                threshold=threshold,
                metadata={"catalog_size": size, "source": "ScriptConsole"}
            )
            self.collector.add_result(result)

    def benchmark_transactions(self):
        """Measure buy/sell transaction latency."""
        if not self.client.connected:
            for tx_type, threshold in [
                ("buy_single", self.thresholds.buy_latency_single_ms),
                ("buy_cart", self.thresholds.buy_latency_cart_ms),
                ("buy_bulk", self.thresholds.buy_latency_bulk_ms),
                ("sell_single", self.thresholds.sell_latency_single_ms),
                ("sell_bulk", self.thresholds.sell_latency_bulk_ms)
            ]:
                self._add_skipped(f"Transaction Latency ({tx_type})", "Not connected to server")
            return

        for tx_type, threshold in [
            ("buy_single", self.thresholds.buy_latency_single_ms),
            ("buy_cart", self.thresholds.buy_latency_cart_ms),
            ("buy_bulk", self.thresholds.buy_latency_bulk_ms),
            ("sell_single", self.thresholds.sell_latency_single_ms),
            ("sell_bulk", self.thresholds.sell_latency_bulk_ms)
        ]:
            result = BenchmarkResult(
                name=f"Transaction Latency ({tx_type})",
                mode="client",
                iterations=50,
                values=[],
                unit="ms",
                threshold=threshold,
                metadata={"tx_type": tx_type, "source": "Client timestamp"}
            )
            self.collector.add_result(result)

    def benchmark_persistence(self):
        """Measure persistence write/recovery times."""
        if not self.client.connected:
            for op, threshold in [
                ("hot_ledger_write", self.thresholds.hot_ledger_write_ms),
                ("cold_ledger_write", self.thresholds.cold_ledger_write_ms),
                ("journal_write", self.thresholds.journal_write_ms),
                ("recovery", self.thresholds.recovery_time_s * 1000)
            ]:
                self._add_skipped(f"Persistence ({op})", "Not connected to server")
            return

        for op, threshold in [
            ("hot_ledger_write", self.thresholds.hot_ledger_write_ms),
            ("cold_ledger_write", self.thresholds.cold_ledger_write_ms),
            ("journal_write", self.thresholds.journal_write_ms),
            ("recovery", self.thresholds.recovery_time_s * 1000)
        ]:
            result = BenchmarkResult(
                name=f"Persistence ({op})",
                mode="server",
                iterations=20,
                values=[],
                unit="ms" if op != "recovery" else "s",
                threshold=threshold,
                metadata={"operation": op, "source": "ScriptConsole"}
            )
            self.collector.add_result(result)

    def benchmark_ui(self):
        """Measure UI performance."""
        if not self.client.connected:
            for metric, threshold in [
                ("update_frame_time", self.thresholds.update_frame_time_ms),
                ("apply_dirty", self.thresholds.apply_dirty_ms),
                ("preview_load_cold", self.thresholds.preview_load_cold_ms),
                ("preview_load_cached", self.thresholds.preview_load_cached_ms),
                ("ui_memory", self.thresholds.ui_memory_mb)
            ]:
                self._add_skipped(f"UI Performance ({metric})", "Not connected to server")
            return

        for metric, threshold in [
            ("update_frame_time", self.thresholds.update_frame_time_ms),
            ("apply_dirty", self.thresholds.apply_dirty_ms),
            ("preview_load_cold", self.thresholds.preview_load_cold_ms),
            ("preview_load_cached", self.thresholds.preview_load_cached_ms),
            ("ui_memory", self.thresholds.ui_memory_mb)
        ]:
            result = BenchmarkResult(
                name=f"UI Performance ({metric})",
                mode="client",
                iterations=100,
                values=[],
                unit="ms" if "memory" not in metric else "MB",
                threshold=threshold,
                metadata={"metric": metric, "source": "Client ScriptConsole"}
            )
            self.collector.add_result(result)

    def _add_skipped(self, name: str, reason: str):
        result = BenchmarkResult(
            name=name,
            mode="server",
            iterations=0,
            values=[],
            unit="N/A",
            metadata={"skipped": True, "reason": reason}
        )
        result.passed = False
        self.collector.add_result(result)

    def run_all(self):
        print("Running in-game benchmarks...")
        self.benchmark_server_tick()
        self.benchmark_memory()
        self.benchmark_economy_tick()
        self.benchmark_save_duration()
        self.benchmark_rpc_payload()
        self.benchmark_round_trip_latency()
        self.benchmark_bandwidth()
        self.benchmark_quote_ttl()
        self.benchmark_search_performance()
        self.benchmark_transactions()
        self.benchmark_persistence()
        self.benchmark_ui()
        print("In-game benchmarks complete.")


def run_offline_benchmarks(thresholds: BenchmarkThresholds, output_json: str, output_md: str):
    """Run all offline benchmarks."""
    collector = MetricsCollector()
    bench = OfflineBenchmarks(collector, thresholds)
    bench.run_all()

    collector.export_json(output_json)
    collector.export_markdown(output_md)

    # Print summary
    passed = sum(1 for r in collector.get_results() if r.passed)
    total = len(collector.get_results())
    print(f"\nOffline Benchmark Summary: {passed}/{total} passed")
    for r in collector.get_results():
        status = "PASS" if r.passed else "FAIL"
        print(f"  [{status}] {r.name}: p99={r.p99:.2f} {r.unit} (threshold: {r.threshold or 'N/A'})")

    return collector.get_results()


def run_ingame_benchmarks(thresholds: BenchmarkThresholds, output_json: str, output_md: str, host: str, port: int):
    """Run all in-game benchmarks."""
    client = InGameBenchmarkClient(host, port)
    client.connect()

    collector = MetricsCollector()
    bench = InGameBenchmarks(collector, thresholds, client)
    bench.run_all()

    collector.export_json(output_json)
    collector.export_markdown(output_md)

    passed = sum(1 for r in collector.get_results() if r.passed)
    total = len(collector.get_results())
    print(f"\nIn-Game Benchmark Summary: {passed}/{total} passed")

    return collector.get_results()


def main():
    parser = argparse.ArgumentParser(description="DDM Market Benchmark Suite")
    parser.add_argument("mode", choices=["offline", "server", "client", "full"],
                        help="Benchmark mode")
    parser.add_argument("--host", default="127.0.0.1", help="Server host for in-game benchmarks")
    parser.add_argument("--port", type=int, default=2302, help="Server port for in-game benchmarks")
    parser.add_argument("--output-json", default="benchmark_results.json", help="JSON output file")
    parser.add_argument("--output-md", default="benchmark_results.md", help="Markdown output file")
    parser.add_argument("--thresholds", help="Custom thresholds JSON file")
    parser.add_argument("--iterations", type=int, default=100, help="Default iteration count")

    args = parser.parse_args()

    # Load custom thresholds if provided
    thresholds = DEFAULT_THRESHOLDS
    if args.thresholds and os.path.exists(args.thresholds):
        with open(args.thresholds) as f:
            data = json.load(f)
            for key, value in data.items():
                if hasattr(thresholds, key):
                    setattr(thresholds, key, value)

    print(f"DDM Market Benchmark Suite - Mode: {args.mode}")
    print(f"Platform: {platform.platform()}")
    print(f"Python: {sys.version}")

    if args.mode == "offline":
        run_offline_benchmarks(thresholds, args.output_json, args.output_md)
    elif args.mode in ("server", "client", "full"):
        run_ingame_benchmarks(thresholds, args.output_json, args.output_md, args.host, args.port)
    else:
        print(f"Unknown mode: {args.mode}")
        sys.exit(1)


if __name__ == "__main__":
    main()