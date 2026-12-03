#!/usr/bin/env python3
"""
Unit tests for DDM Market Benchmark Suite
"""

import unittest
import json
import tempfile
import os
import sys
import statistics
from unittest.mock import Mock, patch, MagicMock

# Add tools to path
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'tools'))

from benchmark_suite import (
    BenchmarkResult,
    BenchmarkThresholds,
    MetricsCollector,
    DEFAULT_THRESHOLDS,
    measure_time,
    run_iterations,
    OfflineBenchmarks,
    InGameBenchmarkClient,
    InGameBenchmarks
)


class TestBenchmarkResult(unittest.TestCase):
    """Test BenchmarkResult dataclass and percentile calculations."""

    def test_percentile_calculation(self):
        """Test p50, p95, p99 calculations."""
        values = list(range(1, 101))  # 1-100
        result = BenchmarkResult(
            name="Test",
            mode="offline",
            iterations=100,
            values=values,
            unit="ms"
        )

        self.assertEqual(result.min_val, 1.0)
        self.assertEqual(result.max_val, 100.0)
        self.assertEqual(result.mean, 50.5)
        # With interpolation: p50 = 50.5, p95 = 95.05, p99 = 99.01
        self.assertAlmostEqual(result.p50, 50.5, places=1)
        self.assertAlmostEqual(result.p95, 95.05, places=1)
        self.assertAlmostEqual(result.p99, 99.01, places=1)

    def test_percentile_with_even_count(self):
        """Test percentiles with even number of values."""
        values = [10, 20, 30, 40]  # 4 values
        result = BenchmarkResult(
            name="Test",
            mode="offline",
            iterations=4,
            values=values,
            unit="ms"
        )

        self.assertEqual(result.min_val, 10.0)
        self.assertEqual(result.max_val, 40.0)
        self.assertEqual(result.mean, 25.0)
        # With interpolation: p50 = 25.0, p95 = 38.5, p99 = 39.7
        self.assertAlmostEqual(result.p50, 25.0, places=1)
        self.assertAlmostEqual(result.p95, 38.5, places=1)
        self.assertAlmostEqual(result.p99, 39.7, places=1)

    def test_pass_fail_threshold(self):
        """Test PASS/FAIL determination based on threshold."""
        # Should pass - p99 below threshold
        result = BenchmarkResult(
            name="Test",
            mode="offline",
            iterations=100,
            values=[10.0] * 100,
            unit="ms",
            threshold=50.0
        )
        result.passed = result.p99 <= result.threshold
        self.assertTrue(result.passed)

        # Should fail - p99 above threshold
        result = BenchmarkResult(
            name="Test",
            mode="offline",
            iterations=100,
            values=[100.0] * 100,
            unit="ms",
            threshold=50.0
        )
        result.passed = result.p99 <= result.threshold
        self.assertFalse(result.passed)

    def test_empty_values(self):
        """Test handling of empty values list."""
        result = BenchmarkResult(
            name="Test",
            mode="offline",
            iterations=0,
            values=[],
            unit="ms"
        )
        self.assertEqual(result.mean, 0.0)
        self.assertEqual(result.p50, 0.0)


