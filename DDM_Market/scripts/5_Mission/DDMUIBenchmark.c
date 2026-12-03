class DDMUIBenchmark {
	protected static const int ITERATIONS = 100;
	protected static const int WARMUP = 10;
	protected float m_UpdateTotal;
	protected float m_RebuildTotal;
	protected float m_PreviewLoadTotal;
	protected int m_UpdateCount;
	protected int m_RebuildCount;
	protected int m_PreviewLoadCount;
	protected int m_MaxUpdateMs;
	protected int m_MaxRebuildMs;
	protected int m_MaxPreviewLoadMs;

	static void Run() {
		DDMUIBenchmark bench = new DDMUIBenchmark();
		bench.Execute();
	}

	void Execute() {
		Print("[DDM Benchmark] Starting UI performance benchmark...");
		
		DDMMenu menu = new DDMMenu();
		Widget root = menu.Init();
		if (!root) { Print("[DDM Benchmark] Failed to init menu"); return; }

		PlayerBase player = PlayerBase.Cast(GetGame().GetPlayer());
		if (!player) { Print("[DDM Benchmark] No player for benchmark"); return; }

		Print("[DDM Benchmark] Warming up...");
		for (int i = 0; i < WARMUP; i++) {
			menu.Update(0.016);
		}

		Print("[DDM Benchmark] Running Update() benchmark...");
		for (int i = 0; i < ITERATIONS; i++) {
			int start = GetGame().GetTime();
			menu.Update(0.016);
			int elapsed = GetGame().GetTime() - start;
			m_UpdateTotal += elapsed;
			m_UpdateCount++;
			if (elapsed > m_MaxUpdateMs) m_MaxUpdateMs = elapsed;
		}

		Print("[DDM Benchmark] Running Rebuild() benchmark...");
		for (int i = 0; i < ITERATIONS; i++) {
			int start = GetGame().GetTime();
			menu.MarkAllDirty();
			menu.ApplyDirty();
			int elapsed = GetGame().GetTime() - start;
			m_RebuildTotal += elapsed;
			m_RebuildCount++;
			if (elapsed > m_MaxRebuildMs) m_MaxRebuildMs = elapsed;
		}

		Print("[DDM Benchmark] Running Preview Load benchmark...");
		for (int i = 0; i < ITERATIONS; i++) {
			int start = GetGame().GetTime();
			menu.ShowPreview("Apple");
			int elapsed = GetGame().GetTime() - start;
			m_PreviewLoadTotal += elapsed;
			m_PreviewLoadCount++;
			if (elapsed > m_MaxPreviewLoadMs) m_MaxPreviewLoadMs = elapsed;
		}

		Print("[DDM Benchmark] Running Cached Preview Load benchmark...");
		float cachedTotal = 0;
		int cachedMax = 0;
		for (int i = 0; i < ITERATIONS; i++) {
			int start = GetGame().GetTime();
			menu.ShowPreview("Apple");
			int elapsed = GetGame().GetTime() - start;
			cachedTotal += elapsed;
			if (elapsed > cachedMax) cachedMax = elapsed;
		}

		Print("[DDM Benchmark] ==================== RESULTS ====================");
		Print(string.Format("[DDM Benchmark] Update() - Avg: %.2fms  Max: %1ms  Target: <1ms", m_UpdateTotal / m_UpdateCount, m_MaxUpdateMs));
		Print(string.Format("[DDM Benchmark] ApplyDirty() - Avg: %.2fms  Max: %1ms  Target: <5ms", m_RebuildTotal / m_RebuildCount, m_MaxRebuildMs));
		Print(string.Format("[DDM Benchmark] Preview Load (cold) - Avg: %.2fms  Max: %1ms", m_PreviewLoadTotal / m_PreviewLoadCount, m_MaxPreviewLoadMs));
		Print(string.Format("[DDM Benchmark] Preview Load (cached) - Avg: %.2fms  Max: %1ms  Target: <50ms", cachedTotal / ITERATIONS, cachedMax));

		float avgUpdate = m_UpdateTotal / m_UpdateCount;
		float avgRebuild = m_RebuildTotal / m_RebuildCount;
		float avgCachedPreview = cachedTotal / ITERATIONS;

		bool passed = true;
		if (avgUpdate >= 1.0) { Print("[DDM Benchmark] FAIL: Update() exceeds 1ms target"); passed = false; }
		if (avgRebuild >= 5.0) { Print("[DDM Benchmark] FAIL: ApplyDirty() exceeds 5ms target"); passed = false; }
		if (avgCachedPreview >= 50.0) { Print("[DDM Benchmark] FAIL: Cached preview exceeds 50ms target"); passed = false; }

		if (passed) Print("[DDM Benchmark] PASS: All performance targets met!");
		else Print("[DDM Benchmark] FAIL: Some targets not met");

		Print("[DDM Benchmark] Memory check: Preview cache size = " + menu.m_PreviewCacheOrder.Count() + " / " + DDMMenu.MAX_PREVIEW_CACHE);
		Print("[DDM Benchmark] ==================================================");
	}
};