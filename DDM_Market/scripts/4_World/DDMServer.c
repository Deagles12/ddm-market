class DDMServer {
 static const string DIR = "$profile:DDM_Market";
 static const string CONFIG = "$profile:DDM_Market/Config.json";
 static const string STATE = "$profile:DDM_Market/Ledger.json";
 static const string JOURNAL = "$profile:DDM_Market/Pending.json";
 static const string BACKUP = "$profile:DDM_Market/Ledger.previous.json";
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
  string error;
  m_Config = new DDMConfig();
  if (!FileExist(CONFIG)) {
   m_Config.Defaults();
   if (!JsonFileLoader<DDMConfig>.SaveFile(CONFIG, m_Config, error)) { Print("[DDM] " + error); return; }
  } else if (!JsonFileLoader<DDMConfig>.LoadFile(CONFIG, m_Config, error)) { Print("[DDM] " + error); return; }
  if (m_Config && (m_Config.Version == 1 || m_Config.Version == 2 || m_Config.Version == 3 || m_Config.Version == 4)) { m_Config.Version = 5; if (!m_Config.ProtectedClasses) m_Config.ProtectedClasses = new array<string>(); Print("[DDM] Legacy config accepted in memory; see migration guide"); }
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
  if (m_State.Version == 1) { if (!m_State.History) m_State.History = new array<ref DDMPricePoint>(); if (!m_State.Orders) m_State.Orders = new array<ref DDMOrder>(); if (!m_State.Contributions) m_State.Contributions = new array<ref DDMContribution>(); m_State.Version = 2; if (!Save(false)) return; }
  if (!m_State.History) m_State.History = new array<ref DDMPricePoint>(); if (!m_State.Orders) m_State.Orders = new array<ref DDMOrder>(); if (!m_State.Contributions) m_State.Contributions = new array<ref DDMContribution>();
  m_Products.Clear(); m_Stocks.Clear(); m_Accounts.Clear(); m_SearchKeys.Clear();
  foreach (DDMStock st: m_State.Stocks) m_Stocks.Insert(st.ClassName, st);
  foreach (DDMAccount ac: m_State.Accounts) m_Accounts.Insert(ac.Id, ac);
  foreach (DDMProduct p: m_Config.Products) {
   m_Products.Insert(p.ClassName, p);
   p.Stock = FindStock(p.ClassName).Count;
   p.Slots = 1;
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
  if (!SpawnTerminals()) return;
  m_Ready = true;
  EconomyTick();
  if (!m_Ready) return;
  GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(EconomyTick, 60000, true);
  Print("[DDM] Ready");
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
  if (!m_Config || m_Config.Version != 5 || !m_Config.Products) return false;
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
  ref array<string> seen = new array<string>();
  foreach (DDMProduct p: m_Config.Products) {
   if (!p || p.ClassName == "" || p.ClassName.Length() > 80 || p.Label == "" || p.Label.Length() > 80 || p.Category == "" || p.Category.Length() > 40) return false;
   string normalizedClass = p.ClassName; normalizedClass.ToLower();
   if (seen.Find(normalizedClass) != -1) return false;
   seen.Insert(normalizedClass);
   if (!GetGame().ConfigIsExisting("CfgVehicles " + p.ClassName)) return false;
   if (!GetGame().IsKindOf(p.ClassName, "Inventory_Base")) return false;
   if (GetGame().ConfigGetInt("CfgVehicles " + p.ClassName + " scope") != 2) return false;
   if (GetGame().ConfigGetFloat("CfgVehicles " + p.ClassName + " varQuantityMax") > 0) return false;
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
  if (!m_State || (m_State.Version != 1 && m_State.Version != 2) || m_State.Revision < 1 || m_State.Revision >= 2000000000 || m_State.Pending != "" || !m_State.Accounts || !m_State.Stocks) return false;
  if (m_State.Stocks.Count() != m_Config.Products.Count() || !m_State.History || !m_State.Orders || !m_State.Contributions || m_State.History.Count() > DDMProtocol.MAX_PRODUCTS * DDMProtocol.MAX_HISTORY || m_State.Orders.Count() > 1000 || m_State.Contributions.Count() > 10000) return false;
  ref array<string> ids = new array<string>();
  foreach (DDMAccount a: m_State.Accounts) {
   if (!a || a.Id == "" || a.Balance < 0 || a.Balance > DDMProtocol.MAX_MONEY || ids.Find(a.Id) != -1) return false;
   ids.Insert(a.Id);
  }
  foreach (DDMProduct p: m_Config.Products) {
   DDMStock s = null;
   foreach (DDMStock candidate: m_State.Stocks) { if (candidate && candidate.ClassName == p.ClassName) { s = candidate; break; } }
   if (!s || s.Count < 0 || s.Count > p.Capacity) return false;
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
  if (z.Categories.Count() == 0) return true;
  string category = product.Category; category.ToLower();
  foreach (string allowed: z.Categories) { allowed.ToLower(); if (category == allowed) return true; }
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
   int price = DDMPrice.At(p.BaseBuy, p.Stock - count, p.Capacity);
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
  if (m_Config.CommunityOrders) ContributeOrder(m_SaleProduct.ClassName, m_SaleAccount.Id, 1, false);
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
  DDMOrder activeOrder = null;
  if (player.DDMQuoteToken > 0 && m_Config.CommunityOrders) activeOrder = ActiveOrder();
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
    int score = ProductSortScore(product, player.DDMSort, activeOrder);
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
  rpc.Write(activeOrder != null); if (activeOrder) { rpc.Write(activeOrder.ClassName); rpc.Write(activeOrder.Target); rpc.Write(activeOrder.Progress); rpc.Write(activeOrder.Reward); }
  rpc.Write(count);
  for (int i = 0; i < count; i++) {
   DDMProduct p = matches[ordering[page * DDMProtocol.MAX_ROWS + i] % DDMProtocol.MAX_PRODUCTS];
   rpc.Write(p.ClassName); rpc.Write(p.Label); rpc.Write(p.Category);
   int demand = ProductDemand(p, activeOrder);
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
   int price = DDMPrice.At(product.BaseBuy, nextStock, product.Capacity) * 60 / 100;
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
  }
  m_BulkAccount.Balance += paid;
  if (m_Config.CommunityOrders) {
   foreach (string soldClass: m_BulkClasses) ContributeOrder(soldClass, m_BulkAccount.Id, 1, false);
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
 protected int ProductDemand(DDMProduct product, DDMOrder order) {
  if (order && order.ClassName == product.ClassName) return 100 + order.Target - order.Progress;
  if (m_Config.MarketIntelligence || m_Config.SmartInventory) return 100 - product.Stock * 100 / product.Capacity;
  return 0;
 }
 protected int ProductSortScore(DDMProduct product, int sort, DDMOrder order) {
  if (sort == 1) return 10100 - ProductDemand(product, order);
  if (sort == 2) {
   if (product.Stock >= product.Capacity) return 750000;
   return 750000 - product.SellPrice() * 10 / product.Slots;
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
 protected DDMOrder ActiveOrder() {
  for (int i = m_State.Orders.Count() - 1; i >= 0; i--) {
   DDMOrder order = m_State.Orders[i];
   if (order && !order.Complete) return order;
  }
  return null;
 }
 protected void ContributeOrder(string cls, string playerId, int count, bool save = true) {
  DDMOrder order = ActiveOrder(); if (!order || order.ClassName != cls || count < 1) return;
  int accepted = count; if (accepted > order.Target - order.Progress) accepted = order.Target - order.Progress; if (accepted <= 0) return;
  DDMContribution contribution = null; foreach (DDMContribution existing: m_State.Contributions) if (existing.OrderId == order.Id && existing.PlayerId == playerId) { contribution = existing; break; }
  if (!contribution) { contribution = new DDMContribution(); contribution.OrderId = order.Id; contribution.PlayerId = playerId; m_State.Contributions.Insert(contribution); }
  contribution.Count += accepted; order.Progress += accepted;
  int reward = accepted * order.Reward; DDMAccount contributor = m_Accounts.Get(playerId); if (contributor && reward > 0) { if (contributor.Balance > DDMProtocol.MAX_MONEY - reward) reward = DDMProtocol.MAX_MONEY - contributor.Balance; if (reward > 0) contributor.Balance += reward; }
  if (order.Progress >= order.Target) { order.Progress = order.Target; order.Complete = true; }
  if (save) { m_State.Revision++; if (!Save(false)) { m_Ready = false; return; } }
  Print("[DDM] ORDER CONTRIBUTION " + order.Id + " " + playerId + " " + accepted.ToString());
 }
 protected bool RecordHistory(bool save = true) {
  if (!m_Config.MarketIntelligence || !m_State) return false;
  bool changed = false;
  int year, month, day, hour, minute;
  GetGame().GetWorld().GetDate(year, month, day, hour, minute);
  int now = (((year * 12 + month) * 31 + day) * 24 + hour) * 60 + minute;
  foreach (DDMProduct product: m_Config.Products) {
   int points = product.PriceHistory.Count();
   if (points > 0 && now - product.PriceHistory[points - 1].Time < m_Config.HistoryIntervalMinutes) continue;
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
 protected bool EnsureCommunityOrder(bool save = true) {
  if (!m_Config.CommunityOrders || ActiveOrder()) return false;
  if (m_State.Orders.Count() > 0) { DDMOrder previous = m_State.Orders[m_State.Orders.Count() - 1]; int year2, month2, day2, hour2, minute2; GetGame().GetWorld().GetDate(year2, month2, day2, hour2, minute2); int now2 = (((year2 * 12 + month2) * 31 + day2) * 24 + hour2) * 60 + minute2; if (!previous.Complete || now2 - previous.Created < m_Config.OrderIntervalMinutes) return false; }
  DDMProduct chosen = null; int bestDeficit = 0;
  foreach (DDMProduct product: m_Config.Products) { int deficit = product.Capacity - product.Stock; if (deficit > bestDeficit && !IsProtected(product.ClassName)) { bestDeficit = deficit; chosen = product; } }
  if (!chosen) return false;
  DDMOrder order = new DDMOrder(); order.Id = m_State.Revision.ToString() + "-" + GetGame().GetTime().ToString(); order.ClassName = chosen.ClassName; order.Target = Math.Min(m_Config.OrderTarget, bestDeficit); order.Reward = Math.Min(m_Config.OrderRewardPerItem, DDMPrice.At(chosen.BaseBuy, chosen.Capacity, chosen.Capacity) * 39 / 100); int year3, month3, day3, hour3, minute3; GetGame().GetWorld().GetDate(year3, month3, day3, hour3, minute3); order.Created = (((year3 * 12 + month3) * 31 + day3) * 24 + hour3) * 60 + minute3; m_State.Orders.Insert(order);
  if (save && !Save(false)) m_Ready = false;
  Print("[DDM] ORDER CREATED " + order.Id + " " + order.ClassName); return true;
 }
 protected void EconomyTick() {
  if (!m_Ready || !GetGame().IsServer() || m_State.Pending != "") return;
  bool changed = RecordHistory(false); if (EnsureCommunityOrder(false)) changed = true;
  if (changed && !Save(false)) m_Ready = false;
 }

};
