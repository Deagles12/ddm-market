class DDMBulletinCache { int Revision; ref array<string> Lines = new array<string>(); };
class DDMServer {
 static const string DIR = "$profile:DDM_Market";
 static const string CONFIG = "$profile:DDM_Market/Config.json";
 static const string STATE = "$profile:DDM_Market/Ledger.json";
 static const string JOURNAL = "$profile:DDM_Market/Pending.json";
 static const string BACKUP = "$profile:DDM_Market/Ledger.previous.json";
 protected ref map<int, ref map<string, bool>> m_ZoneClasses = new map<int, ref map<string, bool>>();
 protected ref map<int, ref DDMBulletinCache> m_Bulletins = new map<int, ref DDMBulletinCache>();
 protected ref map<int, Object> m_Terminals = new map<int, Object>();
 protected ref map<string, string> m_SearchKeys = new map<string, string>();
 protected ref map<string, ref DDMProduct> m_Products = new map<string, ref DDMProduct>();
 protected ref map<string, ref DDMStock> m_Stocks = new map<string, ref DDMStock>();
 protected ref map<string, ref DDMAccount> m_Accounts = new map<string, ref DDMAccount>();
 protected static ref DDMServer s_Instance;
 protected ref DDMConfig m_Config;
 protected ref DDMLedger m_State;
 protected bool m_Ready;
 protected int m_Token;
 protected ItemBase m_SaleItem;
 protected PlayerBase m_SalePlayer;
 protected ref DDMProduct m_SaleProduct;
 protected ref DDMAccount m_SaleAccount;
 protected int m_SalePrice;
 protected ref array<ItemBase> m_BulkItems;
 protected ref array<string> m_BulkClasses;
 protected ref array<int> m_BulkPrices;
 protected PlayerBase m_BulkPlayer;
 protected ref DDMAccount m_BulkAccount;
 static DDMServer Get() {
  if (!s_Instance) s_Instance = new DDMServer();
  return s_Instance;
 }
 void Init() {
  if (GetGame().IsServer()) GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(EconomyTick);
  m_Ready = false;
  MakeDirectory(DIR);
  ExportCatalogProbe();
  string error;
  m_Config = new DDMConfig();
  if (!FileExist(CONFIG)) {
   m_Config.Defaults();
   if (!JsonFileLoader<DDMConfig>.SaveFile(CONFIG, m_Config, error)) { Print("[DDM] " + error); return; }
  } else if (!JsonFileLoader<DDMConfig>.LoadFile(CONFIG, m_Config, error)) { Print("[DDM] " + error); return; }
  if (m_Config && (m_Config.Version == 1 || m_Config.Version == 2 || m_Config.Version == 3 || m_Config.Version == 4 || m_Config.Version == 5)) { m_Config.Version = 6; if (!m_Config.ProtectedClasses) m_Config.ProtectedClasses = new array<string>(); Print("[DDM] Legacy config accepted in memory; see migration guide"); }
  if (!ValidateConfig()) { Print("[DDM] Invalid config; disabled"); return; }
  if (!m_Config.Enabled) { Print("[DDM] Configure Position and Enabled in Config.json; restart"); return; }
  if (FileExist(JOURNAL)) { Print("[DDM] Pending journal exists; manual reconciliation required"); return; }
  if (!FileExist(STATE) && FileExist(BACKUP)) { Print("[DDM] Ledger missing but backup exists; refusing reset"); return; }
  m_State = new DDMLedger();
  if (FileExist(STATE)) {
   if (!JsonFileLoader<DDMLedger>.LoadFile(STATE, m_State, error)) { Print("[DDM] " + error); return; }
  } else {
   foreach (DDMProduct initial: m_Config.Products) m_State.Stocks.Insert(new DDMStock(initial.ClassName, initial.InitialStock));
   if (!Save()) return;
  }
  if (!ValidateState()) { Print("[DDM] Invalid ledger or pending trade; market locked"); return; }
  if (m_State.Version < 3) {
   foreach (DDMOrder legacy: m_State.Orders) {
    if (!legacy) continue;
    legacy.Paid = true;
    legacy.Expired = !legacy.Complete;
   }
   m_State.Version = 3;
   if (!Save()) return;
  }
  if (!m_State.History) m_State.History = new array<ref DDMPricePoint>(); if (!m_State.Orders) m_State.Orders = new array<ref DDMOrder>(); if (!m_State.Contributions) m_State.Contributions = new array<ref DDMContribution>();
  m_Bulletins.Clear();
  m_Products.Clear(); m_Stocks.Clear(); m_Accounts.Clear(); m_SearchKeys.Clear();
  foreach (DDMStock st: m_State.Stocks) m_Stocks.Insert(st.ClassName, st);
  foreach (DDMAccount ac: m_State.Accounts) m_Accounts.Insert(ac.Id, ac);
  foreach (DDMProduct p: m_Config.Products) {
   m_Products.Insert(p.ClassName, p);
   p.Stock = FindStock(p.ClassName).Count;
   p.Slots = 1;
   p.ReserveSpread = m_Config.DynamicDemand || m_Config.CommunityOrders;
   if (m_Config.DynamicDemand) p.Pricing = m_Config.Demand;
   if (p.BuyFloor() < 2 || p.BuyFloor() > p.BuyCeiling()) { Print("[DDM] Invalid price bounds for " + p.ClassName); return; }
   p.PriceHistory.Clear();
   string key = p.Label + " " + p.ClassName + " " + p.Category;
   key.ToLower();
   m_SearchKeys.Insert(p.ClassName, key);
   array<int> size = new array<int>();
   GetGame().ConfigGetIntArray("CfgVehicles " + p.ClassName + " itemSize", size);
   if (size.Count() == 2 && size[0] > 0 && size[0] <= 100 && size[1] > 0 && size[1] <= 100) p.Slots = size[0] * size[1];
  }
  foreach (DDMPricePoint point: m_State.History) {
   if (!point) continue;
   DDMProduct historicProduct = FindProduct(point.ClassName);
   if (!historicProduct) continue;
   historicProduct.PriceHistory.Insert(point);
   if (historicProduct.PriceHistory.Count() > DDMProtocol.MAX_HISTORY) historicProduct.PriceHistory.RemoveOrdered(0);
  }
  m_ZoneClasses.Clear();
  for (int zoneIndex = 0; zoneIndex < m_Config.Zones.Count(); zoneIndex++) {
   DDMZone zone = m_Config.Zones[zoneIndex];
   if (!zone.Classes || zone.Classes.Count() == 0) continue;
   map<string, bool> allowedClasses = new map<string, bool>();
   foreach (string className: zone.Classes) {
    if (!m_Products.Contains(className) || allowedClasses.Contains(className)) { Print("[DDM] Invalid trader assortment"); return; }
    allowedClasses.Insert(className, true);
   }
   m_ZoneClasses.Insert(zoneIndex, allowedClasses);
  }
  if (!InitDemand()) { Print("[DDM] Invalid demand ledger; market locked"); return; }
  if (!SpawnTerminals()) return;
  m_Ready = true;
  EconomyTick();
  if (!m_Ready) return;
  if (m_Config.DynamicDemand || m_Config.MarketIntelligence || m_Config.CommunityOrders)
   GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(EconomyTick, 60000, true);
  Print("[DDM] Ready");
 }
 protected void ExportCatalogProbe() {
  string input = "$profile:DDM_Market/CatalogProbe.json";
  string output = "$profile:DDM_Market/CatalogMetadata.json";
  if (!FileExist(input) || FileExist(output)) return;
  string error;
  DDMCatalogProbe probe = new DDMCatalogProbe();
  if (!JsonFileLoader<DDMCatalogProbe>.LoadFile(input, probe, error) || !probe || !probe.Names || probe.Names.Count() > 20000) {
   Print("[DDM] Catalog probe is invalid or exceeds 20000 items");
   return;
  }
  DDMCatalogDump dump = new DDMCatalogDump();
  foreach (string cls: probe.Names) {
   if (cls.Length() < 1 || cls.Length() > 80 || cls.Contains(" ")) continue;
   string path = "CfgVehicles " + cls;
   if (!GetGame().ConfigIsExisting(path)) continue;
   DDMCatalogClass row = new DDMCatalogClass();
   row.ClassName = cls;
   row.Scope = GetGame().ConfigGetInt(path + " scope");
   row.Inventory = GetGame().IsKindOf(cls, "Inventory_Base");
   row.Vehicle = GetGame().IsKindOf(cls, "Transport");
   row.QuantityMax = GetGame().ConfigGetFloat(path + " varQuantityMax");
   array<int> dimensions = new array<int>();
   GetGame().ConfigGetIntArray(path + " itemSize", dimensions);
   if (dimensions.Count() == 2 && dimensions[0] > 0 && dimensions[1] > 0) row.Slots = dimensions[0] * dimensions[1];
   dump.Classes.Insert(row);
  }
  if (!JsonFileLoader<DDMCatalogDump>.SaveFile(output, dump, error)) Print("[DDM] Catalog export failed: " + error);
  else Print("[DDM] Catalog metadata exported: " + dump.Classes.Count().ToString());
 }
 protected bool SpawnTerminals() {
  if (!m_Config.Zones) return true;
  for (int i = 0; i < m_Config.Zones.Count(); i++) {
   DDMZone z = m_Config.Zones[i];
   if (!z.UseTerminal) continue;
   Object terminal = GetGame().CreateObjectEx("DDM_TradeTerminal", z.Position, ECE_SETUP | ECE_CREATEPHYSICS | ECE_KEEPHEIGHT | ECE_NOLIFETIME | ECE_NOPERSISTENCY_WORLD);
   if (!terminal) { Print("[DDM] Terminal spawn failed: " + z.Name); return false; }
   terminal.SetOrientation(z.Orientation);
   m_Terminals.Insert(i, terminal);
  }
  return true;
 }
 protected bool ValidateConfig() {
  if (!m_Config || m_Config.Version != 6 || !m_Config.Products) return false;
  if (!ValidDemandConfig()) return false;
  if (m_Config.OrderLifetimeMinutes < 30 || m_Config.OrderLifetimeMinutes > 10080 || m_Config.OrderMaxActive < 1 || m_Config.OrderMaxActive > 5) return false;
  if (m_Config.OrderMaxContribution < 1 || m_Config.OrderMaxContribution > 1000 || m_Config.OrderBudget < 1 || m_Config.OrderBudget > 10000000 || m_Config.OrderMinDemand < 0 || m_Config.OrderMinDemand > 100) return false;
  if (!m_Config.ProtectedClasses) m_Config.ProtectedClasses = new array<string>();
  if (m_Config.HistoryIntervalMinutes < 5 || m_Config.HistoryIntervalMinutes > 1440 || m_Config.OrderIntervalMinutes < 30 || m_Config.OrderIntervalMinutes > 10080 || m_Config.OrderRewardPerItem < 1 || m_Config.OrderRewardPerItem > 100000 || m_Config.OrderTarget < 1 || m_Config.OrderTarget > 10000 || m_Config.ProtectedClasses.Count() > 256) return false;
  if (m_Config.Radius < 1 || m_Config.Radius > 30 || m_Config.StartingBalance < 0 || m_Config.StartingBalance > DDMProtocol.MAX_MONEY) return false;
  if (m_Config.Enabled && m_Config.Position == "0 0 0" && (!m_Config.Zones || m_Config.Zones.Count() == 0)) return false;
  if (m_Config.Products.Count() < 1 || m_Config.Products.Count() > DDMProtocol.MAX_PRODUCTS) return false;
  if (m_Config.Zones) {
   if (m_Config.Zones.Count() > 64) return false;
   ref array<string> zoneNames = new array<string>();
   foreach (DDMZone zone: m_Config.Zones) {
    if (!zone || zone.Name == "" || zone.Name.Length() > 80 || zone.Position == "0 0 0" || zone.Radius < 1 || zone.Radius > 30) return false;
    string zoneKey = zone.Name; zoneKey.ToLower();
    if (zoneNames.Find(zoneKey) != -1 || (!zone.AllowBuy && !zone.AllowSell) || !zone.Categories || zone.Categories.Count() > 64) return false;
    zoneNames.Insert(zoneKey);
    ref array<string> cats = new array<string>();
    foreach (string cat: zone.Categories) {
     if (cat == "" || cat.Length() > 40) return false;
     cat.ToLower(); if (cats.Find(cat) != -1) return false; cats.Insert(cat);
    }
   }
  }
  map<string, bool> seen = new map<string, bool>();
  foreach (DDMProduct p: m_Config.Products) {
   if (!p || p.ClassName == "" || p.ClassName.Length() > 80 || p.Label == "" || p.Label.Length() > 80 || p.Category == "" || p.Category.Length() > 40) return false;
   string normalizedClass = p.ClassName; normalizedClass.ToLower();
   if (seen.Contains(normalizedClass)) return false;
   seen.Insert(normalizedClass, true);
   if (!GetGame().ConfigIsExisting("CfgVehicles " + p.ClassName)) return false;
   if (!GetGame().IsKindOf(p.ClassName, "Inventory_Base")) return false;
   if (GetGame().ConfigGetInt("CfgVehicles " + p.ClassName + " scope") != 2) return false;
   if (GetGame().ConfigGetFloat("CfgVehicles " + p.ClassName + " varQuantityMax") > 0) return false;
   if (p.MinBuy < 0 || p.MinBuy == 1 || p.MinBuy > DDMProtocol.MAX_PRICE || p.MaxBuy < 0 || p.MaxBuy > DDMProtocol.MAX_PRICE || p.SellPercent < 0 || p.SellPercent > 95) return false;
   if (p.BaseBuy < 10 || p.BaseBuy > 100000 || p.Capacity < 1 || p.Capacity > 10000 || p.InitialStock < 0 || p.InitialStock > p.Capacity) return false;
  }
  // Detect typos in category filters before accepting a configuration.
  if (m_Config.Zones) {
   foreach (DDMZone trader: m_Config.Zones) {
    foreach (string allowed: trader.Categories) {
     bool found = false; allowed.ToLower();
     foreach (DDMProduct product: m_Config.Products) { string category = product.Category; category.ToLower(); if (category == allowed) { found = true; break; } }
     if (!found) return false;
    }
   }
  }
  return true;
 }
 protected bool ValidateState() {
  if (!m_State || (m_State.Version != 1 && m_State.Version != 2 && m_State.Version != 3) || m_State.Revision < 1 || m_State.Revision >= 2000000000 || m_State.Pending != "" || !m_State.Accounts || !m_State.Stocks) return false;
  if (!m_State.News || m_State.News.Count() > 24) return false;
  if (m_State.Stocks.Count() != m_Config.Products.Count() || !m_State.History || !m_State.Orders || !m_State.Contributions || m_State.History.Count() > DDMProtocol.MAX_PRODUCTS * DDMProtocol.MAX_HISTORY || m_State.Orders.Count() > 1000 || m_State.Contributions.Count() > 10000) return false;
  map<string, bool> ids = new map<string, bool>();
  foreach (DDMAccount a: m_State.Accounts) {
   if (!a || a.Id == "" || a.Balance < 0 || a.Balance > DDMProtocol.MAX_MONEY || ids.Contains(a.Id)) return false;
   ids.Insert(a.Id, true);
  }
  map<string, ref DDMStock> stocks = new map<string, ref DDMStock>();
  foreach (DDMStock candidate: m_State.Stocks) {
   if (!candidate || stocks.Contains(candidate.ClassName)) return false;
   stocks.Insert(candidate.ClassName, candidate);
  }
  foreach (DDMProduct p: m_Config.Products) {
   DDMStock stock = stocks.Get(p.ClassName);
   if (!stock || stock.Count < 0 || stock.Count > p.Capacity) return false;
  }
  return true;
 }
 protected DDMStock FindStock(string cls) {
  return m_Stocks.Get(cls);
 }
 protected DDMProduct FindProduct(string cls) {
  return m_Products.Get(cls);
 }
 protected DDMAccount Account(string id) {
  DDMAccount existing = m_Accounts.Get(id);
  if (existing) return existing;
  DDMAccount fresh = new DDMAccount(id, m_Config.StartingBalance);
  m_State.Accounts.Insert(fresh);
  if (!Save()) return null;
  m_Accounts.Insert(id, fresh);
  return fresh;
 }
 protected bool Save(bool backup = true) {
  string error;
  if (backup && FileExist(STATE)) {
   if (FileExist(BACKUP) && !DeleteFile(BACKUP)) { m_Ready = false; Print("[DDM] Backup cleanup failure"); return false; }
   if (!CopyFile(STATE, BACKUP)) { m_Ready = false; Print("[DDM] Backup failure"); return false; }
  }
  if (!JsonFileLoader<DDMLedger>.SaveFile(STATE, m_State, error)) {
   m_Ready = false; Print("[DDM] LEDGER SAVE FAILURE: " + error); return false;
  }
  return true;
 }
 // -2 outside, -1 legacy single zone, otherwise index of nearest eligible trader.
 protected int ResolveZone(PlayerBase p) {
  if (!p || !p.IsAlive() || p.IsUnconscious()) return -2;
  if (m_Config.Zones && m_Config.Zones.Count() > 0) {
   int best = -2; float bestDistance = 1000000;
   for (int i = 0; i < m_Config.Zones.Count(); i++) {
    DDMZone z = m_Config.Zones[i];
    vector pos = z.Position;
    if (z.UseTerminal) {
     Object terminal = m_Terminals.Get(i);
     if (!terminal) continue;
     pos = terminal.GetPosition();
    }
    float distance = vector.Distance(p.GetPosition(), pos);
    if (distance <= z.Radius && distance < bestDistance) { best = i; bestDistance = distance; }
   }
   return best;
  }
  if (vector.Distance(p.GetPosition(), m_Config.Position) <= m_Config.Radius) return -1;
  return -2;
 }
 protected bool Near(PlayerBase p) { return ResolveZone(p) != -2; }
 protected bool AllowsProduct(int zone, DDMProduct product) {
  if (zone == -1) return true;
  if (zone < 0 || zone >= m_Config.Zones.Count() || !product) return false;
  DDMZone z = m_Config.Zones[zone];
  map<string, bool> allowed = m_ZoneClasses.Get(zone);
  if (allowed && !allowed.Contains(product.ClassName)) return false;
  if (z.Categories.Count() == 0) return true;
  string category = product.Category; category.ToLower();
  foreach (string allowedCategory: z.Categories) { allowedCategory.ToLower(); if (category == allowedCategory) return true; }
  return false;
 }
 protected bool Begin(string op, DDMAccount a, DDMProduct p, int price) {
  return BeginEntry(string.Format("%1 | %2 | %3 | %4 | rev %5", op, a.Id, p.ClassName, price, m_State.Revision));
 }
 protected bool BeginEntry(string entry) {
  m_State.Pending = entry;
  DDMJournal journal = new DDMJournal();
  journal.Entry = m_State.Pending; journal.Revision = m_State.Revision;
  string error;
  if (FileExist(JOURNAL) || !JsonFileLoader<DDMJournal>.SaveFile(JOURNAL, journal, error)) { m_Ready = false; return false; }
  DDMJournal check = new DDMJournal();
  if (!JsonFileLoader<DDMJournal>.LoadFile(JOURNAL, check, error) || !check || check.Entry != journal.Entry || check.Revision != journal.Revision) { m_Ready = false; return false; }
  if (!Save()) return false;
  Print("[DDM] BEGIN " + m_State.Pending);
  return true;
 }
 protected bool Finish() {
  string entry = m_State.Pending;
  m_State.Pending = "";
  m_State.Revision++;
  if (!Save(false)) return false;
  if (!ClearJournal()) return false;
  Print("[DDM] COMMIT " + entry);
  return true;
 }
 protected bool Cancel() {
  Print("[DDM] CANCEL " + m_State.Pending);
  m_State.Pending = "";
  if (!Save(false)) return false;
  return ClearJournal();
 }
 protected bool ClearJournal() {
  if (!DeleteFile(JOURNAL) || FileExist(JOURNAL)) { m_Ready = false; Print("[DDM] Journal cleanup failed"); return false; }
  return true;
 }
 void Handle(PlayerBase player, PlayerIdentity sender, int op, int token, string cls, int page, string filter, array<string> cart, int sort, bool inventoryOnly) {
  if (!GetGame().IsServer() || !player || !sender || !player.GetIdentity()) return;
  if (sender.GetId() != player.GetIdentity().GetId()) return;
  int now = GetGame().GetTime();
  if (player.DDMLastRequest != 0 && now - player.DDMLastRequest < 450) return;
  player.DDMLastRequest = now;
  if (!m_Ready) { Reply(player, null, "Market disabled or locked."); return; }
  int zone = ResolveZone(player);
  if (zone == -2) { Reply(player, null, "Move closer to the configured market zone."); return; }
  if (m_State.Revision >= 1999999999) { m_Ready = false; Reply(player, null, "Revision limit; contact admin."); return; }
  if (m_State.Pending != "") { Reply(player, null, "Transaction pending. Refresh shortly."); return; }
  if (op != DDMProtocol.REFRESH && op != DDMProtocol.BUY && op != DDMProtocol.SELL && op != DDMProtocol.CART && op != DDMProtocol.SELL_BULK) return;
  if (op == DDMProtocol.SELL_BULK && !m_Config.SmartInventory) { Reply(player, null, "Smart Inventory is disabled."); return; }
  DDMAccount a = Account(sender.GetId());
  if (!a) { Reply(player, null, "Storage error."); return; }
  if (op == DDMProtocol.REFRESH) { player.DDMPage = page; player.DDMSort = sort; player.DDMInventoryOnly = inventoryOnly && m_Config.SmartInventory; player.DDMFilter = filter; player.DDMFilter.ToLower(); Reply(player, a, "Select a product. Sell pristine empty item from hands."); return; }
  if (op != DDMProtocol.BUY && op != DDMProtocol.SELL && op != DDMProtocol.CART && op != DDMProtocol.SELL_BULK) return;
  if (token <= 0 || token != player.DDMQuoteToken || player.DDMQuoteZone != zone || player.DDMQuoteRevision != m_State.Revision || now - player.DDMQuoteTime > 30000) {
   Reply(player, a, "Quote expired or stock changed. Review new prices."); return;
  }
  if (op == DDMProtocol.CART) { player.DDMQuoteToken = 0; BuyCart(player, a, zone, cart); return; }
  if (op == DDMProtocol.SELL_BULK) { player.DDMQuoteToken = 0; SellBulk(player, a, zone, cart); return; }
  if (player.DDMQuotedClasses.Find(cls) == -1) { Reply(player, a, "Product not in current quote."); return; }
  player.DDMQuoteToken = 0;
  DDMProduct p = FindProduct(cls);
  if (!p || !AllowsProduct(zone, p)) { Reply(player, a, "Product not available at this trader."); return; }
  if (zone >= 0) {
   DDMZone trader = m_Config.Zones[zone];
   if ((op == DDMProtocol.BUY && !trader.AllowBuy) || (op == DDMProtocol.SELL && !trader.AllowSell)) { Reply(player, a, "This trader does not allow that operation."); return; }
  }
  if (op == DDMProtocol.BUY) { Buy(player, a, p); return; }
  Sell(player, a, p);
 }
 protected void BuyCart(PlayerBase player, DDMAccount a, int zone, array<string> cart) {
  if (!cart || cart.Count() < 1 || cart.Count() > DDMProtocol.MAX_CART) { Reply(player, a, "Invalid basket size."); return; }
  if (zone >= 0 && !m_Config.Zones[zone].AllowBuy) { Reply(player, a, "Buying disabled at this trader."); return; }
  ref map<string, int> planned = new map<string, int>();
  ref array<int> prices = new array<int>();
  int total = 0;
  string entry = "CART | " + a.Id + " | rev " + m_State.Revision.ToString();
  foreach (string cls: cart) {
   DDMProduct p = FindProduct(cls);
   if (!p || !AllowsProduct(zone, p) || player.DDMQuotedClasses.Find(cls) == -1) { Reply(player, a, "Basket contains unavailable or unquoted item."); return; }
   int count = 0;
   if (planned.Contains(cls)) count = planned.Get(cls);
   if (count >= p.Stock) { Reply(player, a, "Basket exceeds stock."); return; }
   int price = p.BuyAt(p.Stock - count);
   planned.Set(cls, count + 1); prices.Insert(price); total += price;
   entry += " | " + cls + ":" + price.ToString();
  }
  if (a.Balance < total) { Reply(player, a, "Insufficient credits for basket."); return; }
  if (!BeginEntry(entry)) { Reply(player, null, "Storage error."); return; }
  int delivered = 0; int spent = 0;
  for (int i = 0; i < cart.Count(); i++) {
   DDMProduct product = FindProduct(cart[i]);
   EntityAI created = player.GetInventory().CreateInInventory(product.ClassName);
   if (!created) break;
   if (created.GetHierarchyRootPlayer() != player) {
    m_Ready = false; Print("[DDM] Unexpected cart placement; manual reconciliation required"); Reply(player, null, "Market locked; contact admin."); return;
   }
   a.Balance -= prices[i]; spent += prices[i]; product.Stock--; FindStock(product.ClassName).Count = product.Stock; delivered++;
   ObserveTrade(product, a.Id, true);
   Print("[DDM] CART DELIVERED " + product.ClassName + " | " + prices[i].ToString());
  }
  if (delivered == 0) {
   if (!Cancel()) { Reply(player, null, "Storage error."); return; }
   Reply(player, a, "No free inventory space. No charge."); return;
  }
  if (!Finish()) { Reply(player, null, "Storage error; contact admin."); return; }
  Reply(player, a, string.Format("Purchased %1/%2 items for %3 credits. Undelivered items not charged.", delivered, cart.Count(), spent), delivered);
 }
 protected void Buy(PlayerBase player, DDMAccount a, DDMProduct p) {
  int price = p.BuyPrice();
  if (p.Stock <= 0 || a.Balance < price) { Reply(player, a, "Not enough funds or stock."); return; }
  if (!Begin("BUY", a, p, price)) { Reply(player, null, "Storage error."); return; }
  EntityAI created = player.GetInventory().CreateInInventory(p.ClassName);
  if (!created) {
   if (!Cancel()) { Reply(player, null, "Storage error."); return; }
   Reply(player, a, "No free inventory space. No charge."); return;
  }
  if (created.GetHierarchyRootPlayer() != player) {
   m_Ready = false; Print("[DDM] Unexpected item placement; pending trade requires review"); Reply(player, null, "Market locked; contact admin."); return;
  }
  a.Balance -= price; p.Stock--; FindStock(p.ClassName).Count = p.Stock;
  ObserveTrade(p, a.Id, true);
  if (!Finish()) { Reply(player, null, "Storage error; contact admin."); return; }
  Reply(player, a, "Purchased " + p.Label);
 }
 protected void Sell(PlayerBase player, DDMAccount a, DDMProduct p) {
  int price = p.SellPrice();
  if (p.Stock >= p.Capacity || a.Balance > DDMProtocol.MAX_MONEY - price) { Reply(player, a, "Stock or wallet limit."); return; }
  ItemBase item = ItemBase.Cast(player.GetItemInHands());
  if (!item || item.GetType() != p.ClassName || item.GetHierarchyRootPlayer() != player || item.GetHealthLevel() != GameConstants.STATE_PRISTINE) {
   Reply(player, a, "Hold the exact pristine item in your hands."); return;
  }
  if (item.GetInventory().AttachmentCount() > 0 || (item.GetInventory().GetCargo() && item.GetInventory().GetCargo().GetItemCount() > 0)) {
   Reply(player, a, "Remove all attachments and contents first."); return;
  }
  if (IsProtected(p.ClassName)) { Reply(player, a, "This item is protected."); return; }
  if (!Begin("SELL", a, p, price)) { Reply(player, null, "Storage error."); return; }
  m_SaleItem = item; m_SalePlayer = player; m_SaleAccount = a; m_SaleProduct = p; m_SalePrice = price;
  item.DeleteSafe();
  GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(ConfirmSale, 1200, false);
  Reply(player, null, "Verifying item removal...");
 }
 protected void ConfirmSale() {
  PlayerBase player = m_SalePlayer;
  if (m_SaleItem) {
   m_Ready = false; Print("[DDM] Item deletion unconfirmed; pending trade locked");
   if (player) Reply(player, null, "Sale unconfirmed; contact admin.");
   return;
  }
  m_SaleAccount.Balance += m_SalePrice;
  m_SaleProduct.Stock++;
  FindStock(m_SaleProduct.ClassName).Count = m_SaleProduct.Stock;
  ObserveTrade(m_SaleProduct, m_SaleAccount.Id, false);
  if (m_Config.CommunityOrders) ContributeOrder(m_SaleProduct, m_SaleAccount);
  if (Finish()) {  if (player) Reply(player, m_SaleAccount, "Sold " + m_SaleProduct.Label); }
  else { if (player) Reply(player, null, "Storage error; contact admin."); }
  m_SalePlayer = null; m_SaleAccount = null; m_SaleProduct = null;
 }
 protected void Reply(PlayerBase player, DDMAccount a, string status, int cartDelivered = 0) {
  if (!player || !player.GetIdentity()) return;
  player.DDMQuoteToken = 0;
  int zone = -2;
  if (m_Ready) zone = ResolveZone(player);
  if (a && m_Ready && zone != -2 && m_State.Pending == "") {
   m_Token++;
   if (m_Token < 1) m_Token = 1;
   player.DDMQuoteZone = zone; player.DDMQuoteToken = m_Token; player.DDMQuoteRevision = m_State.Revision; player.DDMQuoteTime = GetGame().GetTime();
  }
  ScriptRPC rpc = new ScriptRPC();
  rpc.Write(player.DDMQuoteToken);
  string traderName = "FIELD EXCHANGE"; bool allowBuy = false; bool allowSell = false;
  if (player.DDMQuoteToken > 0) {
   allowBuy = true; allowSell = true;
   if (zone >= 0) { DDMZone trader = m_Config.Zones[zone]; traderName = trader.Name; allowBuy = trader.AllowBuy; allowSell = trader.AllowSell; }
  }
  rpc.Write(traderName); rpc.Write(allowBuy); rpc.Write(allowSell);
  int balance = 0; int total = 0; int page = 0;
  ref array<ref DDMProduct> matches = new array<ref DDMProduct>();
  array<ref DDMInventoryRow> inventoryRows = new array<ref DDMInventoryRow>();
  map<string, ref DDMInventoryRow> inventoryByClass = new map<string, ref DDMInventoryRow>();
  int inventoryValue = 0;
  if (player.DDMQuoteToken > 0 && m_Config.SmartInventory) BuildInventory(player, inventoryRows, inventoryByClass, inventoryValue);
  bool showOrders = player.DDMQuoteToken > 0 && m_Config.CommunityOrders;
  array<int> ordering = new array<int>();
  player.DDMQuotedClasses.Clear();
  if (player.DDMQuoteToken > 0) {
   balance = a.Balance;
   foreach (DDMProduct product: m_Config.Products) {
    string search = m_SearchKeys.Get(product.ClassName);
    if (!AllowsProduct(zone, product)) continue;
    player.DDMQuotedClasses.Insert(product.ClassName);
    if (player.DDMFilter != "" && search.IndexOf(player.DDMFilter) == -1) continue;
    if (player.DDMInventoryOnly && !inventoryByClass.Contains(product.ClassName)) continue;
    int score = ProductSortScore(product, player.DDMSort);
    ordering.Insert(score * DDMProtocol.MAX_PRODUCTS + matches.Count());
    matches.Insert(product);
   }
   total = matches.Count(); page = player.DDMPage;
   ordering.Sort();
   int lastPage = 0;
   if (total > 0) lastPage = (total - 1) / DDMProtocol.MAX_ROWS;
   if (page > lastPage) page = lastPage;
   if (page < 0) page = 0;
   player.DDMPage = page;
  }
  int count = total - page * DDMProtocol.MAX_ROWS;
  if (count > DDMProtocol.MAX_ROWS) count = DDMProtocol.MAX_ROWS;
  rpc.Write(page); rpc.Write(total); rpc.Write(balance); rpc.Write(status); rpc.Write(cartDelivered);
  bool showFavorites = player.DDMQuoteToken > 0 && m_Config.Favorites;
  bool showInventory = player.DDMQuoteToken > 0 && m_Config.SmartInventory;
  rpc.Write(showFavorites); rpc.Write(showInventory);
  rpc.Write(inventoryValue); rpc.Write(inventoryRows.Count());
  foreach (DDMInventoryRow inv: inventoryRows) { rpc.Write(inv.ClassName); rpc.Write(inv.Label); rpc.Write(inv.Count); rpc.Write(inv.Price); rpc.Write(inv.Protected); rpc.Write(inv.Equipped); rpc.Write(inv.Sellable); }
  WriteOrders(rpc, a, zone, showOrders);
  WriteBulletin(rpc, zone, player.DDMQuoteToken > 0);
  rpc.Write(count);
  for (int i = 0; i < count; i++) {
   DDMProduct p = matches[ordering[page * DDMProtocol.MAX_ROWS + i] % DDMProtocol.MAX_PRODUCTS];
   rpc.Write(p.ClassName); rpc.Write(p.Label); rpc.Write(p.Category);
   int demand = ProductDemand(p);
   int historyCount = 0;
   if (m_Config.MarketIntelligence) historyCount = p.PriceHistory.Count();
   int trend = 0;
   if (historyCount >= 2) {
    int change = p.PriceHistory[historyCount - 1].Price - p.PriceHistory[historyCount - 2].Price;
    if (change > 0) trend = 1;
    else if (change < 0) trend = -1;
   }
   rpc.Write(p.BuyPrice()); rpc.Write(p.SellPrice()); rpc.Write(p.Stock); rpc.Write(p.Capacity); rpc.Write(p.BaseBuy); rpc.Write(demand); rpc.Write(trend);
   DDMInventoryRow ownedRow = inventoryByClass.Get(p.ClassName);
   int carriedCount = 0;
   int sellable = 0;
   if (ownedRow) { carriedCount = ownedRow.Count; sellable = ownedRow.Sellable; }
   rpc.Write(p.Slots); rpc.Write(carriedCount); rpc.Write(sellable); rpc.Write(historyCount);
   bool stableBuy = p.Pricing != null;
   rpc.Write(p.BuyFloor()); rpc.Write(p.BuyCeiling()); rpc.Write(stableBuy);
   bool requestedByOrder = showOrders && ActiveOrder(p.ClassName) != null;
   rpc.Write(requestedByOrder);
   for (int h = 0; h < historyCount; h++) rpc.Write(p.PriceHistory[h].Price);

  }
  rpc.Send(player, DDMProtocol.SNAPSHOT, true, player.GetIdentity());
 }
 protected void SellBulk(PlayerBase player, DDMAccount account, int zone, array<string> classes) {
  if (!m_Config.SmartInventory || !classes || classes.Count() < 1 || classes.Count() > DDMProtocol.MAX_CART || zone >= 0 && !m_Config.Zones[zone].AllowSell) { Reply(player, account, "Bulk sale unavailable."); return; }
  ref array<ItemBase> selected = new array<ItemBase>(); ref array<int> prices = new array<int>(); int total = 0;
  ref array<EntityAI> entries = new array<EntityAI>(); player.GetInventory().EnumerateInventory(InventoryTraversalType.LEVELORDER, entries);
  ref map<string, int> planned = new map<string, int>();
  foreach (string cls: classes) {
   DDMProduct product = FindProduct(cls); if (!product || !AllowsProduct(zone, product) || IsProtected(cls)) { Reply(player, account, "Protected or unavailable item selected."); return; }
   ItemBase candidate = null;
   foreach (EntityAI entry: entries) { ItemBase item = ItemBase.Cast(entry); if (!item || item.GetType() != cls || selected.Find(item) != -1 || !CanSellFromCargo(player, item)) continue; candidate = item; break; }
   int nextStock = product.Stock + planned.Get(cls) + 1;
   if (!candidate || nextStock > product.Capacity) { Reply(player, account, "Selected loot changed or cannot be sold safely."); return; }
   int price = product.SellAt(nextStock);
   planned.Set(cls, planned.Get(cls) + 1); total += price; selected.Insert(candidate); prices.Insert(price);
  }
  if (total <= 0) { Reply(player, account, "Nothing to sell."); return; }
  if (account.Balance > DDMProtocol.MAX_MONEY - total) { Reply(player, account, "Wallet limit; reduce selected items."); return; }
  string entryText = "BULK SELL | " + account.Id + " | " + selected.Count().ToString(); if (!BeginEntry(entryText)) { Reply(player, null, "Storage error."); return; }
  m_BulkItems = selected;
  m_BulkClasses = classes;
  m_BulkPrices = prices;
  m_BulkPlayer = player;
  m_BulkAccount = account;
  foreach (ItemBase saleItem: selected) saleItem.DeleteSafe();
  GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(ConfirmBulkSale, 1200, false);
 }
 protected void ConfirmBulkSale() {
  foreach (ItemBase remaining: m_BulkItems) {
   if (remaining) {
    m_Ready = false;
    Print("[DDM] Bulk deletion unconfirmed; pending trade locked");
    if (m_BulkPlayer) Reply(m_BulkPlayer, null, "Sale unconfirmed; contact admin.");
    return;
   }
  }
  int paid = 0;
  for (int i = 0; i < m_BulkClasses.Count(); i++) {
   DDMProduct saleProduct = FindProduct(m_BulkClasses[i]);
   saleProduct.Stock++;
   FindStock(saleProduct.ClassName).Count++;
   paid += m_BulkPrices[i];
   ObserveTrade(saleProduct, m_BulkAccount.Id, false);
  }
  m_BulkAccount.Balance += paid;
  if (m_Config.CommunityOrders) {
   foreach (string soldClass: m_BulkClasses) ContributeOrder(FindProduct(soldClass), m_BulkAccount);
  }
  bool committed = Finish();
  if (m_BulkPlayer) {
   if (committed) Reply(m_BulkPlayer, m_BulkAccount, string.Format("Sold %1 items for %2 credits.", m_BulkClasses.Count(), paid));
   else Reply(m_BulkPlayer, null, "Storage error; contact admin.");
  }
  m_BulkItems = null; m_BulkClasses = null; m_BulkPrices = null; m_BulkPlayer = null; m_BulkAccount = null;
 }
 protected bool IsCargo(EntityAI item) {
  InventoryLocation location = new InventoryLocation();
  if (!item.GetInventory().GetCurrentInventoryLocation(location)) return false;
  return location.GetType() == InventoryLocationType.CARGO;
 }

