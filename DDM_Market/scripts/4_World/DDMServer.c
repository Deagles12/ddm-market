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
 static DDMServer Get() {
  if (!s_Instance) s_Instance = new DDMServer();
  return s_Instance;
 }
 void Init() {
  m_Ready = false;
  MakeDirectory(DIR);
  string error;
  m_Config = new DDMConfig();
  if (!FileExist(CONFIG)) {
   m_Config.Defaults();
   if (!JsonFileLoader<DDMConfig>.SaveFile(CONFIG, m_Config, error)) { Print("[DDM] " + error); return; }
  } else if (!JsonFileLoader<DDMConfig>.LoadFile(CONFIG, m_Config, error)) { Print("[DDM] " + error); return; }
  if (m_Config && (m_Config.Version == 1 || m_Config.Version == 2 || m_Config.Version == 3)) { m_Config.Version = 4; Print("[DDM] Legacy config accepted in memory; see migration guide"); }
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
  m_Products.Clear(); m_Stocks.Clear(); m_Accounts.Clear(); m_SearchKeys.Clear();
  foreach (DDMStock st: m_State.Stocks) m_Stocks.Insert(st.ClassName, st);
  foreach (DDMAccount ac: m_State.Accounts) m_Accounts.Insert(ac.Id, ac);
  foreach (DDMProduct p: m_Config.Products) { m_Products.Insert(p.ClassName, p); p.Stock = FindStock(p.ClassName).Count; string key = p.Label + " " + p.ClassName + " " + p.Category; key.ToLower(); m_SearchKeys.Insert(p.ClassName, key); }
  if (!SpawnTerminals()) return;
  m_Ready = true;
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
  if (!m_Config || m_Config.Version != 4 || !m_Config.Products) return false;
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
  if (!m_State || m_State.Version != 1 || m_State.Revision < 1 || m_State.Revision >= 2000000000 || m_State.Pending != "" || !m_State.Accounts || !m_State.Stocks) return false;
  if (m_State.Stocks.Count() != m_Config.Products.Count()) return false;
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
 void Handle(PlayerBase player, PlayerIdentity sender, int op, int token, string cls, int page, string filter, array<string> cart) {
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
  if (op != DDMProtocol.REFRESH && op != DDMProtocol.BUY && op != DDMProtocol.SELL && op != DDMProtocol.CART) return;
  DDMAccount a = Account(sender.GetId());
  if (!a) { Reply(player, null, "Storage error."); return; }
  if (op == DDMProtocol.REFRESH) { player.DDMPage = page; player.DDMFilter = filter; player.DDMFilter.ToLower(); Reply(player, a, "Select a product. Sell pristine empty item from hands."); return; }
  if (op != DDMProtocol.BUY && op != DDMProtocol.SELL && op != DDMProtocol.CART) return;
  if (token <= 0 || token != player.DDMQuoteToken || player.DDMQuoteZone != zone || player.DDMQuoteRevision != m_State.Revision || now - player.DDMQuoteTime > 30000) {
   Reply(player, a, "Quote expired or stock changed. Review new prices."); return;
  }
  if (op == DDMProtocol.CART) {
   player.DDMQuoteToken = 0;
   BuyCart(player, a, zone, cart); return;
  }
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
  Reply(player, a, string.Format("Purchased %1/%2 items for %3 credits. Undelivered items not charged.", delivered, cart.Count(), spent));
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
  if (Finish()) { if (player) Reply(player, m_SaleAccount, "Sold " + m_SaleProduct.Label); }
  else { if (player) Reply(player, null, "Storage error; contact admin."); }
  m_SalePlayer = null; m_SaleAccount = null; m_SaleProduct = null;
 }
 protected void Reply(PlayerBase player, DDMAccount a, string status) {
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
  player.DDMQuotedClasses.Clear();
  if (player.DDMQuoteToken > 0) {
   balance = a.Balance;
   foreach (DDMProduct product: m_Config.Products) {
    string search = m_SearchKeys.Get(product.ClassName);
    if (AllowsProduct(zone, product) && (player.DDMFilter == "" || search.IndexOf(player.DDMFilter) != -1)) matches.Insert(product);
   }
   total = matches.Count(); page = player.DDMPage;
   int lastPage = 0;
   if (total > 0) lastPage = (total - 1) / DDMProtocol.MAX_ROWS;
   if (page > lastPage) page = lastPage;
   if (page < 0) page = 0;
   player.DDMPage = page;
  }
  int count = total - page * DDMProtocol.MAX_ROWS;
  if (count > DDMProtocol.MAX_ROWS) count = DDMProtocol.MAX_ROWS;
  rpc.Write(page); rpc.Write(total); rpc.Write(balance); rpc.Write(status); rpc.Write(count);
  for (int i = 0; i < count; i++) {
   DDMProduct p = matches[page * DDMProtocol.MAX_ROWS + i];
   player.DDMQuotedClasses.Insert(p.ClassName);
   rpc.Write(p.ClassName); rpc.Write(p.Label); rpc.Write(p.Category); rpc.Write(p.BuyPrice()); rpc.Write(p.SellPrice()); rpc.Write(p.Stock); rpc.Write(p.Capacity); rpc.Write(p.BaseBuy);
  }
  rpc.Send(player, DDMProtocol.SNAPSHOT, true, player.GetIdentity());
 }
};