class TestMetricsCollector(unittest.TestCase):
    """Test MetricsCollector aggregation and export."""

    def setUp(self):
        self.collector = MetricsCollector()

    def test_add_and_get_results(self):
        """Test adding and retrieving results."""
        result = BenchmarkResult(
            name="Test",
            mode="offline",
            iterations=10,
            values=[1.0, 2.0, 3.0],
            unit="ms"
        )
        self.collector.add_result(result)
        results = self.collector.get_results()
        self.assertEqual(len(results), 1)
        self.assertEqual(results[0].name, "Test")

    def test_thread_safety(self):
        """Test thread-safe operations."""
        import threading

        def add_results():
            for i in range(100):
                result = BenchmarkResult(
                    name=f"Test{i}",
                    mode="offline",
                    iterations=1,
                    values=[float(i)],
                    unit="ms"
                )
                self.collector.add_result(result)

        threads = [threading.Thread(target=add_results) for _ in range(10)]
        for t in threads:
            t.start()
        for t in threads:
            t.join()

        self.assertEqual(len(self.collector.get_results()), 1000)

    def test_export_json(self):
        """Test JSON export."""
        result = BenchmarkResult(
            name="Test",
            mode="offline",
            iterations=10,
            values=[1.0, 2.0, 3.0],
            unit="ms",
            threshold=5.0,
            metadata={"key": "value"}
        )
        self.collector.add_result(result)

        with tempfile.NamedTemporaryFile(mode='w', suffix='.json', delete=False) as f:
            temp_path = f.name

        try:
            self.collector.export_json(temp_path)
            with open(temp_path) as f:
                data = json.load(f)

            self.assertIn("timestamp", data)
            self.assertIn("platform", data)
            self.assertIn("results", data)
            self.assertEqual(len(data["results"]), 1)
            self.assertEqual(data["results"][0]["name"], "Test")
            self.assertEqual(data["results"][0]["metadata"]["key"], "value")
        finally:
            os.unlink(temp_path)

    def test_export_markdown(self):
        """Test Markdown export."""
        result = BenchmarkResult(
            name="Test Benchmark",
            mode="offline",
            iterations=10,
            values=[1.0, 2.0, 3.0],
            unit="ms",
            threshold=5.0
        )
        result.passed = True
        self.collector.add_result(result)

        with tempfile.NamedTemporaryFile(mode='w', suffix='.md', delete=False) as f:
            temp_path = f.name

        try:
            self.collector.export_markdown(temp_path)
            with open(temp_path) as f:
                content = f.read()

            self.assertIn("# DDM Market Benchmark Report", content)
            self.assertIn("Test Benchmark", content)
            self.assertIn("[PASS]", content)
            self.assertIn("p50", content)
            self.assertIn("p95", content)
            self.assertIn("p99", content)
        finally:
            os.unlink(temp_path)


class TestMeasureTime(unittest.TestCase):
    """Test timing utilities."""

    def test_measure_time(self):
        """Test measure_time function."""
        def dummy_func():
            sum(range(1000))

        elapsed = measure_time(dummy_func)
        self.assertGreater(elapsed, 0)
        self.assertLess(elapsed, 1000)  # Should be well under 1 second

    def test_run_iterations(self):
        """Test run_iterations with warmup."""
        call_count = 0

        def counting_func():
            nonlocal call_count
            call_count += 1

        results = run_iterations(counting_func, 10, warmup=3)
        self.assertEqual(len(results), 10)
        self.assertEqual(call_count, 13)  # 3 warmup + 10 measured


class TestOfflineBenchmarks(unittest.TestCase):
    """Test offline benchmark implementations."""

    def setUp(self):
        self.collector = MetricsCollector()
        self.bench = OfflineBenchmarks(self.collector, DEFAULT_THRESHOLDS)

    def test_search_index_benchmark(self):
        """Test search index benchmark runs without error."""
        self.bench.benchmark_search_index()
        results = self.collector.get_results()

        # Should have results for 1K, 5K, 10K for both build and query
        self.assertEqual(len(results), 6)

        # Check all have valid percentiles
        for r in results:
            self.assertGreater(r.p50, 0)
            self.assertGreater(r.p95, 0)
            self.assertGreater(r.p99, 0)

    def test_cache_hit_rate_benchmark(self):
        """Test cache hit rate benchmark."""
        self.bench.benchmark_cache_hit_rate()
        results = self.collector.get_results()

        self.assertEqual(len(results), 1)
        self.assertEqual(results[0].name, "Cache Hit Rate")
        self.assertEqual(results[0].unit, "%")
        self.assertGreater(results[0].values[0], 0)

    def test_serialization_benchmark(self):
        """Test JSON serialization benchmark."""
        self.bench.benchmark_serialization()
        results = self.collector.get_results()

        # Small, Medium, Large x Serialize/Deserialize = 6 results
        self.assertEqual(len(results), 6)

        for r in results:
            self.assertIn("JSON", r.name)
            self.assertTrue("Serialize" in r.name or "Deserialize" in r.name)

    def test_memory_benchmark(self):
        """Test memory allocation benchmark."""
        self.bench.benchmark_memory_usage()
        results = self.collector.get_results()

        self.assertEqual(len(results), 1)
        self.assertEqual(results[0].name, "Memory Allocation (10k objects)")

    def test_concurrent_transactions_benchmark(self):
        """Test concurrent transaction benchmark."""
        self.bench.benchmark_concurrent_transactions()
        results = self.collector.get_results()

        self.assertEqual(len(results), 1)
        self.assertEqual(results[0].name, "Concurrent Transaction Throughput")
        self.assertEqual(results[0].unit, "TPS")
        self.assertGreater(results[0].values[0], 0)

    def test_idempotency_benchmark(self):
        """Test idempotency key check benchmark."""
        self.bench.benchmark_idempotency()
        results = self.collector.get_results()

        self.assertEqual(len(results), 1)
        self.assertEqual(results[0].name, "Idempotency Key Check")
        self.assertEqual(results[0].unit, "ms")


