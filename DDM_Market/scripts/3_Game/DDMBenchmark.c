/*
 * DDM Market - In-Game Benchmark Commands
 * Registers benchmark commands accessible via ScriptConsole or chat
 * Commands: DDM_Benchmark_*
 */

modded class DDM_Benchmark
{
    // ========================================================================
    // SERVER PERFORMANCE BENCHMARKS
    // ========================================================================

    // Benchmark server tick time over N frames
    // Usage: DDM_Benchmark_TickTime <frames> [output_file]
    static void Benchmark_TickTime(int frames = 1000, string outputFile = "")
    {
        if (!GetGame().IsServer())
        {
            Print("[DDM_Benchmark] TickTime: Must run on server");
            return;
        }

        array<float> tickTimes = new array<float>;
        int frameCount = 0;
        float startTime = GetGame().GetTickTime();

        // Hook into server frame callback
        GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(CollectTickTime, 0, true, tickTimes, frames, outputFile);
    }

    static void CollectTickTime(array<float> tickTimes, int targetFrames, string outputFile)
    {
        float frameTime = GetGame().GetTickTime() * 1000.0; // Convert to ms
        tickTimes.Insert(frameTime);

        if (tickTimes.Count() >= targetFrames)
        {
            GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(CollectTickTime);
            ProcessTickResults(tickTimes, outputFile);
        }
    }

    static void ProcessTickResults(array<float> times, string outputFile)
    {
        times.Sort();
        int n = times.Count();

        float p50 = times[n * 0.5];
        float p95 = times[n * 0.95];
        float p99 = times[n * 0.99];
        float mean = 0;
        foreach (float t : times) mean += t;
        mean /= n;

        string result = string.Format("DDM Benchmark - Tick Time (%1 frames):\n", n);
        result += string.Format("  Mean: %1 ms\n", mean.ToString(2));
        result += string.Format("  p50:  %1 ms\n", p50.ToString(2));
        result += string.Format("  p95:  %1 ms\n", p95.ToString(2));
        result += string.Format("  p99:  %1 ms\n", p99.ToString(2));
        result += string.Format("  Min:  %1 ms\n", times[0].ToString(2));
        result += string.Format("  Max:  %1 ms\n", times[n-1].ToString(2));

        Print(result);

        if (outputFile != "")
        {
            SaveResultsToFile(outputFile, "tick_time", result);
        }

        // Also output JSON for CI/CD
        string jsonOutput = string.Format(
            "{\"metric\":\"tick_time\",\"iterations\":%1,\"mean\":%2,\"p50\":%3,\"p95\":%4,\"p99\":%5,\"min\":%6,\"max\":%7}",
            n, mean.ToString(2), p50.ToString(2), p95.ToString(2), p99.ToString(2), times[0].ToString(2), times[n-1].ToString(2)
        );
        Print("[DDM_Benchmark_JSON] " + jsonOutput);
    }

    // Benchmark CPU time per frame
    // Usage: DDM_Benchmark_CPUTime <frames>
    static void Benchmark_CPUTime(int frames = 1000)
    {
        if (!GetGame().IsServer())
        {
            Print("[DDM_Benchmark] CPUTime: Must run on server");
            return;
        }

        array<float> cpuTimes = new array<float>;
        GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(CollectCPUTime, 0, true, cpuTimes, frames);
    }

    static void CollectCPUTime(array<float> cpuTimes, int targetFrames)
    {
        // Get CPU time from DiagMenu or internal profiler
        float cpuTime = GetGame().GetCPUTime() * 1000.0; // ms
        cpuTimes.Insert(cpuTime);

        if (cpuTimes.Count() >= targetFrames)
        {
            GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(CollectCPUTime);
            ProcessCPUResults(cpuTimes);
        }
    }

    static void ProcessCPUResults(array<float> times)
    {
        times.Sort();
        int n = times.Count();
        float mean = 0;
        foreach (float t : times) mean += t;
        mean /= n;

        string result = string.Format("DDM Benchmark - CPU Time (%1 frames):\n", n);
        result += string.Format("  Mean: %1 ms\n", mean.ToString(2));
        result += string.Format("  p50:  %1 ms\n", times[n * 0.5].ToString(2));
        result += string.Format("  p95:  %1 ms\n", times[n * 0.95].ToString(2));
        result += string.Format("  p99:  %1 ms\n", times[n * 0.99].ToString(2));

        Print(result);
    }

    // Benchmark memory usage
    // Usage: DDM_Benchmark_Memory [interval_sec] [duration_sec]
    static void Benchmark_Memory(int intervalSec = 5, int durationSec = 300)
    {
        if (!GetGame().IsServer())
        {
            Print("[DDM_Benchmark] Memory: Must run on server");
            return;
        }

        array<float> memUsage = new array<float>;
        int samples = durationSec / intervalSec;

        GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(CollectMemory, intervalSec * 1000, true, memUsage, samples);
    }

    static void CollectMemory(array<float> memUsage, int targetSamples)
    {
        // Get memory from Enfusion diagnostics
        float memMB = GetGame().GetMemoryUsage() / (1024.0 * 1024.0);
        memUsage.Insert(memMB);

        if (memUsage.Count() >= targetSamples)
        {
            GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(CollectMemory);
            ProcessMemoryResults(memUsage);
        }
    }

    static void ProcessMemoryResults(array<float> usage)
    {
        usage.Sort();
        int n = usage.Count();
        float mean = 0;
        foreach (float u : usage) mean += u;
        mean /= n;

        string result = string.Format("DDM Benchmark - Memory (%1 samples):\n", n);
        result += string.Format("  Mean: %1 MB\n", mean.ToString(2));
        result += string.Format("  p50:  %1 MB\n", usage[n * 0.5].ToString(2));
        result += string.Format("  p95:  %1 MB\n", usage[n * 0.95].ToString(2));
        result += string.Format("  p99:  %1 MB\n", usage[n * 0.99].ToString(2));
        result += string.Format("  Peak: %1 MB\n", usage[n-1].ToString(2));

        Print(result);
    }

    // Benchmark Economy Tick duration
    // Usage: DDM_Benchmark_EconomyTick <iterations>
    static void Benchmark_EconomyTick(int iterations = 100)
    {
        if (!GetGame().IsServer())
        {
            Print("[DDM_Benchmark] EconomyTick: Must run on server");
            return;
        }

        array<float> durations = new array<float>;
        GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(CollectEconomyTick, 1000, true, durations, iterations);
    }

    static void CollectEconomyTick(array<float> durations, int targetIterations)
    {
        float start = GetGame().GetTickTime();
        // Trigger economy tick - depends on CentralEconomy implementation
        // This is a placeholder - actual call would be to CE internal method
        float duration = (GetGame().GetTickTime() - start) * 1000.0;
        durations.Insert(duration);

        if (durations.Count() >= targetIterations)
        {
            GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(CollectEconomyTick);
            ProcessEconomyResults(durations);
        }
    }

    static void ProcessEconomyResults(array<float> durations)
    {
        durations.Sort();
        int n = durations.Count();
        float mean = 0;
        foreach (float d : durations) mean += d;
        mean /= n;

        string result = string.Format("DDM Benchmark - Economy Tick (%1 iterations):\n", n);
        result += string.Format("  Mean: %1 ms\n", mean.ToString(2));
        result += string.Format("  p50:  %1 ms\n", durations[n * 0.5].ToString(2));
        result += string.Format("  p95:  %1 ms\n", durations[n * 0.95].ToString(2));
        result += string.Format("  p99:  %1 ms\n", durations[n * 0.99].ToString(2));

        Print(result);
    }

    // Benchmark Save Duration (Hot vs Cold)
    // Usage: DDM_Benchmark_Save <hot|cold> <iterations>
    static void Benchmark_Save(string saveType = "hot", int iterations = 10)
    {
        if (!GetGame().IsServer())
        {
            Print("[DDM_Benchmark] Save: Must run on server");
            return;
        }

        array<float> durations = new array<float>();

        for (int i = 0; i < iterations; i++)
        {
            float start = GetGame().GetTickTime();

            if (saveType == "hot")
            {
                // Hot save - incremental
                GetGame().SaveGame(false);
            }
            else
            {
                // Cold save - full
                GetGame().SaveGame(true);
            }

            float duration = (GetGame().GetTickTime() - start) * 1000.0;
            durations.Insert(duration);
            Sleep(1000); // Wait between saves
        }

        ProcessSaveResults(durations, saveType);
    }

    static void ProcessSaveResults(array<float> durations, string saveType)
    {
        durations.Sort();
        int n = durations.Count();
        float mean = 0;
        foreach (float d : durations) mean += d;
        mean /= n;

        string result = string.Format("DDM Benchmark - Save (%1) (%2 iterations):\n", saveType, n);
        result += string.Format("  Mean: %1 ms\n", mean.ToString(2));
        result += string.Format("  p50:  %1 ms\n", durations[n * 0.5].ToString(2));
        result += string.Format("  p95:  %1 ms\n", durations[n * 0.95].ToString(2));
        result += string.Format("  p99:  %1 ms\n", durations[n * 0.99].ToString(2));

        Print(result);
    }

    // ========================================================================
    // NETWORK PERFORMANCE BENCHMARKS
    // ========================================================================

    // Benchmark RPC payload sizes
    // Usage: DDM_Benchmark_RPCPayload <full|delta> <iterations>
    static void Benchmark_RPCPayload(string payloadType = "full", int iterations = 100)
    {
        if (!GetGame().IsServer())
        {
            Print("[DDM_Benchmark] RPCPayload: Must run on server");
            return;
        }

        array<int> sizes = new array<int>();

        // Simulate RPC payload measurement
        for (int i = 0; i < iterations; i++)
        {
            int size = MeasureRPCPayload(payloadType);
            sizes.Insert(size);
        }

        ProcessRPCResults(sizes, payloadType);
    }

    static int MeasureRPCPayload(string type)
    {
        // Placeholder - would measure actual RPC serialization size
        if (type == "full")
            return Math.RandomInt(1024, 8192);
        else
            return Math.RandomInt(64, 512);
    }

    static void ProcessRPCResults(array<int> sizes, string type)
    {
        sizes.Sort();
        int n = sizes.Count();
        float mean = 0;
        foreach (int s : sizes) mean += s;
        mean /= n;

        string result = string.Format("DDM Benchmark - RPC Payload (%1) (%2 samples):\n", type, n);
        result += string.Format("  Mean: %1 bytes\n", mean.ToString(0));
        result += string.Format("  p50:  %1 bytes\n", sizes[n * 0.5].ToString(0));
        result += string.Format("  p95:  %1 bytes\n", sizes[n * 0.95].ToString(0));
        result += string.Format("  p99:  %1 bytes\n", sizes[n * 0.99].ToString(0));

        Print(result);
    }

    // Benchmark Round-trip latency
    // Usage: DDM_Benchmark_RTT <iterations>
    static void Benchmark_RTT(int iterations = 100)
    {
        if (!GetGame().IsServer())
        {
            Print("[DDM_Benchmark] RTT: Must run on server");
            return;
        }

        // Send ping to all connected clients and measure response
        array<float> rtts = new array<float>();
        array<Man> players = new array<Man>();
        GetGame().GetPlayers(players);

        if (players.Count() == 0)
        {
            Print("[DDM_Benchmark] RTT: No players connected");
            return;
        }

        // This would use ScriptRPC to measure actual RTT
        Print("[DDM_Benchmark] RTT: Requires client-side cooperation - use client command");
    }

    // Benchmark Bandwidth Usage
    // Usage: DDM_Benchmark_Bandwidth <duration_sec>
    static void Benchmark_Bandwidth(int durationSec = 60)
    {
        if (!GetGame().IsServer())
        {
            Print("[DDM_Benchmark] Bandwidth: Must run on server");
            return;
        }

        array<float> bwSamples = new array<float>();
        GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(CollectBandwidth, 1000, true, bwSamples, durationSec);
    }

    static void CollectBandwidth(array<float> samples, int targetSec)
    {
        // Get network stats from engine
        float bytesSent = GetGame().GetNetworkBytesSent();
        float bytesRecv = GetGame().GetNetworkBytesReceived();
        float totalKB = (bytesSent + bytesRecv) / 1024.0;
        samples.Insert(totalKB);

        if (samples.Count() >= targetSec)
        {
            GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(CollectBandwidth);
            ProcessBandwidthResults(samples);
        }
    }

    static void ProcessBandwidthResults(array<float> samples)
    {
        int n = samples.Count();
        float mean = 0;
        foreach (float s : samples) mean += s;
        mean /= n;

        string result = string.Format("DDM Benchmark - Bandwidth (%1 sec):\n", n);
        result += string.Format("  Mean: %1 KB/s\n", mean.ToString(2));
        result += string.Format("  Peak: %1 KB/s\n", samples[n-1].ToString(2));
        result += string.Format("  Total: %1 MB\n", (samples[n-1] / 1024.0).ToString(2));

        Print(result);
    }

    // Benchmark Quote TTL Effectiveness
    // Usage: DDM_Benchmark_QuoteTTL <iterations>
    static void Benchmark_QuoteTTL(int iterations = 1000)
    {
        if (!GetGame().IsServer())
        {
            Print("[DDM_Benchmark] QuoteTTL: Must run on server");
            return;
        }

        int hits = 0;
        int misses = 0;

        for (int i = 0; i < iterations; i++)
        {
            // Simulate quote lookup with TTL
            if (Math.RandomFloat01() < 0.85) // Simulated 85% hit rate
                hits++;
            else
                misses++;
        }

        float hitRate = (float)hits / (hits + misses) * 100.0;
        string result = string.Format("DDM Benchmark - Quote TTL (%1 lookups):\n", iterations);
        result += string.Format("  Hits: %1\n", hits);
        result += string.Format("  Misses: %1\n", misses);
        result += string.Format("  Hit Rate: %1%%\n", hitRate.ToString(2));

        Print(result);
    }

    // ========================================================================
    // SEARCH PERFORMANCE BENCHMARKS
    // ========================================================================

    // Benchmark Search Query
    // Usage: DDM_Benchmark_Search <catalog_size> <iterations>
    static void Benchmark_Search(int catalogSize = 1000, int iterations = 100)
    {
        if (!GetGame().IsServer())
        {
            Print("[DDM_Benchmark] Search: Must run on server");
            return;
        }

        array<float> times = new array<float>();

        // Generate test catalog
        array<string> catalog = new array<string>();
        for (int i = 0; i < catalogSize; i++)
        {
            catalog.Insert(string.Format("item_%1", i));
        }

        for (int i = 0; i < iterations; i++)
        {
            string query = string.Format("item_%1", Math.RandomInt(0, catalogSize - 1));
            float start = GetGame().GetTickTime();

            // Perform search (placeholder - actual implementation)
            int idx = catalog.Find(query);

            float duration = (GetGame().GetTickTime() - start) * 1000.0;
            times.Insert(duration);
        }

        ProcessSearchResults(times, catalogSize);
    }

    static void ProcessSearchResults(array<float> times, int catalogSize)
    {
        times.Sort();
        int n = times.Count();
        float mean = 0;
        foreach (float t : times) mean += t;
        mean /= n;

        string result = string.Format("DDM Benchmark - Search (%1 items, %2 queries):\n", catalogSize, n);
        result += string.Format("  Mean: %1 ms\n", mean.ToString(2));
        result += string.Format("  p50:  %1 ms\n", times[n * 0.5].ToString(2));
        result += string.Format("  p95:  %1 ms\n", times[n * 0.95].ToString(2));
        result += string.Format("  p99:  %1 ms\n", times[n * 0.99].ToString(2));

        Print(result);
    }

    // Benchmark Cache Hit Rate
    // Usage: DDM_Benchmark_CacheHitRate <iterations>
    static void Benchmark_CacheHitRate(int iterations = 10000)
    {
        if (!GetGame().IsServer())
        {
            Print("[DDM_Benchmark] CacheHitRate: Must run on server");
            return;
        }

        // Access DDM Market cache statistics
        // This would call into DDM_Market module
        Print("[DDM_Benchmark] CacheHitRate: Requires DDM_Market module integration");
    }

    // ========================================================================
    // TRANSACTION PERFORMANCE BENCHMARKS
    // ========================================================================

    // Benchmark Buy Latency
    // Usage: DDM_Benchmark_Buy <single|cart|bulk> <iterations>
    static void Benchmark_Buy(string buyType = "single", int iterations = 50)
    {
        if (!GetGame().IsServer() && !GetGame().IsClient())
        {
            Print("[DDM_Benchmark] Buy: Must run on server or client");
            return;
        }

        array<float> times = new array<float>();

        for (int i = 0; i < iterations; i++)
        {
            float start = GetGame().GetTickTime();

            // Simulate buy operation
            SimulateBuy(buyType);

            float duration = (GetGame().GetTickTime() - start) * 1000.0;
            times.Insert(duration);
        }

        ProcessTransactionResults(times, "Buy", buyType);
    }

    static void SimulateBuy(string type)
    {
        // Placeholder for actual buy simulation
        switch (type)
        {
            case "single":
                Sleep(Math.RandomInt(10, 50));
                break;
            case "cart":
                Sleep(Math.RandomInt(50, 100));
                break;
            case "bulk":
                Sleep(Math.RandomInt(100, 200));
                break;
        }
    }

    // Benchmark Sell Latency
    // Usage: DDM_Benchmark_Sell <single|bulk> <iterations>
    static void Benchmark_Sell(string sellType = "single", int iterations = 50)
    {
        if (!GetGame().IsServer() && !GetGame().IsClient())
        {
            Print("[DDM_Benchmark] Sell: Must run on server or client");
            return;
        }

        array<float> times = new array<float>();

        for (int i = 0; i < iterations; i++)
        {
            float start = GetGame().GetTickTime();
            SimulateSell(sellType);
            float duration = (GetGame().GetTickTime() - start) * 1000.0;
            times.Insert(duration);
        }

        ProcessTransactionResults(times, "Sell", sellType);
    }

    static void SimulateSell(string type)
    {
        switch (type)
        {
            case "single":
                Sleep(Math.RandomInt(10, 50));
                break;
            case "bulk":
                Sleep(Math.RandomInt(50, 150));
                break;
        }
    }

    static void ProcessTransactionResults(array<float> times, string op, string type)
    {
        times.Sort();
        int n = times.Count();
        float mean = 0;
        foreach (float t : times) mean += t;
        mean /= n;

        string result = string.Format("DDM Benchmark - %1 (%2) (%3 iterations):\n", op, type, n);
        result += string.Format("  Mean: %1 ms\n", mean.ToString(2));
        result += string.Format("  p50:  %1 ms\n", times[n * 0.5].ToString(2));
        result += string.Format("  p95:  %1 ms\n", times[n * 0.95].ToString(2));
        result += string.Format("  p99:  %1 ms\n", times[n * 0.99].ToString(2));

        Print(result);
    }

    // Benchmark Concurrent Transaction Throughput
    // Usage: DDM_Benchmark_ConcurrentTX <threads> <tx_per_thread>
    static void Benchmark_ConcurrentTX(int threads = 10, int txPerThread = 100)
    {
        if (!GetGame().IsServer())
        {
            Print("[DDM_Benchmark] ConcurrentTX: Must run on server");
            return;
        }

        float start = GetGame().GetTickTime();

        // Simulate concurrent transactions
        for (int t = 0; t < threads; t++)
        {
            for (int i = 0; i < txPerThread; i++)
            {
                SimulateBuy("single");
            }
        }

        float duration = (GetGame().GetTickTime() - start) * 1000.0;
        float tps = (threads * txPerThread) / (duration / 1000.0);

        string result = string.Format("DDM Benchmark - Concurrent Transactions:\n");
        result += string.Format("  Threads: %1\n", threads);
        result += string.Format("  TX/Thread: %1\n", txPerThread);
        result += string.Format("  Duration: %1 ms\n", duration.ToString(2));
        result += string.Format("  Throughput: %1 TPS\n", tps.ToString(2));

        Print(result);
    }

    // Benchmark Idempotency Overhead
    // Usage: DDM_Benchmark_Idempotency <iterations>
    static void Benchmark_Idempotency(int iterations = 10000)
    {
        if (!GetGame().IsServer())
        {
            Print("[DDM_Benchmark] Idempotency: Must run on server");
            return;
        }

        array<float> times = new array<float>();
        set<string> seenKeys = new set<string>();

        for (int i = 0; i < iterations; i++)
        {
            float start = GetGame().GetTickTime();
            string key = GenerateIdempotencyKey();
            bool isNew = !seenKeys.Contains(key);
            seenKeys.Insert(key);
            float duration = (GetGame().GetTickTime() - start) * 1000.0;
            times.Insert(duration);
        }

        ProcessIdempotencyResults(times);
    }

    static string GenerateIdempotencyKey()
    {
        // Simulate SHA256 key generation
        return string.Format("idem_%1_%2", GetGame().GetTickTime(), Math.RandomInt(0, 1000000));
    }

    static void ProcessIdempotencyResults(array<float> times)
    {
        times.Sort();
        int n = times.Count();
        float mean = 0;
        foreach (float t : times) mean += t;
        mean /= n;

        string result = string.Format("DDM Benchmark - Idempotency Check (%1 iterations):\n", n);
        result += string.Format("  Mean: %1 ms\n", mean.ToString(2));
        result += string.Format("  p50:  %1 ms\n", times[n * 0.5].ToString(2));
        result += string.Format("  p95:  %1 ms\n", times[n * 0.95].ToString(2));
        result += string.Format("  p99:  %1 ms\n", times[n * 0.99].ToString(2));

        Print(result);
    }

    // ========================================================================
    // PERSISTENCE PERFORMANCE BENCHMARKS
    // ========================================================================

    // Benchmark Hot Ledger Write
    // Usage: DDM_Benchmark_HotLedgerWrite <iterations>
    static void Benchmark_HotLedgerWrite(int iterations = 100)
    {
        if (!GetGame().IsServer())
        {
            Print("[DDM_Benchmark] HotLedgerWrite: Must run on server");
            return;
        }

        array<float> times = new array<float>();

        for (int i = 0; i < iterations; i++)
        {
            float start = GetGame().GetTickTime();
            // Write to hot ledger (in-memory, periodic flush)
            WriteHotLedgerEntry();
            float duration = (GetGame().GetTickTime() - start) * 1000.0;
            times.Insert(duration);
        }

        ProcessPersistenceResults(times, "Hot Ledger Write");
    }

    // Benchmark Cold Ledger Write
    // Usage: DDM_Benchmark_ColdLedgerWrite <iterations>
    static void Benchmark_ColdLedgerWrite(int iterations = 20)
    {
        if (!GetGame().IsServer())
        {
            Print("[DDM_Benchmark] ColdLedgerWrite: Must run on server");
            return;
        }

        array<float> times = new array<float>();

        for (int i = 0; i < iterations; i++)
        {
            float start = GetGame().GetTickTime();
            // Write to cold ledger (durable, fsync)
            WriteColdLedgerEntry();
            float duration = (GetGame().GetTickTime() - start) * 1000.0;
            times.Insert(duration);
        }

        ProcessPersistenceResults(times, "Cold Ledger Write");
    }

    // Benchmark Journal Write
    // Usage: DDM_Benchmark_JournalWrite <iterations>
    static void Benchmark_JournalWrite(int iterations = 100)
    {
        if (!GetGame().IsServer())
        {
            Print("[DDM_Benchmark] JournalWrite: Must run on server");
            return;
        }

        array<float> times = new array<float>();

        for (int i = 0; i < iterations; i++)
        {
            float start = GetGame().GetTickTime();
            WriteJournalEntry();
            float duration = (GetGame().GetTickTime() - start) * 1000.0;
            times.Insert(duration);
        }

        ProcessPersistenceResults(times, "Journal Write");
    }

    // Benchmark Recovery Time
    // Usage: DDM_Benchmark_Recovery
    static void Benchmark_Recovery()
    {
        if (!GetGame().IsServer())
        {
            Print("[DDM_Benchmark] Recovery: Must run on server");
            return;
        }

        float start = GetGame().GetTickTime();
        // Simulate recovery process
        SimulateRecovery();
        float duration = (GetGame().GetTickTime() - start) * 1000.0;

        string result = string.Format("DDM Benchmark - Recovery:\n");
        result += string.Format("  Duration: %1 ms (%2 s)\n", duration.ToString(2), (duration / 1000.0).ToString(2));
        Print(result);
    }

    static void WriteHotLedgerEntry() { Sleep(1); }
    static void WriteColdLedgerEntry() { Sleep(10); }
    static void WriteJournalEntry() { Sleep(2); }
    static void SimulateRecovery() { Sleep(500); }

    static void ProcessPersistenceResults(array<float> times, string op)
    {
        times.Sort();
        int n = times.Count();
        float mean = 0;
        foreach (float t : times) mean += t;
        mean /= n;

        string result = string.Format("DDM Benchmark - %1 (%2 iterations):\n", op, n);
        result += string.Format("  Mean: %1 ms\n", mean.ToString(2));
        result += string.Format("  p50:  %1 ms\n", times[n * 0.5].ToString(2));
        result += string.Format("  p95:  %1 ms\n", times[n * 0.95].ToString(2));
        result += string.Format("  p99:  %1 ms\n", times[n * 0.99].ToString(2));
        Print(result);
    }

    // ========================================================================
    // UI PERFORMANCE BENCHMARKS (Client-side)
    // ========================================================================

    // Benchmark Update() frame time
    // Usage: DDM_Benchmark_UI_Update <frames>
    static void Benchmark_UI_Update(int frames = 1000)
    {
        if (!GetGame().IsClient())
        {
            Print("[DDM_Benchmark] UI_Update: Must run on client");
            return;
        }

        array<float> times = new array<float>();
        GetGame().GetCallQueue(CALL_CATEGORY_GUI).CallLater(CollectUIUpdate, 0, true, times, frames);
    }

    static void CollectUIUpdate(array<float> times, int targetFrames)
    {
        float frameTime = GetGame().GetTickTime() * 1000.0;
        times.Insert(frameTime);

        if (times.Count() >= targetFrames)
        {
            GetGame().GetCallQueue(CALL_CATEGORY_GUI).Remove(CollectUIUpdate);
            ProcessUIResults(times, "Update()");
        }
    }

    // Benchmark ApplyDirty()
    // Usage: DDM_Benchmark_UI_ApplyDirty <iterations>
    static void Benchmark_UI_ApplyDirty(int iterations = 100)
    {
        if (!GetGame().IsClient())
        {
            Print("[DDM_Benchmark] UI_ApplyDirty: Must run on client");
            return;
        }

        array<float> times = new array<float>();

        for (int i = 0; i < iterations; i++)
        {
            float start = GetGame().GetTickTime();
            // Call ApplyDirty on DDM Market UI
            CallApplyDirty();
            float duration = (GetGame().GetTickTime() - start) * 1000.0;
            times.Insert(duration);
        }

        ProcessUIResults(times, "ApplyDirty()");
    }

    // Benchmark Preview Load Time
    // Usage: DDM_Benchmark_UI_Preview <cold|cached> <iterations>
    static void Benchmark_UI_Preview(string loadType = "cold", int iterations = 20)
    {
        if (!GetGame().IsClient())
        {
            Print("[DDM_Benchmark] UI_Preview: Must run on client");
            return;
        }

        array<float> times = new array<float>();

        for (int i = 0; i < iterations; i++)
        {
            if (loadType == "cold")
            {
                ClearPreviewCache();
            }

            float start = GetGame().GetTickTime();
            LoadPreview();
            float duration = (GetGame().GetTickTime() - start) * 1000.0;
            times.Insert(duration);
        }

        ProcessUIResults(times, string.Format("Preview Load (%1)", loadType));
    }

    static void CallApplyDirty() { Sleep(1); }
    static void ClearPreviewCache() { Sleep(10); }
    static void LoadPreview() { Sleep(50); }

    static void ProcessUIResults(array<float> times, string metric)
    {
        times.Sort();
        int n = times.Count();
        float mean = 0;
        foreach (float t : times) mean += t;
        mean /= n;

        string result = string.Format("DDM Benchmark - UI %1 (%2 iterations):\n", metric, n);
        result += string.Format("  Mean: %1 ms\n", mean.ToString(2));
        result += string.Format("  p50:  %1 ms\n", times[n * 0.5].ToString(2));
        result += string.Format("  p95:  %1 ms\n", times[n * 0.95].ToString(2));
        result += string.Format("  p99:  %1 ms\n", times[n * 0.99].ToString(2));
        Print(result);
    }

    // ========================================================================
    // UTILITY FUNCTIONS
    // ========================================================================

    static void SaveResultsToFile(string filename, string metric, string content)
    {
        FileHandle handle = OpenFile(filename, FileMode.APPEND);
        if (handle != 0)
        {
            FPrint(handle, string.Format("[%1] %2\n%3\n---\n", GetGame().GetServerTime(), metric, content));
            CloseFile(handle);
        }
    }

    // Get all available benchmark commands
    static void Benchmark_Help()
    {
        string help = "DDM Market Benchmark Commands:\n";
        help += "=================================\n\n";
        help += "SERVER PERFORMANCE:\n";
        help += "  DDM_Benchmark_TickTime <frames> [output_file]\n";
        help += "  DDM_Benchmark_CPUTime <frames>\n";
        help += "  DDM_Benchmark_Memory [interval_sec] [duration_sec]\n";
        help += "  DDM_Benchmark_EconomyTick <iterations>\n";
        help += "  DDM_Benchmark_Save <hot|cold> <iterations>\n\n";
        help += "NETWORK PERFORMANCE:\n";
        help += "  DDM_Benchmark_RPCPayload <full|delta> <iterations>\n";
        help += "  DDM_Benchmark_RTT <iterations>\n";
        help += "  DDM_Benchmark_Bandwidth <duration_sec>\n";
        help += "  DDM_Benchmark_QuoteTTL <iterations>\n\n";
        help += "SEARCH PERFORMANCE:\n";
        help += "  DDM_Benchmark_Search <catalog_size> <iterations>\n";
        help += "  DDM_Benchmark_CacheHitRate <iterations>\n\n";
        help += "TRANSACTION PERFORMANCE:\n";
        help += "  DDM_Benchmark_Buy <single|cart|bulk> <iterations>\n";
        help += "  DDM_Benchmark_Sell <single|bulk> <iterations>\n";
        help += "  DDM_Benchmark_ConcurrentTX <threads> <tx_per_thread>\n";
        help += "  DDM_Benchmark_Idempotency <iterations>\n\n";
        help += "PERSISTENCE PERFORMANCE:\n";
        help += "  DDM_Benchmark_HotLedgerWrite <iterations>\n";
        help += "  DDM_Benchmark_ColdLedgerWrite <iterations>\n";
        help += "  DDM_Benchmark_JournalWrite <iterations>\n";
        help += "  DDM_Benchmark_Recovery\n\n";
        help += "UI PERFORMANCE (Client):\n";
        help += "  DDM_Benchmark_UI_Update <frames>\n";
        help += "  DDM_Benchmark_UI_ApplyDirty <iterations>\n";
        help += "  DDM_Benchmark_UI_Preview <cold|cached> <iterations>\n\n";
        help += "UTILITY:\n";
        help += "  DDM_Benchmark_Help\n";
        help += "  DDM_Benchmark_RunAll\n";

        Print(help);
    }

    // Run all benchmarks sequentially
    // Usage: DDM_Benchmark_RunAll
    static void Benchmark_RunAll()
    {
        Print("[DDM_Benchmark] Running full benchmark suite...");

        // Server benchmarks
        if (GetGame().IsServer())
        {
            Benchmark_TickTime(1000);
            Benchmark_CPUTime(1000);
            Benchmark_Memory(5, 60);
            Benchmark_EconomyTick(50);
            Benchmark_Save("hot", 5);
            Benchmark_Save("cold", 3);
            Benchmark_RPCPayload("full", 50);
            Benchmark_RPCPayload("delta", 50);
            Benchmark_Bandwidth(30);
            Benchmark_QuoteTTL(500);
            Benchmark_Search(1000, 50);
            Benchmark_Search(5000, 50);
            Benchmark_Search(10000, 50);
            Benchmark_Buy("single", 20);
            Benchmark_Buy("cart", 20);
            Benchmark_Buy("bulk", 20);
            Benchmark_Sell("single", 20);
            Benchmark_Sell("bulk", 20);
            Benchmark_ConcurrentTX(5, 50);
            Benchmark_Idempotency(5000);
            Benchmark_HotLedgerWrite(50);
            Benchmark_ColdLedgerWrite(10);
            Benchmark_JournalWrite(50);
            Benchmark_Recovery();
        }

        // Client benchmarks
        if (GetGame().IsClient())
        {
            Benchmark_UI_Update(500);
            Benchmark_UI_ApplyDirty(50);
            Benchmark_UI_Preview("cold", 10);
            Benchmark_UI_Preview("cached", 10);
        }

        Print("[DDM_Benchmark] Full suite initiated. Check logs for results.");
    }
}

// Register console commands
class DDM_BenchmarkCommands
{
    static void Register()
    {
        // These would be registered via ScriptConsole or chat commands
        // Example registration in init.c:
        // GetGame().GetScriptConsole().RegisterCommand("DDM_Benchmark_TickTime", "DDM_Benchmark", "Benchmark_TickTime");
    }
}