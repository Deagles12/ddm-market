class DDMNetworkBenchmark {
  static const int TEST_ITERATIONS = 100;
  static ref array<int> s_FullSnapshotSizes = new array<int>();
  static ref array<int> s_DeltaSnapshotSizes = new array<int>();
  static int s_LastRpcSize = 0;
  static string s_LastRpcType = "";
  
  static void OnRPCSent(int rpcType, int size) {
    s_LastRpcSize = size;
    s_LastRpcType = (rpcType == DDMProtocol.SNAPSHOT) ? "FULL" : (rpcType == DDMProtocol.SNAPSHOT_DELTA) ? "DELTA" : "OTHER";
    
    if (rpcType == DDMProtocol.SNAPSHOT) {
      s_FullSnapshotSizes.Insert(size);
    } else if (rpcType == DDMProtocol.SNAPSHOT_DELTA) {
      s_DeltaSnapshotSizes.Insert(size);
    }
  }
  
  static void LogResults() {
    Print("[DDM BENCHMARK] === Network Benchmark Results ===");
    Print("[DDM BENCHMARK] Full Snapshots: " + s_FullSnapshotSizes.Count());
    Print("[DDM BENCHMARK] Delta Snapshots: " + s_DeltaSnapshotSizes.Count());
    
    if (s_FullSnapshotSizes.Count() > 0) {
      int fullSum = 0;
      int fullMin = int.MAX;
      int fullMax = 0;
      foreach (int sz: s_FullSnapshotSizes) {
        fullSum += sz;
        if (sz < fullMin) fullMin = sz;
        if (sz > fullMax) fullMax = sz;
      }
      Print("[DDM BENCHMARK] Full - Avg: " + (fullSum / s_FullSnapshotSizes.Count()) + " bytes, Min: " + fullMin + ", Max: " + fullMax);
    }
    
    if (s_DeltaSnapshotSizes.Count() > 0) {
      int deltaSum = 0;
      int deltaMin = int.MAX;
      int deltaMax = 0;
      foreach (int sz: s_DeltaSnapshotSizes) {
        deltaSum += sz;
        if (sz < deltaMin) deltaMin = sz;
        if (sz > deltaMax) deltaMax = sz;
      }
      Print("[DDM BENCHMARK] Delta - Avg: " + (deltaSum / s_DeltaSnapshotSizes.Count()) + " bytes, Min: " + deltaMin + ", Max: " + deltaMax);
      
      if (s_FullSnapshotSizes.Count() > 0) {
        int fullAvg = 0;
        foreach (int sz: s_FullSnapshotSizes) fullAvg += sz;
        fullAvg = fullAvg / s_FullSnapshotSizes.Count();
        int deltaAvg = deltaSum / s_DeltaSnapshotSizes.Count();
        float reduction = 100.0 * (fullAvg - deltaAvg) / fullAvg;
        Print("[DDM BENCHMARK] Payload reduction: " + reduction.ToString() + "%");
      }
    }
    
    Print("[DDM BENCHMARK] Target: Delta < 500 bytes, Full < 5KB");
    if (s_DeltaSnapshotSizes.Count() > 0) {
      int deltaAvg = 0;
      foreach (int sz: s_DeltaSnapshotSizes) deltaAvg += sz;
      deltaAvg = deltaAvg / s_DeltaSnapshotSizes.Count();
      if (deltaAvg < 500) Print("[DDM BENCHMARK] PASS: Delta target met");
      else Print("[DDM BENCHMARK] FAIL: Delta target missed (" + deltaAvg + " bytes)");
    }
    if (s_FullSnapshotSizes.Count() > 0) {
      int fullAvg = 0;
      foreach (int sz: s_FullSnapshotSizes) fullAvg += sz;
      fullAvg = fullAvg / s_FullSnapshotSizes.Count();
      if (fullAvg < 5120) Print("[DDM BENCHMARK] PASS: Full target met");
      else Print("[DDM BENCHMARK] FAIL: Full target missed (" + fullAvg + " bytes)");
    }
  }
  
  static void Reset() {
    s_FullSnapshotSizes.Clear();
    s_DeltaSnapshotSizes.Clear();
  }
  
  static void SimulateRefreshCycle(int numProducts, int numZones, bool dynamicDemand, bool marketIntelligence, bool smartInventory, bool communityOrders) {
    Print("[DDM BENCHMARK] Simulating: " + numProducts + " products, " + numZones + " zones");
    Print("[DDM BENCHMARK] Features: DynamicDemand=" + dynamicDemand + ", MarketIntel=" + marketIntelligence + ", SmartInv=" + smartInventory + ", Orders=" + communityOrders);
    
    DDMConfig config = new DDMConfig();
    config.Enabled = true;
    config.DynamicDemand = dynamicDemand;
    config.MarketIntelligence = marketIntelligence;
    config.SmartInventory = smartInventory;
    config.CommunityOrders = communityOrders;
    config.Products = new array<ref DDMProduct>();
    
    for (int i = 0; i < numProducts; i++) {
      DDMProduct p = new DDMProduct("TestItem" + i, "Test Item " + i, 100 + i * 10, 10, 20, "TestCategory");
      config.Products.Insert(p);
    }
    
    for (int z = 0; z < numZones; z++) {
      DDMZone zone = new DDMZone();
      zone.Name = "Zone" + z;
      zone.Position = "0 0 0";
      zone.Radius = 50;
      zone.AllowBuy = true;
      zone.AllowSell = true;
      config.Zones.Insert(zone);
    }
    
    DDMServer server = new DDMServer();
    server.m_Config = config;
    server.m_Ready = true;
    server.m_State = new DDMLedger();
    server.m_State.Revision = 1;
    server.m_State.ZoneStocks = new array<ref DDMZoneStock>();
    server.m_State.ZoneHistory = new array<ref DDMZonePricePoint>();
    server.m_State.Orders = new array<ref DDMOrder>();
    server.m_State.Contributions = new array<ref DDMContribution>();
    server.m_State.Accounts = new array<ref DDMAccount>();
    server.m_State.News = new array<string>();
    
    foreach (DDMProduct p: config.Products) {
      for (int z = 0; z < numZones; z++) {
        server.m_State.ZoneStocks.Insert(new DDMZoneStock(z, p.ClassName, p.InitialStock));
      }
    }
    
    server.m_Products.Clear();
    foreach (DDMProduct p: config.Products) {
      server.m_Products.Insert(p.ClassName, p);
      p.Slots = 1;
      p.ReserveSpread = dynamicDemand || communityOrders;
      if (dynamicDemand) p.Pricing = config.Demand;
      p.PriceHistory = new array<ref DDMPricePoint>();
    }
    
    server.BuildSearchIndex();
    server.m_CategoriesRev = 1;
    server.m_BulletinRev = 1;
    server.m_OrdersRev = 1;
    server.m_InventoryRev = 1;
    
    Print("[DDM BENCHMARK] Server initialized, measuring full snapshot...");
    Reset();
    
    PlayerBase mockPlayer = new PlayerBase();
    mockPlayer.DDMFilter = "";
    mockPlayer.DDMCategory = "";
    mockPlayer.DDMInventoryOnly = false;
    mockPlayer.DDMSort = 0;
    mockPlayer.DDMPage = 0;
    mockPlayer.DDMQuoteToken = 0;
    mockPlayer.DDMQuotedClasses = new array<string>();
    
    DDMAccount account = new DDMAccount("test_player", 5000);
    
    ScriptRPC mockRpc = new ScriptRPC();
    int originalWrite = mockRpc.GetWriteCount();
    server.Reply(mockPlayer, account, "Benchmark test");
    int fullSize = mockRpc.GetWriteCount() - originalWrite;
    OnRPCSent(DDMProtocol.SNAPSHOT, fullSize);
    
    Print("[DDM BENCHMARK] Full snapshot size: " + fullSize + " bytes");
    
    mockPlayer.DDMQuoteToken = 1;
    mockPlayer.DDMQuoteZone = 0;
    mockPlayer.DDMQuoteZoneRevision = 0;
    mockPlayer.DDMQuoteRevision = 1;
    mockPlayer.DDMQuoteTime = GetGame().GetTime();
    
    server.m_PlayerCatalogRev.Set("test_player", 1);
    server.m_PlayerCategoriesRev.Set("test_player", 1);
    server.m_PlayerBulletinRev.Set("test_player", 1);
    server.m_PlayerOrdersRev.Set("test_player", 1);
    server.m_PlayerInventoryRev.Set("test_player", 1);
    server.m_PlayerLastFullSnapshotRev.Set("test_player", 1);
    
    server.m_State.Revision = 2;
    server.m_InventoryRev++;
    
    Print("[DDM BENCHMARK] Measuring delta snapshot (stock change)...");
    mockRpc = new ScriptRPC();
    originalWrite = mockRpc.GetWriteCount();
    server.Reply(mockPlayer, account, "Delta test");
    int deltaSize = mockRpc.GetWriteCount() - originalWrite;
    OnRPCSent(DDMProtocol.SNAPSHOT_DELTA, deltaSize);
    
    Print("[DDM BENCHMARK] Delta snapshot size: " + deltaSize + " bytes");
    
    for (int i = 0; i < 5; i++) {
      server.m_State.Revision++;
      server.m_InventoryRev++;
      mockRpc = new ScriptRPC();
      originalWrite = mockRpc.GetWriteCount();
      server.Reply(mockPlayer, account, "Delta test " + i);
      deltaSize = mockRpc.GetWriteCount() - originalWrite;
      OnRPCSent(DDMProtocol.SNAPSHOT_DELTA, deltaSize);
    }
    
    LogResults();
  }
}

class ScriptRPC {
  protected ref array<int> m_WrittenInts = new array<int>();
  protected ref array<string> m_WrittenStrings = new array<string>();
  protected ref array<bool> m_WrittenBools = new array<bool>();
  int m_WriteCount = 0;
  
  void Write(int value) { m_WrittenInts.Insert(value); m_WriteCount += 4; }
  void Write(string value) { m_WrittenStrings.Insert(value); m_WriteCount += value.Length() + 1; }
  void Write(bool value) { m_WrittenBools.Insert(value); m_WriteCount += 1; }
  void Write(float value) { m_WriteCount += 4; }
  void Write(vector value) { m_WriteCount += 12; }
  int GetWriteCount() { return m_WriteCount; }
  void Send(PlayerBase player, int rpcType, bool guaranteed, PlayerIdentity identity) {}
}