class TestInGameBenchmarkClient(unittest.TestCase):
    """Test in-game benchmark client."""

    def test_client_creation(self):
        """Test client instantiation."""
        client = InGameBenchmarkClient("127.0.0.1", 2302)
        self.assertEqual(client.host, "127.0.0.1")
        self.assertEqual(client.port, 2302)
        self.assertFalse(client.connected)

    def test_connect_returns_false(self):
        """Test connect returns False (placeholder)."""
        client = InGameBenchmarkClient()
        self.assertFalse(client.connect())

    def test_run_command_returns_error(self):
        """Test run_command returns error when not connected."""
        client = InGameBenchmarkClient()
        result = client.run_command("test")
        self.assertFalse(result["success"])
        self.assertIn("Not connected", result["error"])


class TestInGameBenchmarks(unittest.TestCase):
    """Test in-game benchmark implementations."""

    def setUp(self):
        self.collector = MetricsCollector()
        self.client = InGameBenchmarkClient()
        self.bench = InGameBenchmarks(self.collector, DEFAULT_THRESHOLDS, self.client)

    def test_skipped_when_not_connected(self):
        """Test benchmarks are skipped when not connected."""
        self.bench.benchmark_server_tick()
        results = self.collector.get_results()

        self.assertEqual(len(results), 1)
        self.assertTrue(results[0].metadata.get("skipped", False))
        self.assertIn("Not connected", results[0].metadata.get("reason", ""))

    def test_all_server_benchmarks_skipped(self):
        """Test all server benchmarks skipped without connection."""
        self.bench.benchmark_server_tick()
        self.bench.benchmark_memory()
        self.bench.benchmark_economy_tick()
        self.bench.benchmark_save_duration()
        self.bench.benchmark_rpc_payload()
        self.bench.benchmark_bandwidth()
        self.bench.benchmark_quote_ttl()
        self.bench.benchmark_search_performance()
        self.bench.benchmark_persistence()
        results = self.collector.get_results()

        # benchmark_save_duration creates 2 (hot/cold)
        # benchmark_rpc_payload creates 2 (full/delta)
        # benchmark_search_performance creates 3 (1k/5k/10k)
        # benchmark_persistence creates 4 (hot/cold/journal/recovery)
        # Total: 1+1+1+2+2+1+1+3+4 = 16
        self.assertEqual(len(results), 16)
        for r in results:
            self.assertTrue(r.metadata.get("skipped", False))

    def test_all_client_benchmarks_skipped(self):
        """Test all client benchmarks skipped without connection."""
        self.bench.benchmark_round_trip_latency()
        self.bench.benchmark_transactions()
        self.bench.benchmark_ui()
        results = self.collector.get_results()

        # benchmark_transactions creates 5 (buy_single, buy_cart, buy_bulk, sell_single, sell_bulk)
        # benchmark_ui creates 5 (update_frame_time, apply_dirty, preview_load_cold, preview_load_cached, ui_memory)
        # Total: 1+5+5 = 11
        self.assertEqual(len(results), 11)
        for r in results:
            self.assertTrue(r.metadata.get("skipped", False))