 protected bool IsProtected(string cls) {
  return cls == "DDM_TradeTerminal" || m_Config.ProtectedClasses.Find(cls) != -1;
 }
 protected int ProductDemand(DDMProduct product) {
  if (m_Config.DynamicDemand || m_Config.MarketIntelligence || m_Config.SmartInventory) return product.DemandScore();
  return 0;
 }
 protected int ProductSortScore(DDMProduct product, int sort) {
  if (sort == 1) return 100 - ProductDemand(product);
  if (sort == 2) {
   if (product.Stock >= product.Capacity) return DDMProtocol.MAX_PRICE;
   return DDMProtocol.MAX_PRICE - product.SellPrice() / product.Slots;
  }
  return product.BuyPrice();
 }
 protected bool CanSellFromCargo(PlayerBase player, ItemBase item) {
  if (!item || item == player.GetItemInHands() || item.GetHierarchyRootPlayer() != player || !IsCargo(item)) return false;
  if (item.GetHealthLevel() != GameConstants.STATE_PRISTINE || item.GetInventory().AttachmentCount() > 0) return false;
  CargoBase cargo = item.GetInventory().GetCargo();
  return !cargo || cargo.GetItemCount() == 0;
 }
 protected void BuildInventory(PlayerBase player, array<ref DDMInventoryRow> rows, map<string, ref DDMInventoryRow> byClass, out int totalValue) {
  totalValue = 0;
  array<EntityAI> entries = new array<EntityAI>();
  player.GetInventory().EnumerateInventory(InventoryTraversalType.LEVELORDER, entries);
  foreach (EntityAI entry: entries) {
   ItemBase item = ItemBase.Cast(entry);
   if (!item) continue;
   string cls = item.GetType();
   DDMProduct product = FindProduct(cls);
   if (!product) continue;
   int price = product.SellPrice();
   totalValue = Math.Min(DDMProtocol.MAX_MONEY, totalValue + price);
   DDMInventoryRow row = byClass.Get(cls);
   if (!row) {
    if (rows.Count() >= DDMProtocol.MAX_INVENTORY_ROWS) continue;
    row = new DDMInventoryRow();
    row.ClassName = cls; row.Label = product.Label; row.Price = price; row.Protected = IsProtected(cls);
    rows.Insert(row);
    byClass.Insert(cls, row);
   }
   row.Count++;
   if (!IsCargo(item)) row.Equipped = true;
   if (!row.Protected && product.Stock < product.Capacity && CanSellFromCargo(player, item)) row.Sellable++;
  }
 }
 protected DDMOrder ActiveOrder(string cls) {
  for (int i = m_State.Orders.Count() - 1; i >= 0; i--) {
   DDMOrder order = m_State.Orders[i];
   if (order && !order.Complete && !order.Expired && order.ClassName == cls) return order;
  }
  return null;
 }
 protected void ContributeOrder(DDMProduct product, DDMAccount account) {
  DDMOrder order = ActiveOrder(product.ClassName);
  if (!order || order.Deadline <= DDMPrice.UtcMinute() || order.Progress >= order.Target) return;
  DDMContribution contribution = null;
  foreach (DDMContribution existing: m_State.Contributions) {
   if (existing && existing.OrderId == order.Id && existing.PlayerId == account.Id) { contribution = existing; break; }
  }
  if (contribution && contribution.Count >= order.ContributionLimit) return;
  if (!contribution) {
   if (m_State.Contributions.Count() >= 10000) return;
   contribution = new DDMContribution();
   contribution.OrderId = order.Id;
   contribution.PlayerId = account.Id;
   m_State.Contributions.Insert(contribution);
   order.Participants++;
  }
  contribution.Count++;
  order.Progress++;
  Print("[DDM] ORDER CONTRIBUTION " + order.Id);
  if (order.Progress != order.Target || order.Paid) return;
  int unitBonus = Math.Min(order.Reward, RewardCeiling(product));
  foreach (DDMContribution share: m_State.Contributions) {
   if (!share || share.OrderId != order.Id || share.PaymentId != "") continue;
   DDMAccount recipient = m_Accounts.Get(share.PlayerId);
   if (!recipient) continue;
   share.BonusPaid = Math.Min(share.Count * unitBonus, DDMProtocol.MAX_MONEY - recipient.Balance);
   recipient.Balance += share.BonusPaid;
   share.PaymentId = order.Id + ":" + share.PlayerId;
  }
  order.Complete = true;
  order.Paid = true;
  AddNews("Order completed: " + product.Label);
  Print("[DDM] ORDER COMPLETED " + order.Id);
 }
 protected void WriteOrders(ScriptRPC rpc, DDMAccount account, int zone, bool enabled) {
  array<ref DDMOrder> visible = new array<ref DDMOrder>();
  int now = 0;
  if (enabled) {
   now = DDMPrice.UtcMinute();
   foreach (DDMOrder order: m_State.Orders) {
    if (order && !order.Complete && !order.Expired && order.Deadline > now && AllowsProduct(zone, FindProduct(order.ClassName))) visible.Insert(order);
   }
  }
  rpc.Write(visible.Count());
  foreach (DDMOrder listing: visible) {
   int personal = 0;
   foreach (DDMContribution share: m_State.Contributions) {
    if (share && share.OrderId == listing.Id && share.PlayerId == account.Id) { personal = share.Count; break; }
   }
   rpc.Write(FindProduct(listing.ClassName).Label);
   rpc.Write(listing.Target); rpc.Write(listing.Progress); rpc.Write(listing.Reward);
   rpc.Write(listing.Participants); rpc.Write(personal);
   int minutesLeft = listing.Deadline - now;
   rpc.Write(minutesLeft);
  }
 }
 protected void AddNews(string message) {
  if (!m_Config.MarketBulletin || m_State.News.Find(message) != -1) return;
  if (m_State.News.Count() >= 24) m_State.News.RemoveOrdered(0);
  m_State.News.Insert(message);
 }
 protected void InsertLeader(array<ref DDMProduct> leaders, array<int> scores, DDMProduct product, int score) {
  for (int i = 0; i < scores.Count(); i++) {
   if (score <= scores[i]) continue;
   scores.InsertAt(score, i);
   leaders.InsertAt(product, i);
   if (scores.Count() > 3) { scores.RemoveOrdered(3); leaders.RemoveOrdered(3); }
   return;
  }
  if (scores.Count() < 3) { scores.Insert(score); leaders.Insert(product); }
 }
 protected void WriteBulletin(ScriptRPC rpc, int zone, bool allowed) {
  if (!allowed || !m_Config.MarketBulletin) { rpc.Write(0); return; }
  DDMBulletinCache cached = m_Bulletins.Get(zone);
  if (!cached || cached.Revision != m_State.Revision) {
   cached = new DDMBulletinCache();
   cached.Revision = m_State.Revision;
   array<ref DDMProduct> hot = new array<ref DDMProduct>();
   array<ref DDMProduct> loot = new array<ref DDMProduct>();
   array<ref DDMProduct> movers = new array<ref DDMProduct>();
   array<int> heat = new array<int>();
   array<int> returnScore = new array<int>();
   array<int> changes = new array<int>();
   foreach (DDMProduct product: m_Config.Products) {
    if (!AllowsProduct(zone, product)) continue;
    int score = product.DemandScore();
    if (product.Stock < product.Capacity && !IsProtected(product.ClassName)) {
     InsertLeader(hot, heat, product, score);
     int payout = product.SellPrice();
     DDMOrder order = ActiveOrder(product.ClassName);
     if (m_Config.CommunityOrders && order) payout += order.Reward;
     InsertLeader(loot, returnScore, product, payout * 2 + payout * 10 / product.Slots + score);
    }
    int trend = RecentChange(product);
    if (trend != 0) InsertLeader(movers, changes, product, Math.AbsInt(trend));
   }
   foreach (DDMProduct hotItem: hot) cached.Lines.Insert(string.Format("HOT | %1 | demand %2/100", hotItem.Label, hotItem.DemandScore()));
   foreach (DDMProduct lootItem: loot) cached.Lines.Insert(string.Format("LOOT | %1 | %2 CR | %3 slots", lootItem.Label, lootItem.SellPrice(), lootItem.Slots));
   foreach (DDMProduct mover: movers) cached.Lines.Insert(string.Format("PRICE MOVE | %1 | %2%%", mover.Label, RecentChange(mover)));
   for (int n = m_State.News.Count() - 1; n >= 0 && n >= m_State.News.Count() - 4; n--) cached.Lines.Insert("NEWS | " + m_State.News[n]);
   m_Bulletins.Set(zone, cached);
  }
  rpc.Write(cached.Lines.Count());
  foreach (string line: cached.Lines) rpc.Write(line);
 }
 protected int RecentChange(DDMProduct product) {
  int count = product.PriceHistory.Count();
  if (count < 2 || product.PriceHistory[0].Price < 1) return 0;
  int original = product.PriceHistory[0].Price;
  return (product.PriceHistory[count - 1].Price - original) * 100 / original;
 }
 protected int RewardCeiling(DDMProduct product) {
  int percent = product.SellPercent;
  if (percent == 0) {
   percent = 60;
   if (product.Pricing) percent = product.Pricing.SellPercent;
  }
  int floor = product.BuyFloor();
  return Math.Max(0, floor - 1 - floor * percent / 100);
 }
 protected bool ValidDemandConfig() {
  DDMDemandConfig cfg = m_Config.Demand;
  if (!cfg) return !m_Config.DynamicDemand;
  if (cfg.WindowMinutes < 5 || cfg.WindowMinutes > 1440 || cfg.PriceInterval < 1 || cfg.PriceInterval > 1440) return false;
  if (cfg.MinPercent < 10 || cfg.MinPercent > 100 || cfg.MaxPercent < 100 || cfg.MaxPercent > 200) return false;
  if (cfg.StockWeight < 0 || cfg.TurnoverWeight < 0 || cfg.BuyerWeight < 0 || cfg.ShortageWeight < 0) return false;
  if (cfg.StockWeight + cfg.TurnoverWeight + cfg.BuyerWeight + cfg.ShortageWeight != 100) return false;
  if (cfg.ScorePriceImpact < 0 || cfg.ScorePriceImpact > 100 || cfg.MaxStepPercent < 1 || cfg.MaxStepPercent > 25) return false;
  return cfg.SellPercent >= 10 && cfg.SellPercent <= 95;
 }
 protected bool InitDemand() {
  if (!m_State.DemandStats || m_State.DemandStats.Count() > DDMProtocol.MAX_PRODUCTS) return false;
  if (!m_Config.DynamicDemand) return true;
  map<string, ref DDMDemandStats> existing = new map<string, ref DDMDemandStats>();
  foreach (DDMDemandStats stats: m_State.DemandStats) {
   if (!stats || !stats.Buyers || stats.Buyers.Count() > DDMProtocol.MAX_BUYERS || existing.Contains(stats.ClassName)) return false;
   if (stats.Price < 0 || stats.Price > DDMProtocol.MAX_PRICE || stats.Score < 0 || stats.Score > 100 || stats.RecentBuy < 0 || stats.RecentBuy > 10000 || stats.RecentSell < 0 || stats.RecentSell > 10000) return false;
   existing.Insert(stats.ClassName, stats);
  }
  m_State.DemandStats.Clear();
  foreach (DDMProduct product: m_Config.Products) {
   product.Pricing = m_Config.Demand;
   if (product.BuyFloor() > product.BuyCeiling()) return false;
   product.Stats = existing.Get(product.ClassName);
   if (!product.Stats) {
    product.Stats = new DDMDemandStats();
    product.Stats.ClassName = product.ClassName;
   }
   if (product.Stats.Price > 0) product.Stats.Price = Math.Clamp(product.Stats.Price, product.BuyFloor(), product.BuyCeiling());
   m_State.DemandStats.Insert(product.Stats);
  }
  return true;
 }
 protected void Decay(DDMDemandStats stats, int now) {
  int window = m_Config.Demand.WindowMinutes;
  if (stats.Window <= 0) stats.Window = now;
  int periods = (now - stats.Window) / window;
  if (periods > 0) {
   stats.Window += periods * window;
   for (int i = 0; i < Math.Min(14, periods); i++) {
    stats.RecentBuy /= 2;
    stats.RecentSell /= 2;
   }
  }
  for (int b = stats.Buyers.Count() - 1; b >= 0; b--) {
   if (!stats.Buyers[b] || now - stats.Buyers[b].Seen >= window) stats.Buyers.RemoveOrdered(b);
  }
 }
 protected void ObserveTrade(DDMProduct product, string accountId, bool purchase) {
  if (!m_Config.DynamicDemand) return;
  DDMDemandStats stats = product.Stats;
  int now = DDMPrice.UtcMinute();
  Decay(stats, now);
  if (product.Stock * 4 <= product.Capacity) {
   if (stats.ShortageSince <= 0) stats.ShortageSince = now;
  } else stats.ShortageSince = 0;
  if (!purchase) {
   stats.RecentSell = Math.Min(10000, stats.RecentSell + 1);
   if (stats.Sales < 2000000000) stats.Sales++;
   stats.LastSell = now;
   return;
  }
  stats.RecentBuy = Math.Min(10000, stats.RecentBuy + 1);
  if (stats.Purchases < 2000000000) stats.Purchases++;
  stats.LastBuy = now;
  foreach (DDMDemandBuyer buyer: stats.Buyers) {
   if (buyer.Id == accountId) { buyer.Seen = now; return; }
  }
  if (stats.Buyers.Count() >= DDMProtocol.MAX_BUYERS) return;
  DDMDemandBuyer fresh = new DDMDemandBuyer();
  fresh.Id = accountId; fresh.Seen = now; stats.Buyers.Insert(fresh);
 }
 protected bool RefreshDemand() {
  if (!m_Config.DynamicDemand) return false;
  bool changed = false;
  int now = DDMPrice.UtcMinute();
  DDMDemandConfig cfg = m_Config.Demand;
  foreach (DDMProduct product: m_Config.Products) {
   DDMDemandStats stats = product.Stats;
   if (stats.Price > 0 && now - stats.PriceTime < cfg.PriceInterval) continue;
   Decay(stats, now);
   int scarcity = 100 - product.Stock * 100 / product.Capacity;
   int activity = Math.Clamp(50 + (stats.RecentBuy - stats.RecentSell) * 50 / product.Capacity, 0, 100);
   int diversity = Math.Min(100, stats.Buyers.Count() * 20);
   if (product.Stock * 4 <= product.Capacity && stats.ShortageSince <= 0) stats.ShortageSince = now;
   int shortage = 0;
   if (stats.ShortageSince > 0) shortage = Math.Clamp((now - stats.ShortageSince) * 100 / cfg.WindowMinutes, 0, 100);
   int previousScore = stats.Score;
   stats.Score = (scarcity * cfg.StockWeight + activity * cfg.TurnoverWeight + diversity * cfg.BuyerWeight + shortage * cfg.ShortageWeight) / 100;
   int target = DDMPrice.At(product.BaseBuy, product.Stock, product.Capacity) + product.BaseBuy * (stats.Score - 50) * cfg.ScorePriceImpact / 10000;
   target = Math.Clamp(target, product.BuyFloor(), product.BuyCeiling());
   if (stats.Price > 0) {
    int step = Math.Max(1, stats.Price * cfg.MaxStepPercent / 100);
    target = Math.Clamp(target, stats.Price - step, stats.Price + step);
   }
   if (stats.Price != target || stats.Score != previousScore) changed = true;
   if (previousScore < 85 && stats.Score >= 85) AddNews("Critical demand: " + product.Label);
   if (previousScore >= 20 && stats.Score < 20) AddNews("Oversupply: " + product.Label);
   stats.Price = target;
   stats.PriceTime = now;
  }
  return changed;
 }
 protected bool RecordHistory(bool save = true) {
  if (!m_Config.MarketIntelligence || !m_State) return false;
  bool changed = false;
  int now = DDMPrice.UtcMinute();
  foreach (DDMProduct product: m_Config.Products) {
   int points = product.PriceHistory.Count();
   if (points > 0 && now >= product.PriceHistory[points - 1].Time && now - product.PriceHistory[points - 1].Time < m_Config.HistoryIntervalMinutes) continue;
   DDMPricePoint point = new DDMPricePoint();
   point.ClassName = product.ClassName;
   point.Price = product.BuyPrice();
   point.Time = now;
   product.PriceHistory.Insert(point);
   if (product.PriceHistory.Count() > DDMProtocol.MAX_HISTORY) product.PriceHistory.RemoveOrdered(0);
   changed = true;
  }
  if (!changed) return false;
  m_State.History.Clear();
  foreach (DDMProduct historicProduct: m_Config.Products) {
   foreach (DDMPricePoint historicPoint: historicProduct.PriceHistory) m_State.History.Insert(historicPoint);
  }
  if (save && !Save(false)) m_Ready = false;
  return true;
 }
 protected bool EnsureCommunityOrder() {
  if (!m_Config.CommunityOrders) return false;
  int now = DDMPrice.UtcMinute();
  int active = 0;
  bool changed = false;
  foreach (DDMOrder existing: m_State.Orders) {
   if (!existing || existing.Complete || existing.Expired) continue;
   if (existing.Deadline <= now || !FindProduct(existing.ClassName)) { existing.Expired = true; changed = true; }
   else active++;
  }
  while (m_State.Orders.Count() >= 48) {
   DDMOrder old = m_State.Orders[0];
   if (old && !old.Complete && !old.Expired) break;
   if (old) {
    for (int i = m_State.Contributions.Count() - 1; i >= 0; i--) {
     DDMContribution share = m_State.Contributions[i];
     if (!share || share.OrderId == old.Id) m_State.Contributions.RemoveOrdered(i);
    }
   }
   m_State.Orders.RemoveOrdered(0);
   changed = true;
  }
  if (active >= m_Config.OrderMaxActive || m_State.Orders.Count() >= 48) return changed;
  if (active > 0 && m_State.Orders.Count() > 0) {
   DDMOrder last = m_State.Orders[m_State.Orders.Count() - 1];
   if (last && now - last.Created < m_Config.OrderIntervalMinutes) return changed;
  }
  DDMProduct chosen = null;
  int bestScore = -1;
  foreach (DDMProduct product: m_Config.Products) {
   if (product.Stock >= product.Capacity || IsProtected(product.ClassName) || ActiveOrder(product.ClassName)) continue;
   int score = product.DemandScore();
   if (score < m_Config.OrderMinDemand || score <= bestScore) continue;
   chosen = product;
   bestScore = score;
  }
  if (!chosen) return changed;
  DDMOrder order = new DDMOrder();
  order.Id = "DDM-" + m_State.Revision.ToString() + "-" + now.ToString();
  order.ClassName = chosen.ClassName;
  order.Target = Math.Min(m_Config.OrderTarget, chosen.Capacity - chosen.Stock);
  order.ContributionLimit = Math.Min(order.Target, m_Config.OrderMaxContribution);
  order.Reward = Math.Min(m_Config.OrderRewardPerItem, RewardCeiling(chosen));
  order.Reward = Math.Min(order.Reward, m_Config.OrderBudget / order.Target);
  if (order.Reward < 1) return changed;
  order.Created = now;
  order.Deadline = now + m_Config.OrderLifetimeMinutes;
  m_State.Orders.Insert(order);
  AddNews("Supply order opened: " + chosen.Label);
  Print("[DDM] ORDER CREATED " + order.Id + " " + order.ClassName);
  return true;
 }
 protected void EconomyTick() {
  if (!m_Ready || !GetGame().IsServer() || m_State.Pending != "") return;
  bool changed = RefreshDemand();
  if (RecordHistory(false)) changed = true; if (EnsureCommunityOrder()) changed = true;
  if (changed) { m_State.Revision++; if (!Save()) m_Ready = false; }
 }

};
