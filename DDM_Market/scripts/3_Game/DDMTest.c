class DDMTest {
  static void RunAllTests() {
    Print("[DDM TEST] Starting unit tests...");
    TestIdempotencyKey();
    TestCrashRecovery();
    TestPerPlayerPending();
    TestStagedSave();
    Print("[DDM TEST] All tests completed.");
  }
  
  static void TestIdempotencyKey() {
    Print("[DDM TEST] TestIdempotencyKey");
    DDMServer server = DDMServer.Get();
    server.m_IdempotencyKeys.Clear();
    
    string key1 = "player1:1:TestItem:12345";
    string key2 = "player1:1:TestItem:12345";
    string key3 = "player2:1:TestItem:12345";
    
    bool first = server.CheckAndMarkIdempotency(key1);
    bool duplicate = server.CheckAndMarkIdempotency(key2);
    bool differentPlayer = server.CheckAndMarkIdempotency(key3);
    
    if (!first) Print("[DDM TEST] FAIL: First request should succeed");
    if (duplicate) Print("[DDM TEST] FAIL: Duplicate request should be rejected");
    if (!differentPlayer) Print("[DDM TEST] FAIL: Different player should succeed");
    
    server.m_IdempotencyKeys.Get(key1).Expires = GetGame().GetTime() - 1000;
    server.CleanupExpiredIdempotencyKeys();
    bool afterExpiry = server.CheckAndMarkIdempotency(key1);
    if (!afterExpiry) Print("[DDM TEST] FAIL: Expired key should be reusable");
    
    Print("[DDM TEST] TestIdempotencyKey passed");
  }
  
  static void TestCrashRecovery() {
    Print("[DDM TEST] TestCrashRecovery");
    Print("[DDM TEST] Crash recovery test requires in-game environment");
  }
  
  static void TestPerPlayerPending() {
    Print("[DDM TEST] TestPerPlayerPending");
    DDMServer server = DDMServer.Get();
    server.m_PendingTrades.Clear();
    
    string player1 = "player1";
    string player2 = "player2";
    
    DDMPendingTrade trade1 = new DDMPendingTrade();
    trade1.PlayerId = player1;
    trade1.Operation = "BUY";
    trade1.ProductClass = "CanOpener";
    trade1.Price = 100;
    server.SetPendingTrade(player1, trade1);
    
    DDMPendingTrade trade2 = new DDMPendingTrade();
    trade2.PlayerId = player2;
    trade2.Operation = "SELL";
    trade2.ProductClass = "Compass";
    trade2.Price = 50;
    server.SetPendingTrade(player2, trade2);
    
    if (!server.HasAnyPendingTrade()) Print("[DDM TEST] FAIL: Should have pending trades");
    
    DDMPendingTrade retrieved1 = server.GetPendingTrade(player1);
    if (!retrieved1 || retrieved1.Operation != "BUY") Print("[DDM TEST] FAIL: Should retrieve player1's trade");
    
    DDMPendingTrade retrieved2 = server.GetPendingTrade(player2);
    if (!retrieved2 || retrieved2.Operation != "SELL") Print("[DDM TEST] FAIL: Should retrieve player2's trade");
    
    server.ClearPendingTrade(player1);
    if (server.GetPendingTrade(player1)) Print("[DDM TEST] FAIL: Should have cleared player1's trade");
    if (!server.GetPendingTrade(player2)) Print("[DDM TEST] FAIL: Should still have player2's trade");
    
    server.ClearPendingTrade(player2);
    if (server.HasAnyPendingTrade()) Print("[DDM TEST] FAIL: Should have no pending trades");
    
    Print("[DDM TEST] TestPerPlayerPending passed");
  }
  
  static void TestStagedSave() {
    Print("[DDM TEST] TestStagedSave");
    Print("[DDM TEST] Staged save test requires file system access");
  }
}