class TestBenchmarkThresholds(unittest.TestCase):
    """Test threshold configuration."""

    def test_default_thresholds(self):
        """Test default threshold values."""
        t = BenchmarkThresholds()

        # Server
        self.assertEqual(t.tick_time_p50_ms, 16.67)
        self.assertEqual(t.tick_time_p99_ms, 33.33)
        self.assertEqual(t.memory_usage_mb, 500.0)

        # Network
        self.assertEqual(t.rpc_payload_full_bytes, 8192.0)
        self.assertEqual(t.round_trip_latency_ms, 100.0)

        # Search
        self.assertEqual(t.query_time_1k_ms, 10.0)
        self.assertEqual(t.cache_hit_rate, 0.85)

        # Transaction
        self.assertEqual(t.buy_latency_single_ms, 50.0)
        self.assertEqual(t.concurrent_throughput_tps, 20.0)

        # Persistence
        self.assertEqual(t.hot_ledger_write_ms, 5.0)
        self.assertEqual(t.recovery_time_s, 30.0)

        # UI
        self.assertEqual(t.update_frame_time_ms, 2.0)
        self.assertEqual(t.ui_memory_mb, 50.0)

    def test_custom_thresholds(self):
        """Test custom threshold override."""
        t = BenchmarkThresholds(
            tick_time_p99_ms=50.0,
            memory_usage_mb=1000.0
        )
        self.assertEqual(t.tick_time_p99_ms, 50.0)
        self.assertEqual(t.memory_usage_mb, 1000.0)


class TestIntegration(unittest.TestCase):
    """Integration tests for full benchmark runs."""

    def test_offline_benchmarks_complete(self):
        """Test all offline benchmarks run and produce results."""
        collector = MetricsCollector()
        bench = OfflineBenchmarks(collector, DEFAULT_THRESHOLDS)
        bench.run_all()

        results = collector.get_results()

        # Expected benchmarks:
        # - Search Index Build (3) + Search Query (3) = 6
        # - Cache Hit Rate = 1
        # - Serialization (3 sizes x 2 ops) = 6
        # - Memory = 1
        # - Concurrent Transactions = 1
        # - Idempotency = 1
        # Total = 16
        self.assertEqual(len(results), 16)

        # All should have valid data
        for r in results:
            self.assertGreater(r.iterations, 0)
            self.assertGreater(len(r.values), 0)
            self.assertIsNotNone(r.unit)

    def test_export_formats(self):
        """Test both JSON and Markdown export work."""
        collector = MetricsCollector()
        bench = OfflineBenchmarks(collector, DEFAULT_THRESHOLDS)
        bench.benchmark_search_index()

        with tempfile.TemporaryDirectory() as tmpdir:
            json_path = os.path.join(tmpdir, "results.json")
            md_path = os.path.join(tmpdir, "results.md")

            collector.export_json(json_path)
            collector.export_markdown(md_path)

            self.assertTrue(os.path.exists(json_path))
            self.assertTrue(os.path.exists(md_path))

            # Validate JSON structure
            with open(json_path) as f:
                data = json.load(f)
            self.assertIn("results", data)
            self.assertEqual(len(data["results"]), 6)

            # Validate Markdown content
            with open(md_path) as f:
                content = f.read()
            self.assertIn("DDM Market Benchmark Report", content)


def run_tests():
    """Run all tests and return result."""
    loader = unittest.TestLoader()
    suite = unittest.TestSuite()

    # Add all test classes
    suite.addTests(loader.loadTestsFromTestCase(TestBenchmarkResult))
    suite.addTests(loader.loadTestsFromTestCase(TestMetricsCollector))
    suite.addTests(loader.loadTestsFromTestCase(TestMeasureTime))
    suite.addTests(loader.loadTestsFromTestCase(TestOfflineBenchmarks))
    suite.addTests(loader.loadTestsFromTestCase(TestInGameBenchmarkClient))
    suite.addTests(loader.loadTestsFromTestCase(TestInGameBenchmarks))
    suite.addTests(loader.loadTestsFromTestCase(TestBenchmarkThresholds))
    suite.addTests(loader.loadTestsFromTestCase(TestIntegration))

    runner = unittest.TextTestRunner(verbosity=2)
    result = runner.run(suite)
    return result


if __name__ == "__main__":
    result = run_tests()
    sys.exit(0 if result.wasSuccessful() else 1)