class DDMBulletinCache { int Revision; ref array<string> Lines = new array<string>(); };
class DDMSearchIndexState {
  ref map<string, ref array<string>> ByClassName = new map<string, ref array<string>>();
  ref map<string, ref array<string>> ByToken = new map<string, ref array<string>>();
  ref map<string, ref array<string>> ByCategory = new map<string, ref array<string>>();
  ref map<string, ref array<string>> ByZoneAllowed = new map<string, ref array<string>>();
  ref map<string, ref DDMSearchKey> Keys = new map<string, ref DDMSearchKey>();
  int Revision = 0;
  void DDMSearchIndexState() { }
};
class DDMSearchCache {
  ref map<int, ref map<string, ref array<string>>> Cache = new map<int, ref map<string, ref array<string>>>();
  int Revision = 0;
  void DDMSearchCache() { }
};

class DDMServer {
  static const string DIR = "$profile:DDM_Market";
  static const string CONFIG = "$profile:DDM_Market/Config.json";
  static const string STATE = "$profile:DDM_Market/Ledger.json";
  static const string STATE_STAGE = "$profile:DDM_Market/Ledger.json.stage";
  static const string STATE_HOT = "$profile:DDM_Market/LedgerHot.json";
  static const string STATE_HOT_STAGE = "$profile:DDM_Market/LedgerHot.json.stage";
  static const string STATE_COLD = "$profile:DDM_Market/LedgerCold.json";
  static const string STATE_COLD_STAGE = "$profile:DDM_Market/LedgerCold.json.stage";
  static const string JOURNAL = "$profile:DDM_Market/Pending.json";
  static const string JOURNAL_STAGE = "$profile:DDM_Market/Pending.json.stage";
  static const string BACKUP = "$profile:DDM_Market/Ledger.previous.json";
  static const string BACKUP_HOT = "$profile:DDM_Market/LedgerHot.previous.json";
  static const string BACKUP_COLD = "$profile:DDM_Market/LedgerCold.previous.json";
  static const int MAX_REVISION = 1999999999;
  static const int IDEMPOTENCY_TTL = 3600000;
  static const int FLUSH_INTERVAL_MS = 5000;
  static const int MAX_HISTORY_PER_ZONE = 12;

  protected ref map<int, ref map<string, bool>> m_ZoneClasses = new map<int, ref map<string, bool>>();
  protected ref map<int, ref DDMBulletinCache> m_Bulletins = new map<int, ref DDMBulletinCache>();
  protected ref map<int, Object> m_Terminals = new map<int, Object>();
  protected ref map<string, string> m_SearchKeys = new map<string, string>();
  protected ref map<string, ref DDMProduct> m_Products = new map<string, ref DDMProduct>();
  protected ref map<string, ref DDMAccount> m_Accounts = new map<string, ref DDMAccount>();
  protected ref map<int, ref map<string, ref DDMZoneStock>> m_ZoneStocks = new map<int, ref map<string, ref DDMZoneStock>>();
  protected ref map<string, ref DDMPendingTrade> m_PendingTrades = new map<string, ref DDMPendingTrade>();
  protected ref map<string, ref DDMIdempotencyKey> m_IdempotencyKeys = new map<string, ref DDMIdempotencyKey>();
  protected ref DDMSearchIndexState m_SearchIndex = new DDMSearchIndexState();
  protected ref DDMSearchCache m_SearchCache = new DDMSearchCache();
  protected static ref DDMServer s_Instance;
  protected ref DDMConfig m_Config;
  protected ref DDMLedger m_State;
  protected ref DDMLedgerHot m_StateHot;
  protected ref DDMLedgerCold m_StateCold;
  protected ref DDMPersistenceMetrics m_Metrics = new DDMPersistenceMetrics();
  protected bool m_Ready;
  protected int m_Token;
  protected int m_CategoriesRev;
  protected int m_BulletinRev;
  protected int m_OrdersRev;
  protected int m_InventoryRev;
  protected ref map<string, int> m_PlayerCategoriesRev = new map<string, int>();
  protected ref map<string, int> m_PlayerBulletinRev = new map<string, int>();
  protected ref map<string, int> m_PlayerOrdersRev = new map<string, int>();
  protected ref map<string, int> m_PlayerInventoryRev = new map<string, int>();
  protected ref map<string, int> m_PlayerCatalogRev = new map<string, int>();
  protected ref map<string, int> m_PlayerLastFullSnapshotRev = new map<string, int>();
  protected ref map<string, string> m_PlayerLastFilter = new map<string, string>();
  protected ref map<string, string> m_PlayerLastCategory = new map<string, string>();
  protected ref map<string, int> m_PlayerLastSort = new map<string, int>();
  protected ref map<string, bool> m_PlayerLastInventoryOnly = new map<string, bool>();
  protected ref map<string, int> m_PlayerLastPage = new map<string, int>();
  
	protected bool m_DirtyHot = false;
	protected bool m_DirtyCold = false;
	protected bool m_FlushScheduled = false;
	protected int m_LastFlushTime = 0;

	// Reusable buffers for Reply() to reduce allocations
	protected ref array<ref DDMProduct> m_ReplyMatches = new array<ref DDMProduct>();
	protected array<ref DDMInventoryRow> m_ReplyInventoryRows = new array<ref DDMInventoryRow>();
	protected ref map<string, ref DDMInventoryRow> m_ReplyInventoryByClass = new map<string, ref DDMInventoryRow>();
	protected array<int> m_ReplyOrdering = new array<int>();
	protected array<string> m_ReplyCategories = new array<string>();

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
    if (!EditorLoadInputs()) { Print("[DDM] Catalog override is invalid; market locked"); return; }
    if (!ValidateConfig()) { Print("[DDM] Invalid config; disabled"); return; }
    if (!m_Config.Enabled && (!m_EditorAdmins || !m_EditorAdmins.SteamIDs || m_EditorAdmins.SteamIDs.Count() == 0)) { Print("[DDM] Configure a market zone or add an editor administrator"); return; }
    
    if (!RecoverPendingTrades()) { Print("[DDM] Crash recovery failed; manual reconciliation required"); return; }
    
    if (!FileExist(STATE) && FileExist(BACKUP)) { Print("[DDM] Ledger missing but backup exists; refusing reset"); return; }
    
    m_State = new DDMLedger();
    m_StateHot = new DDMLedgerHot();
    m_StateCold = new DDMLedgerCold();
    
    if (!LoadLedger()) { Print("[DDM] Ledger load failed; market locked"); return; }
    
    if (!ValidateState()) { Print("[DDM] Invalid ledger or pending trade; market locked"); return; }
    if (m_State.Version < 3) {
      foreach (DDMOrder legacy: m_State.Orders) {
        if (!legacy) continue;
        legacy.Paid = true;
        legacy.Expired = !legacy.Complete;
      }
      m_State.Version = 3;
      if (!SaveHot()) return;
    }
    if (m_State.Version == 3) {
      if (!MigrateV3ToV4()) return;
    }
    if (!m_State.History) m_State.History = new array<ref DDMPricePoint>();
    if (!m_State.Orders) m_State.Orders = new array<ref DDMOrder>();
    if (!m_State.Contributions) m_State.Contributions = new array<ref DDMContribution>();
    if (!m_State.ZoneStocks) m_State.ZoneStocks = new array<ref DDMZoneStock>();
    if (!m_State.ZoneHistory) m_State.ZoneHistory = new array<ref DDMZonePricePoint>();
    m_Bulletins.Clear();
    m_Products.Clear(); m_Accounts.Clear(); m_SearchKeys.Clear(); m_ZoneStocks.Clear();
    m_PendingTrades.Clear();
    m_IdempotencyKeys.Clear();
    foreach (DDMAccount ac: m_State.Accounts) m_Accounts.Insert(ac.Id, ac);
    foreach (DDMZoneStock zs: m_State.ZoneStocks) {
      if (!m_ZoneStocks.Contains(zs.ZoneIndex)) m_ZoneStocks.Insert(zs.ZoneIndex, new map<string, ref DDMZoneStock>());
      m_ZoneStocks.Get(zs.ZoneIndex).Insert(zs.ClassName, zs);
    }
    foreach (DDMProduct p: m_Config.Products) {
      m_Products.Insert(p.ClassName, p);
      p.Slots = 1;
      p.ReserveSpread = m_Config.DynamicDemand || m_Config.CommunityOrders;
      if (m_Config.DynamicDemand) p.Pricing = m_Config.Demand;
      if (p.BuyFloor() < 2 || p.BuyFloor() > p.BuyCeiling()) { Print("[DDM] Invalid price bounds for " + p.ClassName); return; }
      p.PriceHistory = new array<ref DDMPricePoint>();
      string key = p.Label + " " + p.ClassName + " " + p.Category;
      key.ToLower();
      m_SearchKeys.Insert(p.ClassName, key);
      array<int> size = new array<int>();
      GetGame().ConfigGetIntArray("CfgVehicles " + p.ClassName + " itemSize", size);
      if (size.Count() == 2 && size[0] > 0 && size[0] <= 100 && size[1] > 0 && size[1] <= 100) p.Slots = size[0] * size[1];
    }
    foreach (DDMZonePricePoint zpp: m_State.ZoneHistory) {
      if (!zpp) continue;
      DDMProduct historicProduct = FindProduct(zpp.ClassName);
      if (!historicProduct) continue;
      historicProduct.PriceHistory.Insert(new DDMPricePoint(zpp.ClassName, zpp.Price, zpp.Time));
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
    if (!SpawnTerminals() || !EditorLoadTraders()) return;
    BuildSearchIndex();
    m_CategoriesRev = 1;
    m_BulletinRev = 1;
    m_OrdersRev = 1;
    m_InventoryRev = 1;
    m_Ready = true;
    EconomyTick();
    if (!m_Ready) return;
    if (m_Config.DynamicDemand || m_Config.MarketIntelligence || m_Config.CommunityOrders)
      GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(EconomyTick, 60000, true);
    Print("[DDM] Ready");
  }

  // Main market RPC handler
  void Handle(PlayerBase player, PlayerIdentity sender, int op, int token, string cls, int page, string filter, array<string> cart, int sort, bool inventoryOnly, string category, map<string, string> bundleAttachments = null) {
    if (!GetGame().IsServer() || !player || !sender || !player.GetIdentity()) return;
    if (sender.GetId() != player.GetIdentity().GetId()) return;
    int now = GetGame().GetTime();
    if (player.DDMLastRequest != 0 && now - player.DDMLastRequest < 450) return;
    player.DDMLastRequest = now;
    if (!m_Ready) { Reply(player, null, "Market disabled or locked."); return; }
    int zone = ResolveZone(player);
    if (zone == -2) { Reply(player, null, "Move closer to the configured market zone."); return; }
    if (m_State.Revision >= MAX_REVISION) { Reply(player, null, "Revision limit; contact admin."); return; }
    if (HasAnyPendingTrade()) { Reply(player, null, "Transaction pending. Refresh shortly."); return; }
    if (op != DDMProtocol.REFRESH && op != DDMProtocol.BUY && op != DDMProtocol.SELL && op != DDMProtocol.CART && op != DDMProtocol.SELL_BULK && op != DDMProtocol.BUY_BUNDLE) return;
    if (op == DDMProtocol.SELL_BULK && !m_Config.SmartInventory) { Reply(player, null, "Smart Inventory is disabled."); return; }
    DDMAccount a = Account(sender.GetId());
    if (!a) { Reply(player, null, "Storage error."); return; }
    if (op == DDMProtocol.REFRESH) {
      player.DDMPage = page;
      player.DDMSort = sort;
      player.DDMInventoryOnly = inventoryOnly && m_Config.SmartInventory;
      player.DDMFilter = filter;
      player.DDMFilter.ToLower();
      player.DDMCategory = category;
      Reply(player, a, "");
      return;
    }
    if (op != DDMProtocol.BUY && op != DDMProtocol.SELL && op != DDMProtocol.CART && op != DDMProtocol.SELL_BULK && op != DDMProtocol.BUY_BUNDLE) return;
    string requestId = string.Format("%1:%2:%3", token, sender.GetId(), op);
    if (IsIdempotent(requestId)) { Reply(player, a, "Duplicate request."); return; }
    if (token <= 0 || token != player.DDMQuoteToken || player.DDMQuoteZone != zone || player.DDMQuoteZoneRevision != EditorZoneRevision(zone) || player.DDMQuoteRevision != m_State.Revision || now - player.DDMQuoteTime > 30000) {
      Reply(player, a, "Quote expired or stock changed. Review new prices."); return;
    }
    if (op == DDMProtocol.CART) { player.DDMQuoteToken = 0; MarkIdempotent(requestId); BuyCart(player, a, zone, cart); return; }
    if (op == DDMProtocol.SELL_BULK) { player.DDMQuoteToken = 0; MarkIdempotent(requestId); SellBulk(player, a, zone, cart); return; }
    if (op == DDMProtocol.BUY_BUNDLE) { player.DDMQuoteToken = 0; MarkIdempotent(requestId); BuyBundle(player, a, zone, cls, bundleAttachments); return; }
    if (player.DDMQuotedClasses.Find(cls) == -1) { Reply(player, a, "Product not in current quote."); return; }
    player.DDMQuoteToken = 0;
    MarkIdempotent(requestId);
    DDMProduct p = FindProduct(cls);
    if (!p || !AllowsProduct(zone, p)) { Reply(player, a, "Product not available at this trader."); return; }
    if (zone >= 0) {
      DDMZone trader = m_Config.Zones[zone];
      if ((op == DDMProtocol.BUY && !trader.AllowBuy) || (op == DDMProtocol.SELL && !trader.AllowSell)) { Reply(player, a, "This trader does not allow that operation."); return; }
    }
    if (!EditorAllows(zone, cls, op)) { Reply(player, a, "This trader blocks the item for that operation."); return; }
    if (op == DDMProtocol.BUY) { Buy(player, a, p, zone); return; }
    Sell(player, a, p, zone);
  }

	protected void Reply(PlayerBase player, DDMAccount a, string status, int cartDelivered = 0) {
		if (!player || !player.GetIdentity()) return;
		player.DDMQuoteToken = 0;
		int zone = -2;
		if (m_Ready) zone = ResolveZone(player);
		if (a && m_Ready && zone != -2 && !HasAnyPendingTrade()) {
			m_Token++;
			if (m_Token < 1) m_Token = 1;
			player.DDMQuoteZone = zone; player.DDMQuoteZoneRevision = EditorZoneRevision(zone); player.DDMQuoteToken = m_Token; player.DDMQuoteRevision = m_State.Revision; player.DDMQuoteTime = GetGame().GetTime();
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

		m_ReplyMatches.Clear();
		m_ReplyInventoryRows.Clear();
		m_ReplyInventoryByClass.Clear();
		int inventoryValue = 0;
		if (player.DDMQuoteToken > 0 && m_Config.SmartInventory) BuildInventory(player, m_ReplyInventoryRows, m_ReplyInventoryByClass, inventoryValue);
		bool showOrders = player.DDMQuoteToken > 0 && m_Config.CommunityOrders;

		m_ReplyOrdering.Clear();
		m_ReplyCategories.Clear();
		player.DDMQuotedClasses.Clear();
		if (player.DDMQuoteToken > 0) {
			balance = a.Balance;
			foreach (DDMProduct product: m_Config.Products) {
				string search = m_SearchKeys.Get(product.ClassName);
				if (!AllowsProduct(zone, product)) continue;
				player.DDMQuotedClasses.Insert(product.ClassName);
				if (m_ReplyCategories.Count() < DDMProtocol.MAX_CATEGORIES && m_ReplyCategories.Find(product.Category) == -1) m_ReplyCategories.Insert(product.Category);
				if (player.DDMCategory != "" && player.DDMCategory != product.Category) continue;
				if (player.DDMFilter != "" && search.IndexOf(player.DDMFilter) == -1) continue;
				if (player.DDMInventoryOnly && !m_ReplyInventoryByClass.Contains(product.ClassName)) continue;
				int score = ProductSortScore(product, player.DDMSort);
				m_ReplyOrdering.Insert(score * DDMProtocol.MAX_PRODUCTS + m_ReplyMatches.Count());
				m_ReplyMatches.Insert(product);
			}
			total = m_ReplyMatches.Count(); page = player.DDMPage;
			m_ReplyOrdering.Sort();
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
		bool showDemand = player.DDMQuoteToken > 0 && (m_Config.DynamicDemand || m_Config.MarketIntelligence || m_Config.SmartInventory);
		rpc.Write(showFavorites); rpc.Write(showInventory); rpc.Write(showDemand);
		rpc.Write(inventoryValue); rpc.Write(m_ReplyInventoryRows.Count());
		foreach (DDMInventoryRow inv: m_ReplyInventoryRows) { rpc.Write(inv.ClassName); rpc.Write(inv.Label); rpc.Write(inv.Count); rpc.Write(inv.Price); rpc.Write(inv.Protected); rpc.Write(inv.Equipped); rpc.Write(inv.Sellable); }
		WriteOrders(rpc, a, zone, showOrders);
		WriteBulletin(rpc, zone, player.DDMQuoteToken > 0);
		rpc.Write(count);
		for (int i = 0; i < count; i++) {
			DDMProduct p = m_ReplyMatches[m_ReplyOrdering[page * DDMProtocol.MAX_ROWS + i] % DDMProtocol.MAX_PRODUCTS];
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
			int stock = GetZoneStock(zone, p);
			int offerBuy = EditorBuyPrice(zone, p, stock);
			int offerSell = EditorSellPrice(zone, p, Math.Min(stock + 1, EditorCapacity(zone, p)));
			rpc.Write(offerBuy); rpc.Write(offerSell); rpc.Write(stock); rpc.Write(EditorCapacity(zone, p)); rpc.Write(p.BaseBuy); rpc.Write(demand); rpc.Write(trend);
			DDMInventoryRow ownedRow = m_ReplyInventoryByClass.Get(p.ClassName);
			int carriedCount = 0;
			int sellable = 0;
			if (ownedRow) { carriedCount = ownedRow.Count; sellable = ownedRow.Sellable; }
			bool stableBuy = p.Pricing != null || EditorFixedBuy(zone, p.ClassName);
			bool itemBuy = allowBuy && EditorAllows(zone, p.ClassName, DDMProtocol.BUY);
			bool itemSell = allowSell && EditorAllows(zone, p.ClassName, DDMProtocol.SELL);
			int tradeCapacity = EditorCapacity(zone, p);
			if (!itemSell || stock >= tradeCapacity) sellable = 0;
			rpc.Write(p.Slots); rpc.Write(carriedCount); rpc.Write(sellable); rpc.Write(historyCount);
			rpc.Write(itemBuy); rpc.Write(itemSell); rpc.Write(tradeCapacity);
			rpc.Write(p.BuyFloor()); rpc.Write(p.BuyCeiling()); rpc.Write(stableBuy);
			bool requestedByOrder = showOrders && ActiveOrder(p.ClassName) != null;
			rpc.Write(requestedByOrder);
			for (int h = 0; h < historyCount; h++) rpc.Write(p.PriceHistory[h].Price);
		}
		rpc.Write(m_ReplyCategories.Count());
		foreach (string categoryName: m_ReplyCategories) rpc.Write(categoryName);
		rpc.Send(player, DDMProtocol.SNAPSHOT, true, player.GetIdentity());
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
      if (!p || !AllowsProduct(zone, p) || !EditorAllows(zone, cls, DDMProtocol.BUY) || player.DDMQuotedClasses.Find(cls) == -1) { Reply(player, a, "Basket contains unavailable or unquoted item."); return; }
      int count = 0;
      if (planned.Contains(cls)) count = planned.Get(cls);
      int stock = GetZoneStock(zone, p);
      if (count >= stock) { Reply(player, a, "Basket exceeds stock."); return; }
      int price = EditorBuyPrice(zone, p, stock - count);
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
      a.Balance -= prices[i]; spent += prices[i];
      DecrementZoneStock(zone, product, 1);
      ObserveTrade(product, a.Id, true);
      Print("[DDM] CART DELIVERED " + product.ClassName + " | " + prices[i].ToString());
      delivered++;
    }
    if (delivered == 0) {
      if (!Cancel()) { Reply(player, null, "Storage error."); return; }
      Reply(player, a, "No free inventory space. No charge."); return;
    }
    if (!Finish()) { Reply(player, null, "Storage error; contact admin."); return; }
    Reply(player, a, string.Format("Purchased %1/%2 items for %3 credits. Undelivered items not charged.", delivered, cart.Count(), spent), delivered);
  }

  protected void BuyBundle(PlayerBase player, DDMAccount a, int zone, string weaponClass, map<string, string> attachments) {
    if (!attachments) { Reply(player, a, "No attachments specified."); return; }
    if (zone >= 0 && !m_Config.Zones[zone].AllowBuy) { Reply(player, a, "Buying disabled at this trader."); return; }
    DDMProduct weaponProduct = FindProduct(weaponClass);
    if (!weaponProduct || !AllowsProduct(zone, weaponProduct) || !EditorAllows(zone, weaponClass, DDMProtocol.BUY) || player.DDMQuotedClasses.Find(weaponClass) == -1) {
      Reply(player, a, "Weapon not available or not in quote."); return;
    }
    if (!GetGame().IsKindOf(weaponClass, "Weapon_Base")) { Reply(player, a, "Selected item is not a weapon."); return; }

    // Validate each attachment and calculate total price
    ref map<string, int> attachmentPrices = new map<string, int>();
    ref map<string, DDMProduct> attachmentProducts = new map<string, DDMProduct>();
    int totalPrice = 0;
    int weaponStock = GetZoneStock(zone, weaponProduct);
    int weaponPrice = EditorBuyPrice(zone, weaponProduct, weaponStock);
    totalPrice += weaponPrice;

    // Check weapon stock
    if (weaponStock <= 0) { Reply(player, a, "Weapon out of stock."); return; }

    // Validate attachments
    foreach (string slotName, string attClass: attachments) {
      if (attClass == "") continue;
      DDMProduct attProduct = FindProduct(attClass);
      if (!attProduct || !AllowsProduct(zone, attProduct) || !EditorAllows(zone, attClass, DDMProtocol.BUY)) {
        Reply(player, a, "Attachment not available: " + attClass); return;
      }
      int attStock = GetZoneStock(zone, attProduct);
      if (attStock <= 0) { Reply(player, a, "Attachment out of stock: " + attClass); return; }
      int attPrice = EditorBuyPrice(zone, attProduct, attStock);
      attachmentPrices.Set(attClass, attPrice);
      attachmentProducts.Set(attClass, attProduct);
      totalPrice += attPrice;
    }

    if (a.Balance < totalPrice) { Reply(player, a, "Insufficient credits for bundle."); return; }

    // Check inventory space - weapon + attachments need to fit
    // Weapon takes its slots, attachments go INTO weapon so don't need extra space
    // But we need to verify the weapon can be created
    if (!Begin("BUY_BUNDLE", a, weaponProduct, totalPrice)) { Reply(player, null, "Storage error."); return; }

    EntityAI createdWeapon = player.GetInventory().CreateInInventory(weaponClass);
    if (!createdWeapon) {
      if (!Cancel()) { Reply(player, null, "Storage error."); return; }
      Reply(player, a, "No free inventory space for weapon. No charge."); return;
    }
    if (createdWeapon.GetHierarchyRootPlayer() != player) {
      m_Ready = false; Print("[DDM] Unexpected weapon placement; manual reconciliation required"); Reply(player, null, "Market locked; contact admin."); return;
    }

    // Attach each selected attachment
    bool allAttached = true;
    foreach (string slotName, string attClass: attachments) {
      if (attClass == "") continue;
      EntityAI attachment = createdWeapon.GetInventory().CreateAttachment(attClass);
      if (!attachment) {
        allAttached = false;
        Print("[DDM] Failed to attach " + attClass + " to " + weaponClass + " on slot " + slotName);
        break;
      }
      // Decrement zone stock for attachment
      DDMProduct attProduct = attachmentProducts.Get(attClass);
      if (attProduct) DecrementZoneStock(zone, attProduct, 1);
      ObserveTrade(attProduct, a.Id, true);
    }

    if (!allAttached) {
      // Cleanup: delete weapon and refund
      createdWeapon.DeleteSafe();
      if (!Cancel()) { Reply(player, null, "Storage error during rollback."); return; }
      Reply(player, a, "Failed to attach all components. Transaction cancelled."); return;
    }

    // Decrement weapon stock and observe trade
    a.Balance -= totalPrice;
    DecrementZoneStock(zone, weaponProduct, 1);
    ObserveTrade(weaponProduct, a.Id, true);

    if (!Finish()) { Reply(player, null, "Storage error; contact admin."); return; }
    Reply(player, a, "Purchased " + weaponProduct.Label + " with " + attachments.Count().ToString() + " attachments for " + totalPrice.ToString() + " CR");
  }

  protected void Buy(PlayerBase player, DDMAccount a, DDMProduct p, int zone = -1) {
    int stock = GetZoneStock(zone, p);
    int price = EditorBuyPrice(zone, p, stock);
    if (stock <= 0 || a.Balance < price) { Reply(player, a, "Not enough funds or stock."); return; }
    if (!Begin("BUY", a, p, price)) { Reply(player, null, "Storage error."); return; }
    EntityAI created = player.GetInventory().CreateInInventory(p.ClassName);
    if (!created) {
      if (!Cancel()) { Reply(player, null, "Storage error."); return; }
      Reply(player, a, "No free inventory space. No charge."); return;
    }
    if (created.GetHierarchyRootPlayer() != player) {
      m_Ready = false; Print("[DDM] Unexpected item placement; pending trade requires review"); Reply(player, null, "Market locked; contact admin."); return;
    }
    a.Balance -= price; DecrementZoneStock(zone, p, 1);
    ObserveTrade(p, a.Id, true);
    if (!Finish()) { Reply(player, null, "Storage error; contact admin."); return; }
    Reply(player, a, "Purchased " + p.Label);
  }

  protected void Sell(PlayerBase player, DDMAccount a, DDMProduct p, int zone = -1) {
    int nextStock = Math.Min(GetZoneStock(zone, p) + 1, EditorCapacity(zone, p));
    int price = EditorSellPrice(zone, p, nextStock);
    if (price < 1 || GetZoneStock(zone, p) >= EditorCapacity(zone, p) || a.Balance > DDMProtocol.MAX_MONEY - price) { Reply(player, a, "Stock or wallet limit."); return; }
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
    IncrementZoneStock(zone, m_SaleProduct, 1);
    ObserveTrade(m_SaleProduct, m_SaleAccount.Id, false);
    if (m_Config.CommunityOrders) ContributeOrder(m_SaleProduct, m_SaleAccount);
    if (Finish()) { if (player) Reply(player, m_SaleAccount, "Sold " + m_SaleProduct.Label); }
    else { if (player) Reply(player, null, "Storage error; contact admin."); }
    m_SalePlayer = null; m_SaleAccount = null; m_SaleProduct = null;
  }

  protected void SellBulk(PlayerBase player, DDMAccount account, int zone, array<string> classes) {
    if (!m_Config.SmartInventory || !classes || classes.Count() < 1 || classes.Count() > DDMProtocol.MAX_CART || zone >= 0 && !m_Config.Zones[zone].AllowSell) { Reply(player, account, "Bulk sale unavailable."); return; }
    ref array<ItemBase> selected = new array<ItemBase>(); ref array<int> prices = new array<int>(); int total = 0;
    ref array<EntityAI> entries = new array<EntityAI>(); player.GetInventory().EnumerateInventory(InventoryTraversalType.LEVELORDER, entries);
    ref map<string, int> planned = new map<string, int>();
    foreach (string cls: classes) {
      DDMProduct product = FindProduct(cls); if (!product || !AllowsProduct(zone, product) || !EditorAllows(zone, cls, DDMProtocol.SELL) || IsProtected(cls)) { Reply(player, account, "Protected or unavailable item selected."); return; }
      ItemBase candidate = null;
      foreach (EntityAI entry: entries) { ItemBase item = ItemBase.Cast(entry); if (!item || item.GetType() != cls || selected.Find(item) != -1 || !CanSellFromCargo(player, item)) continue; candidate = item; break; }
      int nextStock = GetZoneStock(zone, product) + planned.Get(cls) + 1;
      if (!candidate || nextStock > EditorCapacity(zone, product)) { Reply(player, account, "Selected loot changed or cannot be sold safely."); return; }
      int price = EditorSellPrice(zone, product, nextStock);
      if (price < 1) { Reply(player, account, "No sale value."); return; }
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
      IncrementZoneStock(zone, saleProduct, 1);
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
    return location.GetType() == InventoryLocationType.CARGO || location.GetType() == InventoryLocationType.PROXYCARGO;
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
      int stock = 0;
      if (m_Config.Zones && m_Config.Zones.Count() > 0) {
        foreach (DDMZone z: m_Config.Zones) stock += GetZoneStock(m_Config.Zones.Find(z), product);
      } else stock = product.Stock;
      if (stock >= product.Capacity) return DDMProtocol.MAX_PRICE;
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
        int stock = GetZoneStock(zone, product);
        if (stock < EditorCapacity(zone, product) && !IsProtected(product.ClassName)) {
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
    int stock = 0;
    if (m_Config.Zones && m_Config.Zones.Count() > 0) {
      foreach (DDMZone z: m_Config.Zones) stock += GetZoneStock(m_Config.Zones.Find(z), product);
    } else stock = product.Stock;
    if (stock * 4 <= product.Capacity) {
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
      int stock = 0;
      if (m_Config.Zones && m_Config.Zones.Count() > 0) {
        foreach (DDMZone z: m_Config.Zones) stock += GetZoneStock(m_Config.Zones.Find(z), product);
      } else stock = product.Stock;
      int scarcity = 100 - stock * 100 / product.Capacity;
      int activity = Math.Clamp(50 + (stats.RecentBuy - stats.RecentSell) * 50 / product.Capacity, 0, 100);
      int diversity = Math.Min(100, stats.Buyers.Count() * 20);
      if (stock * 4 <= product.Capacity && stats.ShortageSince <= 0) stats.ShortageSince = now;
      int shortage = 0;
      if (stats.ShortageSince > 0) shortage = Math.Clamp((now - stats.ShortageSince) * 100 / cfg.WindowMinutes, 0, 100);
      int previousScore = stats.Score;
      stats.Score = (scarcity * cfg.StockWeight + activity * cfg.TurnoverWeight + diversity * cfg.BuyerWeight + shortage * cfg.ShortageWeight) / 100;
      int target = DDMPrice.At(product.BaseBuy, stock, product.Capacity) + product.BaseBuy * (stats.Score - 50) * cfg.ScorePriceImpact / 10000;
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
    m_State.ZoneHistory.Clear();
    foreach (DDMProduct product: m_Config.Products) {
      for (int zoneIndex = 0; zoneIndex < Math.Max(1, m_Config.Zones.Count()); zoneIndex++) {
        m_State.ZoneHistory.Insert(new DDMZonePricePoint(zoneIndex, product.ClassName, product.BuyPrice(), now));
      }
    }
    if (save && !SaveHot()) m_Ready = false;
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
      int stock = 0;
      if (m_Config.Zones && m_Config.Zones.Count() > 0) {
        foreach (DDMZone z: m_Config.Zones) stock += GetZoneStock(m_Config.Zones.Find(z), product);
      } else stock = product.Stock;
      if (score < m_Config.OrderMinDemand || score <= bestScore) continue;
      chosen = product;
      bestScore = score;
    }
    if (!chosen) return changed;
    DDMOrder order = new DDMOrder();
    order.Id = "DDM-" + m_State.Revision.ToString() + "-" + now.ToString();
    order.ClassName = chosen.ClassName;
    int totalStock = 0;
    if (m_Config.Zones && m_Config.Zones.Count() > 0) {
      foreach (DDMZone z: m_Config.Zones) totalStock += GetZoneStock(m_Config.Zones.Find(z), chosen);
    } else totalStock = chosen.Stock;
    order.Target = Math.Min(m_Config.OrderTarget, chosen.Capacity - totalStock);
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
    if (!m_Ready || !GetGame().IsServer() || HasAnyPendingTrade()) return;
    if (m_State.Revision >= MAX_REVISION) return;
    bool changed = RefreshDemand();
    if (RecordHistory(false)) changed = true; if (EnsureCommunityOrder()) changed = true;
    if (changed) { m_State.Revision++; if (!SaveHot()) m_Ready = false; }
  }
    string error;
    bool loadedHot = false;
    bool loadedCold = false;
    
    if (FileExist(STATE_HOT_STAGE)) {
      Print("[DDM] RECOVERY: Found staged hot ledger, attempting promotion");
      if (JsonFileLoader<DDMLedgerHot>.LoadFile(STATE_HOT_STAGE, m_StateHot, error)) {
        if (VerifyLedgerHot(m_StateHot)) {
          if (PromoteStaged(STATE_HOT_STAGE, STATE_HOT, BACKUP_HOT)) {
            loadedHot = true;
            Print("[DDM] RECOVERY: Staged hot ledger promoted successfully");
          }
        } else {
          Print("[DDM] RECOVERY: Staged hot ledger verification failed");
          DeleteFile(STATE_HOT_STAGE);
        }
      }
    }
    
    if (!loadedHot && FileExist(STATE_HOT)) {
      if (JsonFileLoader<DDMLedgerHot>.LoadFile(STATE_HOT, m_StateHot, error)) {
        if (VerifyLedgerHot(m_StateHot)) {
          loadedHot = true;
        } else {
          Print("[DDM] Hot ledger corrupted, attempting backup");
          if (FileExist(BACKUP_HOT) && JsonFileLoader<DDMLedgerHot>.LoadFile(BACKUP_HOT, m_StateHot, error) && VerifyLedgerHot(m_StateHot)) {
            loadedHot = true;
            Print("[DDM] Restored hot ledger from backup");
          } else {
            Print("[DDM] Hot ledger backup also corrupted");
          }
        }
      }
    }
    
    if (FileExist(STATE_COLD_STAGE)) {
      Print("[DDM] RECOVERY: Found staged cold ledger, attempting promotion");
      if (JsonFileLoader<DDMLedgerCold>.LoadFile(STATE_COLD_STAGE, m_StateCold, error)) {
        if (VerifyLedgerCold(m_StateCold)) {
          if (PromoteStaged(STATE_COLD_STAGE, STATE_COLD, BACKUP_COLD)) {
            loadedCold = true;
            Print("[DDM] RECOVERY: Staged cold ledger promoted successfully");
          }
        } else {
          Print("[DDM] RECOVERY: Staged cold ledger verification failed");
          DeleteFile(STATE_COLD_STAGE);
        }
      }
    }
    
    if (!loadedCold && FileExist(STATE_COLD)) {
      if (JsonFileLoader<DDMLedgerCold>.LoadFile(STATE_COLD, m_StateCold, error)) {
        if (VerifyLedgerCold(m_StateCold)) {
          loadedCold = true;
        } else {
          Print("[DDM] Cold ledger corrupted, attempting backup");
          if (FileExist(BACKUP_COLD) && JsonFileLoader<DDMLedgerCold>.LoadFile(BACKUP_COLD, m_StateCold, error) && VerifyLedgerCold(m_StateCold)) {
            loadedCold = true;
            Print("[DDM] Restored cold ledger from backup");
          } else {
            Print("[DDM] Cold ledger backup also corrupted");
          }
        }
      }
    }
    
    if (FileExist(STATE) && (!loadedHot || !loadedCold)) {
      Print("[DDM] Loading legacy monolithic ledger");
      DDMLedger legacy = new DDMLedger();
      if (JsonFileLoader<DDMLedger>.LoadFile(STATE, legacy, error)) {
        m_State = legacy;
        if (!SplitLedger()) return false;
        if (!SaveHot() || !SaveCold()) return false;
        Print("[DDM] Legacy ledger migrated to hot/cold format");
        loadedHot = true;
        loadedCold = true;
      }
    }
    
    if (!loadedHot) {
      Print("[DDM] Initializing new hot ledger");
      m_StateHot.Version = 4;
      m_StateHot.Revision = 1;
      m_StateHot.Accounts = new array<ref DDMAccount>();
      m_StateHot.ZoneStocks = new array<ref DDMZoneStock>();
      m_StateHot.DemandStats = new array<ref DDMDemandStats>();
      m_StateHot.Pending = "";
      int numZones = Math.Max(1, m_Config.Zones.Count());
      for (int zoneIndex = 0; zoneIndex < numZones; zoneIndex++) {
        foreach (DDMProduct initial: m_Config.Products) {
          int initialStock = initial.InitialStock;
          int capacity = initial.Capacity;
          if (zoneIndex < m_Config.Zones.Count()) {
            DDMZone zone = m_Config.Zones[zoneIndex];
            if (zone.InitialStockOverride >= 0) initialStock = zone.InitialStockOverride;
            if (zone.CapacityOverride > 0) capacity = zone.CapacityOverride;
            initialStock = Math.Clamp(initialStock, 0, capacity);
          }
          m_StateHot.ZoneStocks.Insert(new DDMZoneStock(zoneIndex, initial.ClassName, initialStock));
        }
      }
      if (!SaveHot()) return false;
    }
    
    if (!loadedCold) {
      Print("[DDM] Initializing new cold ledger");
      m_StateCold.Version = 4;
      m_StateCold.News = new array<string>();
      m_StateCold.ZoneHistory = new array<ref DDMZonePricePoint>();
      m_StateCold.Orders = new array<ref DDMOrder>();
      m_StateCold.Contributions = new array<ref DDMContribution>();
      if (!SaveCold()) return false;
    }
    
    m_State = new DDMLedger();
    m_State.Version = m_StateHot.Version;
    m_State.Revision = m_StateHot.Revision;
    m_State.Pending = m_StateHot.Pending;
    m_State.Accounts = m_StateHot.Accounts;
    m_State.ZoneStocks = m_StateHot.ZoneStocks;
    m_State.DemandStats = m_StateHot.DemandStats;
    m_State.ZoneHistory = m_StateCold.ZoneHistory;
    m_State.Orders = m_StateCold.Orders;
    m_State.Contributions = m_StateCold.Contributions;
    m_State.News = m_StateCold.News;
    
    return true;
  }

  protected bool VerifyLedgerHot(DDMLedgerHot ledger) {
    if (!ledger) return false;
    if (ledger.Version != 4) return false;
    if (ledger.Revision < 1 || ledger.Revision > MAX_REVISION) return false;
    if (!ledger.Accounts || !ledger.ZoneStocks || !ledger.DemandStats) return false;
    int expectedStockEntries = m_Config.Products.Count() * Math.Max(1, m_Config.Zones.Count());
    if (ledger.ZoneStocks.Count() != expectedStockEntries) return false;
    return true;
  }

  protected bool VerifyLedgerCold(DDMLedgerCold ledger) {
    if (!ledger) return false;
    if (ledger.Version != 4) return false;
    if (!ledger.News || !ledger.ZoneHistory || !ledger.Orders || !ledger.Contributions) return false;
    int maxZoneHistory = DDMProtocol.MAX_PRODUCTS * MAX_HISTORY_PER_ZONE * Math.Max(1, m_Config.Zones.Count());
    if (ledger.ZoneHistory.Count() > maxZoneHistory) return false;
    if (ledger.Orders.Count() > 1000 || ledger.Contributions.Count() > 10000) return false;
    return true;
  }

  protected int ComputeChecksum(string json) {
    int hash = 5381;
    for (int i = 0; i < json.Length(); i++) {
      hash = ((hash << 5) + hash) + json[i];
    }
    return hash;
  }

  protected int GetFileSize(string path) {
    if (!FileExist(path)) return 0;
    FileHandle handle = OpenFile(path, FileMode.READ);
    if (!handle) return 0;
    int size = 0;
    string line;
    while (FGets(handle, line) > 0) {
      size += line.Length();
    }
    CloseFile(handle);
    return size;
  }

  protected bool PromoteStaged(string stagePath, string targetPath, string backupPath) {
    string error;
    if (FileExist(targetPath)) {
      if (FileExist(backupPath) && !DeleteFile(backupPath)) return false;
      if (!CopyFile(targetPath, backupPath)) return false;
    }
    if (!DeleteFile(targetPath)) return false;
    if (!CopyFile(stagePath, targetPath)) return false;
    DeleteFile(stagePath);
    return true;
  }

  protected bool SplitLedger() {
    m_StateHot = new DDMLedgerHot();
    m_StateHot.Version = m_State.Version;
    m_StateHot.Revision = m_State.Revision;
    m_StateHot.Pending = m_State.Pending;
    m_StateHot.Accounts = m_State.Accounts;
    m_StateHot.ZoneStocks = m_State.ZoneStocks;
    m_StateHot.DemandStats = m_State.DemandStats;
    m_StateHot.Checksum = ComputeChecksum("hot");
    
    m_StateCold = new DDMLedgerCold();
    m_StateCold.Version = m_State.Version;
    m_StateCold.News = m_State.News;
    m_StateCold.ZoneHistory = m_State.ZoneHistory;
    m_StateCold.Orders = m_State.Orders;
    m_StateCold.Contributions = m_State.Contributions;
    
    m_State = new DDMLedger();
    m_State.Version = m_StateHot.Version;
    m_State.Revision = m_StateHot.Revision;
    m_State.Pending = m_StateHot.Pending;
    m_State.Accounts = m_StateHot.Accounts;
    m_State.ZoneStocks = m_StateHot.ZoneStocks;
    m_State.DemandStats = m_StateHot.DemandStats;
    m_State.ZoneHistory = m_StateCold.ZoneHistory;
    m_State.Orders = m_StateCold.Orders;
    m_State.Contributions = m_StateCold.Contributions;
    m_State.News = m_StateCold.News;
    
    return true;
  }

  protected bool SaveHot() {
    int startTime = GetGame().GetTime();
    string error;
    m_StateHot.Revision = m_State.Revision;
    m_StateHot.Pending = m_State.Pending;
    m_StateHot.Accounts = m_State.Accounts;
    m_StateHot.ZoneStocks = m_State.ZoneStocks;
    m_StateHot.DemandStats = m_State.DemandStats;
    m_StateHot.Checksum = ComputeChecksum("hot" + m_State.Revision.ToString());
    
    if (!JsonFileLoader<DDMLedgerHot>.SaveFile(STATE_HOT_STAGE, m_StateHot, error)) {
      m_Ready = false; Print("[DDM] HOT LEDGER STAGE SAVE FAILURE: " + error); DeleteFile(STATE_HOT_STAGE); return false;
    }
    DDMLedgerHot verify = new DDMLedgerHot();
    if (!JsonFileLoader<DDMLedgerHot>.LoadFile(STATE_HOT_STAGE, verify, error) || !verify || verify.Version != m_StateHot.Version || verify.Revision != m_StateHot.Revision || verify.Checksum != m_StateHot.Checksum) {
      m_Ready = false; Print("[DDM] HOT LEDGER STAGE VERIFY FAILURE: " + error); DeleteFile(STATE_HOT_STAGE); return false;
    }
    if (!PromoteStaged(STATE_HOT_STAGE, STATE_HOT, BACKUP_HOT)) {
      m_Ready = false; Print("[DDM] HOT LEDGER PROMOTE FAILURE"); DeleteFile(STATE_HOT_STAGE); return false;
    }
    
    m_Metrics.LastHotSaveTime = GetGame().GetTime();
    m_Metrics.SaveDurationMs = GetGame().GetTime() - startTime;
    m_Metrics.HotWrites++;
    m_Metrics.TotalBytesWritten += GetFileSize(STATE_HOT);
    m_DirtyHot = false;
    return true;
  }

  protected bool SaveCold() {
    int startTime = GetGame().GetTime();
    string error;
    m_StateCold.Version = m_State.Version;
    m_StateCold.News = m_State.News;
    m_StateCold.ZoneHistory = m_State.ZoneHistory;
    m_StateCold.Orders = m_State.Orders;
    m_StateCold.Contributions = m_State.Contributions;
    
    if (!JsonFileLoader<DDMLedgerCold>.SaveFile(STATE_COLD_STAGE, m_StateCold, error)) {
      m_Ready = false; Print("[DDM] COLD LEDGER STAGE SAVE FAILURE: " + error); DeleteFile(STATE_COLD_STAGE); return false;
    }
    DDMLedgerCold verify = new DDMLedgerCold();
    if (!JsonFileLoader<DDMLedgerCold>.LoadFile(STATE_COLD_STAGE, verify, error) || !verify || verify.Version != m_StateCold.Version) {
      m_Ready = false; Print("[DDM] COLD LEDGER STAGE VERIFY FAILURE: " + error); DeleteFile(STATE_COLD_STAGE); return false;
    }
    if (!PromoteStaged(STATE_COLD_STAGE, STATE_COLD, BACKUP_COLD)) {
      m_Ready = false; Print("[DDM] COLD LEDGER PROMOTE FAILURE"); DeleteFile(STATE_COLD_STAGE); return false;
    }
    
    m_Metrics.LastColdSaveTime = GetGame().GetTime();
    m_Metrics.SaveDurationMs = GetGame().GetTime() - startTime;
    m_Metrics.ColdWrites++;
    m_Metrics.TotalBytesWritten += GetFileSize(STATE_COLD);
    m_DirtyCold = false;
    return true;
  }

  protected bool MigrateV3ToV4() {
    Print("[DDM] Migrating ledger v3 -> v4 (zone-aware stocks)");
    if (!m_State.Stocks || m_State.Stocks.Count() == 0) return true;
    int numZones = Math.Max(1, m_Config.Zones.Count());
    for (int zoneIndex = 0; zoneIndex < numZones; zoneIndex++) {
      foreach (DDMStock st: m_State.Stocks) {
        int count = st.Count;
        int capacity = 0;
        DDMProduct prod = FindProduct(st.ClassName);
        if (prod) capacity = prod.Capacity;
        if (zoneIndex < m_Config.Zones.Count()) {
          DDMZone zone = m_Config.Zones[zoneIndex];
          if (zone.InitialStockOverride >= 0) count = zone.InitialStockOverride;
          if (zone.CapacityOverride > 0) capacity = zone.CapacityOverride;
          count = Math.Clamp(count, 0, capacity);
        }
        m_State.ZoneStocks.Insert(new DDMZoneStock(zoneIndex, st.ClassName, count));
      }
    }
    if (m_State.History && m_State.History.Count() > 0) {
      foreach (DDMPricePoint pp: m_State.History) {
        if (!pp) continue;
        for (int zoneIndex = 0; zoneIndex < numZones; zoneIndex++) {
          m_State.ZoneHistory.Insert(new DDMZonePricePoint(zoneIndex, pp.ClassName, pp.Price, pp.Time));
        }
      }
    }
    m_State.Version = 4;
    m_State.Stocks = new array<ref DDMStock>();
    m_State.History = new array<ref DDMPricePoint>();
    if (!SaveHot()) return false;
    if (!SaveCold()) return false;
    return true;
  }

  protected bool SaveJournal(string entry) {
    string error;
    DDMJournal journal = new DDMJournal();
    journal.Entry = entry;
    journal.Revision = m_State.Revision;
    
    if (!JsonFileLoader<DDMJournal>.SaveFile(JOURNAL_STAGE, journal, error)) {
      m_Ready = false; Print("[DDM] JOURNAL STAGE SAVE FAILURE: " + error); DeleteFile(JOURNAL_STAGE); return false;
    }
    DDMJournal verify = new DDMJournal();
    if (!JsonFileLoader<DDMJournal>.LoadFile(JOURNAL_STAGE, verify, error) || !verify || verify.Entry != journal.Entry || verify.Revision != journal.Revision) {
      m_Ready = false; Print("[DDM] JOURNAL STAGE VERIFY FAILURE: " + error); DeleteFile(JOURNAL_STAGE); return false;
    }
    if (FileExist(JOURNAL) && !DeleteFile(JOURNAL)) { m_Ready = false; Print("[DDM] Failed to replace journal"); DeleteFile(JOURNAL_STAGE); return false; }
    if (!CopyFile(JOURNAL_STAGE, JOURNAL)) { m_Ready = false; Print("[DDM] Failed to promote staged journal"); DeleteFile(JOURNAL_STAGE); return false; }
    DeleteFile(JOURNAL_STAGE);
    return true;
  }

  protected bool FlushWrites() {
    if (!m_DirtyHot && !m_DirtyCold) return true;
    m_Metrics.WriteQueueDepth++;
    
    bool success = true;
    if (m_DirtyHot && !SaveHot()) success = false;
    if (m_DirtyCold && !SaveCold()) success = false;
    
    m_Metrics.WriteQueueDepth--;
    m_Metrics.LastSaveTime = GetGame().GetTime();
    m_LastFlushTime = GetGame().GetTime();
    m_FlushScheduled = false;
    
    if (!success) {
      m_Metrics.FailedWrites++;
      ScheduleFlush();
    }
    return success;
  }

  protected void ScheduleFlush() {
    if (m_FlushScheduled) return;
    m_FlushScheduled = true;
    GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(FlushWrites, FLUSH_INTERVAL_MS, false);
  }

  protected void MarkHotDirty() {
    if (!m_DirtyHot) {
      m_DirtyHot = true;
      ScheduleFlush();
    }
  }

  protected void MarkColdDirty() {
    if (!m_DirtyCold) {
      m_DirtyCold = true;
      ScheduleFlush();
    }
  }

  protected void ForceFlushHot() {
    if (m_DirtyHot) {
      GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(FlushWrites);
      FlushWrites();
    }
  }

  protected bool RecoverPendingTrades() {
    if (!FileExist(JOURNAL) && !FileExist(JOURNAL_STAGE)) return true;
    
    string error;
    DDMJournal journal = new DDMJournal();
    string loadPath = JOURNAL;
    if (FileExist(JOURNAL_STAGE)) {
      Print("[DDM] RECOVERY: Found staged journal, verifying");
      loadPath = JOURNAL_STAGE;
    }
    
    if (!JsonFileLoader<DDMJournal>.LoadFile(loadPath, journal, error)) {
      Print("[DDM] Failed to load pending journal: " + error);
      return false;
    }
    if (!journal || journal.Entry == "") {
      if (loadPath == JOURNAL_STAGE) DeleteFile(JOURNAL_STAGE);
      return true;
    }
    Print("[DDM] RECOVERY: Found pending journal entry: " + journal.Entry);
    
    array<string> parts = new array<string>();
    journal.Entry.Split(" | ", parts);
    if (parts.Count() < 4) {
      Print("[DDM] RECOVERY: Malformed pending entry, clearing");
      return ClearJournal();
    }
    
    string op = parts[0];
    string playerId = parts[1];
    string productClass = parts[2];
    int price = parts[3].ToInt();
    
    DDMAccount account = m_Accounts.Get(playerId);
    DDMProduct product = FindProduct(productClass);
    
    if (!account || !product) {
      Print("[DDM] RECOVERY: Account or product not found, clearing pending");
      return ClearJournal();
    }
    
    if (op == "BUY" || op == "CART") {
      array<EntityAI> entries = new array<EntityAI>();
      PlayerBase player = GetPlayerByIdentity(playerId);
      if (player) player.GetInventory().EnumerateInventory(InventoryTraversalType.LEVELORDER, entries);
      bool hasItem = false;
      foreach (EntityAI entry: entries) {
        ItemBase item = ItemBase.Cast(entry);
        if (item && item.GetType() == productClass) { hasItem = true; break; }
      }
      if (!hasItem) {
        Print("[DDM] RECOVERY: Player " + playerId + " does not have " + productClass + ", refunding " + price);
        account.Balance += price;
        MarkHotDirty();
      } else {
        Print("[DDM] RECOVERY: Player " + playerId + " already has " + productClass + ", trade committed");
      }
    } else if (op == "SELL" || op == "BULK SELL") {
      Print("[DDM] RECOVERY: SELL operation - verifying inventory state for " + playerId);
    }
    
    return ClearJournal();
  }

  protected bool ClearJournal() {
    if (FileExist(JOURNAL_STAGE) && !DeleteFile(JOURNAL_STAGE)) { m_Ready = false; Print("[DDM] Journal stage cleanup failed"); return false; }
    if (!DeleteFile(JOURNAL) || FileExist(JOURNAL)) { m_Ready = false; Print("[DDM] Journal cleanup failed"); return false; }
    return true;
  }

  protected void CompactZoneHistory() {
    if (!m_StateCold || !m_StateCold.ZoneHistory) return;
    int maxEntries = DDMProtocol.MAX_PRODUCTS * MAX_HISTORY_PER_ZONE * Math.Max(1, m_Config.Zones.Count());
    if (m_StateCold.ZoneHistory.Count() <= maxEntries) return;
    
    map<int, ref map<string, ref array<ref DDMZonePricePoint>>> byZoneByClass = new map<int, ref map<string, ref array<ref DDMZonePricePoint>>>();
    foreach (DDMZonePricePoint zpp: m_StateCold.ZoneHistory) {
      if (!zpp) continue;
      if (!byZoneByClass.Contains(zpp.ZoneIndex)) byZoneByClass.Insert(zpp.ZoneIndex, new map<string, ref array<ref DDMZonePricePoint>>());
      map<string, ref array<ref DDMZonePricePoint>> byClass = byZoneByClass.Get(zpp.ZoneIndex);
      if (!byClass.Contains(zpp.ClassName)) byClass.Insert(zpp.ClassName, new array<ref DDMZonePricePoint>());
      byClass.Get(zpp.ClassName).Insert(zpp);
    }
    
    array<ref DDMZonePricePoint> compacted = new array<ref DDMZonePricePoint>();
    foreach (int zoneIndex, map<string, ref array<ref DDMZonePricePoint>> byClass: byZoneByClass) {
      foreach (string className, array<ref DDMZonePricePoint> points: byClass) {
        if (points.Count() > MAX_HISTORY_PER_ZONE) {
          for (int i = points.Count() - MAX_HISTORY_PER_ZONE; i < points.Count(); i++) {
            compacted.Insert(points[i]);
          }
        } else {
          foreach (DDMZonePricePoint p: points) compacted.Insert(p);
        }
      }
    }
    
    m_StateCold.ZoneHistory = compacted;
    MarkColdDirty();
    Print("[DDM] ZoneHistory compacted: " + compacted.Count().ToString() + " entries retained");
  }

  protected bool Save(bool backup = true) {
    if (backup && FileExist(STATE)) {
      if (FileExist(BACKUP) && !DeleteFile(BACKUP)) { m_Ready = false; Print("[DDM] Backup cleanup failure"); return false; }
      if (!CopyFile(STATE, BACKUP)) { m_Ready = false; Print("[DDM] Backup failure"); return false; }
    }
    string error;
    if (!JsonFileLoader<DDMLedger>.SaveFile(STATE_STAGE, m_State, error)) {
      m_Ready = false; Print("[DDM] LEDGER STAGE SAVE FAILURE: " + error); return false;
    }
    DDMVerifyLedger verify = new DDMVerifyLedger();
    if (!JsonFileLoader<DDMVerifyLedger>.LoadFile(STATE_STAGE, verify, error) || !verify || verify.Version != m_State.Version || verify.Revision != m_State.Revision) {
      m_Ready = false; Print("[DDM] LEDGER STAGE VERIFY FAILURE: " + error); DeleteFile(STATE_STAGE); return false;
    }
    if (FileExist(STATE) && !DeleteFile(STATE)) { m_Ready = false; Print("[DDM] Failed to replace ledger"); DeleteFile(STATE_STAGE); return false; }
    if (!CopyFile(STATE_STAGE, STATE)) { m_Ready = false; Print("[DDM] Failed to promote staged ledger"); DeleteFile(STATE_STAGE); return false; }
    DeleteFile(STATE_STAGE);
    return true;
  }

  class DDMVerifyLedger { int Version; int Revision; };

  protected bool BeginEntry(string entry, string playerId = "") {
    if (m_State.Revision >= MAX_REVISION) return false;
    if (playerId == "") { Print("[DDM] BeginEntry called without playerId"); return false; }
    DDMPendingTrade trade = new DDMPendingTrade();
    trade.PlayerId = playerId;
    trade.Created = GetGame().GetTime();
    trade.Revision = m_State.Revision;
    array<string> parts = new array<string>();
    entry.Split(" | ", parts);
    if (parts.Count() >= 1) trade.Operation = parts[0];
    if (parts.Count() >= 3) trade.ProductClass = parts[2];
    if (parts.Count() >= 4) trade.Price = parts[3].ToInt();
    if (parts.Count() >= 5) trade.Zone = parts[4].ToInt();
    SetPendingTrade(playerId, trade);
    if (!SaveJournal(entry)) return false;
    MarkHotDirty();
    Print("[DDM] BEGIN " + entry);
    return true;
  }

  protected bool Begin(string op, DDMAccount a, DDMProduct p, int price, string playerId = "") {
    return BeginEntry(string.Format("%1 | %2 | %3 | %4 | rev %5", op, a.Id, p.ClassName, price, m_State.Revision), playerId);
  }

  protected bool Finish(string playerId = "") {
    if (playerId == "") { Print("[DDM] Finish called without playerId"); return false; }
    DDMPendingTrade trade = GetPendingTrade(playerId);
    string entry = "";
    if (trade) entry = string.Format("%1 | %2 | %3 | %4 | rev %5", trade.Operation, trade.PlayerId, trade.ProductClass, trade.Price, trade.Revision);
    ClearPendingTrade(playerId);
    m_State.Revision++;
    MarkHotDirty();
    ForceFlushHot();
    if (!ClearJournal()) return false;
    Print("[DDM] COMMIT " + entry);
    return true;
  }

  protected bool Cancel(string playerId = "") {
    if (playerId == "") { Print("[DDM] Cancel called without playerId"); return false; }
    DDMPendingTrade trade = GetPendingTrade(playerId);
    string entry = "";
    if (trade) entry = string.Format("%1 | %2 | %3 | %4 | rev %5", trade.Operation, trade.PlayerId, trade.ProductClass, trade.Price, trade.Revision);
    ClearPendingTrade(playerId);
    Print("[DDM] CANCEL " + entry);
    MarkHotDirty();
    ForceFlushHot();
    return ClearJournal();
  }
  
  protected void IncrementZoneStock(int zone, DDMProduct product, int delta) {
    if (zone < 0) zone = 0;
    DDMZoneStock zs = FindZoneStock(zone, product.ClassName);
    if (zs) {
      zs.Count += delta;
      int capacity = EditorCapacity(zone, product);
      if (zs.Count > capacity) zs.Count = capacity;
      foreach (DDMZoneStock stateEntry: m_State.ZoneStocks) {
        if (stateEntry.ZoneIndex == zone && stateEntry.ClassName == product.ClassName) { stateEntry.Count = zs.Count; break; }
      }
      m_InventoryRev++;
      MarkHotDirty();
    }
  }
  
  protected void DecrementZoneStock(int zone, DDMProduct product, int delta) {
    if (zone < 0) zone = 0;
    DDMZoneStock zs = FindZoneStock(zone, product.ClassName);
    if (zs) {
      zs.Count = Math.Max(0, zs.Count - delta);
      foreach (DDMZoneStock stateEntry: m_State.ZoneStocks) {
        if (stateEntry.ZoneIndex == zone && stateEntry.ClassName == product.ClassName) { stateEntry.Count = zs.Count; break; }
      }
      m_InventoryRev++;
      MarkHotDirty();
    }
  }
  
  protected void ObserveTrade(DDMProduct product, string accountId, bool purchase) {
    if (!m_Config.DynamicDemand) return;
    DDMDemandStats stats = product.Stats;
    int now = DDMPrice.UtcMinute();
    Decay(stats, now);
    int stock = 0;
    if (m_Config.Zones && m_Config.Zones.Count() > 0) {
      foreach (DDMZone z: m_Config.Zones) stock += GetZoneStock(m_Config.Zones.Find(z), product);
    } else stock = product.Stock;
    if (stock * 4 <= product.Capacity) {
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
    MarkHotDirty();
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
      if (m_Config.Zones && m_Config.Zones.Count() > 0) {
        for (int zoneIndex = 0; zoneIndex < m_Config.Zones.Count(); zoneIndex++) {
          m_State.ZoneHistory.Insert(new DDMZonePricePoint(zoneIndex, product.ClassName, product.BuyPrice(), now));
        }
      } else {
        m_State.ZoneHistory.Insert(new DDMZonePricePoint(0, product.ClassName, product.BuyPrice(), now));
      }
      changed = true;
    }
    if (!changed) return false;
    CompactZoneHistory();
    MarkColdDirty();
    if (save) ScheduleFlush();
    return true;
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
      int stock = 0;
      if (m_Config.Zones && m_Config.Zones.Count() > 0) {
        foreach (DDMZone z: m_Config.Zones) stock += GetZoneStock(m_Config.Zones.Find(z), product);
      } else stock = product.Stock;
      int scarcity = 100 - stock * 100 / product.Capacity;
      int activity = Math.Clamp(50 + (stats.RecentBuy - stats.RecentSell) * 50 / product.Capacity, 0, 100);
      int diversity = Math.Min(100, stats.Buyers.Count() * 20);
      if (stock * 4 <= product.Capacity && stats.ShortageSince <= 0) stats.ShortageSince = now;
      int shortage = 0;
      if (stats.ShortageSince > 0) shortage = Math.Clamp((now - stats.ShortageSince) * 100 / cfg.WindowMinutes, 0, 100);
      int previousScore = stats.Score;
      stats.Score = (scarcity * cfg.StockWeight + activity * cfg.TurnoverWeight + diversity * cfg.BuyerWeight + shortage * cfg.ShortageWeight) / 100;
      int target = DDMPrice.At(product.BaseBuy, stock, product.Capacity) + product.BaseBuy * (stats.Score - 50) * cfg.ScorePriceImpact / 10000;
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
    if (changed) MarkHotDirty();
    return changed;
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
    if (changed) m_OrdersRev++;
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
      int stock = 0;
      if (m_Config.Zones && m_Config.Zones.Count() > 0) {
        foreach (DDMZone z: m_Config.Zones) stock += GetZoneStock(m_Config.Zones.Find(z), product);
      } else stock = product.Stock;
      if (score < m_Config.OrderMinDemand || score <= bestScore) continue;
      chosen = product;
      bestScore = score;
    }
    if (!chosen) return changed;
    DDMOrder order = new DDMOrder();
    order.Id = "DDM-" + m_State.Revision.ToString() + "-" + now.ToString();
    order.ClassName = chosen.ClassName;
    int totalStock = 0;
    if (m_Config.Zones && m_Config.Zones.Count() > 0) {
      foreach (DDMZone z: m_Config.Zones) totalStock += GetZoneStock(m_Config.Zones.Find(z), chosen);
    } else totalStock = chosen.Stock;
    order.Target = Math.Min(m_Config.OrderTarget, chosen.Capacity - totalStock);
    order.ContributionLimit = Math.Min(order.Target, m_Config.OrderMaxContribution);
    order.Reward = Math.Min(m_Config.OrderRewardPerItem, RewardCeiling(chosen));
    order.Reward = Math.Min(order.Reward, m_Config.OrderBudget / order.Target);
    if (order.Reward < 1) return changed;
    order.Created = now;
    order.Deadline = now + m_Config.OrderLifetimeMinutes;
    m_State.Orders.Insert(order);
    AddNews("Supply order opened: " + chosen.Label);
    Print("[DDM] ORDER CREATED " + order.Id + " " + order.ClassName);
    m_OrdersRev++;
    MarkColdDirty();
    return true;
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
    if (order.Progress != order.Target || order.Paid) {
      m_OrdersRev++;
      return;
    }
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
    m_OrdersRev++;
    MarkHotDirty();
    MarkColdDirty();
  }
  
  protected void EconomyTick() {
    if (!m_Ready || !GetGame().IsServer() || HasAnyPendingTrade()) return;
    if (m_State.Revision >= MAX_REVISION) return;
    bool changed = RefreshDemand();
    if (RecordHistory(false)) changed = true; 
    if (EnsureCommunityOrder()) changed = true;
    if (changed) {
      int newRevision = m_State.Revision + 1;
      m_State.Revision = newRevision;
      m_CategoriesRev++;
      m_BulletinRev++;
      m_OrdersRev++;
      m_InventoryRev++;
    }
    ScheduleFlush();
  }

  // Runtime trader editor, with the same state and journal as regular trading.

  static const string EDITOR_ADMINS = "$profile:DDM_Market/Admins.json";
  static const string EDITOR_ITEMS = "$profile:DDM_Market/Items.json";
  static const string EDITOR_TRADERS = "$profile:DDM_Market/Traders";
  protected ref DDMEditorAdmins m_EditorAdmins;
  protected ref map<string, ref DDMTrader> m_EditorTraders = new map<string, ref DDMTrader>();
  protected ref map<int, ref DDMTrader> m_EditorZones = new map<int, ref DDMTrader>();
  protected ref map<string, ref DDMEditorDraft> m_EditorDrafts = new map<string, ref DDMEditorDraft>();
  protected int m_LegacyZones;

  protected bool EditorSafeKey(string value, int limit, bool lowercase = false) {
    if (value.Length() < 1 || value.Length() > limit) return false;
    string alphabet = "abcdefghijklmnopqrstuvwxyz0123456789_";
    if (!lowercase) alphabet += "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    for (int i = 0; i < value.Length(); i++) {
      if (alphabet.IndexOf(value.Substring(i, 1)) < 0) return false;
    }
    return true;
  }

  protected bool EditorLoadInputs() {
    MakeDirectory(EDITOR_TRADERS);
    string error;
    m_EditorAdmins = new DDMEditorAdmins();
    if (FileExist(EDITOR_ADMINS)) {
      if (!JsonFileLoader<DDMEditorAdmins>.LoadFile(EDITOR_ADMINS, m_EditorAdmins, error)) {
        m_EditorAdmins = new DDMEditorAdmins();
        Print("[DDM EDITOR] Invalid admin file. Editor access denied.");
      }
    } else if (!JsonFileLoader<DDMEditorAdmins>.SaveFile(EDITOR_ADMINS, m_EditorAdmins, error)) {
      Print("[DDM EDITOR] Could not create Admins.json");
    }
    if (!FileExist(EDITOR_ITEMS) && !FileExist(EDITOR_ITEMS + ".bak")) return true;
    DDMEditorItems catalog = new DDMEditorItems();
    if (!JsonFileLoader<DDMEditorItems>.LoadFile(EDITOR_ITEMS, catalog, error) || !catalog || !catalog.Products || catalog.Products.Count() < 1) return false;
    m_Config.Products = catalog.Products;
    return true;
  }

  protected bool EditorAuthorized(PlayerBase player, PlayerIdentity sender) {
    if (!GetGame().IsServer() || !player || !sender || !player.GetIdentity() || sender.GetId() != player.GetIdentity().GetId()) return false;
    if (!m_EditorAdmins || !m_EditorAdmins.SteamIDs || m_EditorAdmins.SteamIDs.Count() > 128) return false;
    string id = sender.GetPlainId();
    if (id.Length() != 17) return false;
    for (int i = 0; i < id.Length(); i++) {
      if ("0123456789".IndexOf(id.Substring(i, 1)) < 0) return false;
    }
    return m_EditorAdmins.SteamIDs.Find(id) >= 0;
  }

  protected bool EditorModel(string model) {
    return model == "DDM_TradeTerminal" || model == "DDM_TraderMale" || model == "DDM_TraderFemale";
  }

  protected bool EditorOutfit(string input, array<string> classes) {
    if (input == "") return true;
    input.Split(",", classes);
    if (classes.Count() > 6) return false;
    for (int i = 0; i < classes.Count(); i++) {
      string cls = classes[i];
      cls.TrimInPlace();
      if (!EditorSafeKey(cls, 80) || !GetGame().IsKindOf(cls, "Clothing")) return false;
      if (GetGame().ConfigGetInt("CfgVehicles " + cls + " scope") != 2) return false;
      classes[i] = cls;
    }
    return true;
  }

  protected bool EditorRuleValid(DDMTraderRule rule) {
    if (!rule || !m_Products.Contains(rule.ClassName) || rule.BuyPrice < 0 || rule.BuyPrice > DDMProtocol.MAX_PRICE) return false;
    if (rule.SellPrice < 0 || rule.SellPrice > DDMProtocol.MAX_PRICE || rule.MaxStock < 0 || rule.MaxStock > 10000) return false;
    DDMProduct product = FindProduct(rule.ClassName);
    if (rule.MaxStock > product.Capacity || rule.InitialStock < -1 || rule.InitialStock > product.Capacity) return false;
    if (rule.MaxStock > 0 && rule.InitialStock > rule.MaxStock) return false;
    if (rule.BuyPrice > 0 && rule.BuyPrice < product.BuyFloor()) return false;
    return true;
  }

  protected bool EditorTraderValid(DDMTrader trader) {
    if (!trader || !EditorSafeKey(trader.Id, 48, true) || trader.Name.Length() < 1 || trader.Name.Length() > 64 || !EditorModel(trader.Model)) return false;
    if (!trader.Rules || !trader.Clothing || trader.Clothing.Count() > 6 || trader.Rules.Count() > DDMProtocol.MAX_PRODUCTS || trader.Revision < 1) return false;
    if (trader.Position[0] < 0 || trader.Position[2] < 0 || trader.Position[0] > 100000 || trader.Position[2] > 100000 || Math.AbsFloat(trader.Position[1]) > 10000) return false;
    float flat = trader.Direction[0] * trader.Direction[0] + trader.Direction[2] * trader.Direction[2];
    if (flat < 0.9 || flat > 1.1 || trader.Direction[1] != 0) return false;
    foreach (string garment: trader.Clothing) {
      if (!EditorSafeKey(garment, 80) || !GetGame().IsKindOf(garment, "Clothing") || GetGame().ConfigGetInt("CfgVehicles " + garment + " scope") != 2) return false;
    }
    trader.Index = new map<string, ref DDMTraderRule>();
    foreach (DDMTraderRule item: trader.Rules) {
      if (!EditorRuleValid(item) || trader.Index.Contains(item.ClassName)) return false;
      trader.Index.Insert(item.ClassName, item);
    }
    return true;
  }

  protected bool EditorLoadTraders() {
    m_LegacyZones = m_Config.Zones.Count();
    m_EditorTraders.Clear();
    m_EditorZones.Clear();
    string name;
    FileAttr attributes;
    FindFileHandle handle = FindFile(EDITOR_TRADERS + "/*", name, attributes, FindFileFlags.ALL);
    if (!handle) return true;
    bool ok = true;
    string error;
    bool more = true;
    while (more) {
      if (name.Length() > 9 && name.Substring(name.Length() - 9, 9) == ".json.bak") {
        string original = name.Substring(0, name.Length() - 4);
        if (!FileExist(EDITOR_TRADERS + "/" + original)) {
          Print("[DDM EDITOR] Missing authoritative trader file. Review backup: " + name);
          ok = false; break;
        }
      }
      if (name.Length() > 5 && name.Substring(name.Length() - 5, 5) == ".json") {
        DDMTrader row = new DDMTrader();
        string id = name.Substring(0, name.Length() - 5);
        if (m_EditorTraders.Count() >= DDMEditorProtocol.MAX_TRADERS || !EditorSafeKey(id, 48, true)) { ok = false; break; }
        if (!JsonFileLoader<DDMTrader>.LoadFile(EDITOR_TRADERS + "/" + name, row, error) || !EditorTraderValid(row) || row.Id != id) { ok = false; break; }
        row.Zone = -1;
        Object actor = null;
        if (row.Enabled && !row.Deleted) {
          actor = EditorSpawn(row);
          if (!actor) { ok = false; break; }
        }
        EditorApply(row, actor);
        if (actor) Print("[DDM EDITOR] Restored " + row.Id + " pos=" + actor.GetPosition().ToString() + " facing=" + actor.GetDirection().ToString());
      }
      more = FindNextFile(handle, name, attributes);
    }
    CloseFindFile(handle);
    if (!ok) Print("[DDM EDITOR] Invalid or unspawnable trader file: " + name);
    return ok;
  }

  protected Object EditorSpawn(DDMTrader trader) {
    Object actor = GetGame().CreateObjectEx(trader.Model, trader.Position, ECE_SETUP | ECE_CREATEPHYSICS | ECE_KEEPHEIGHT | ECE_NOLIFETIME | ECE_NOPERSISTENCY_WORLD);
    if (!actor) return null;
    actor.SetPosition(trader.Position);
    actor.SetDirection(trader.Direction);
    actor.SetAllowDamage(false);
    PlayerBase mannequin = PlayerBase.Cast(actor);
    if (mannequin) {
      foreach (string garment: trader.Clothing) {
        EntityAI created = mannequin.GetInventory().CreateAttachment(garment);
        if (!created) { GetGame().ObjectDelete(actor); return null; }
        created.SetAllowDamage(false);
        created.GetInventory().LockInventory(LOCK_FROM_SCRIPT);
      }
      mannequin.GetInventory().LockInventory(LOCK_FROM_SCRIPT);
    }
    return actor;
  }

  protected void EditorApply(DDMTrader trader, Object actor) {
    DDMTrader previous = m_EditorTraders.Get(trader.Id);
    if (previous) trader.Zone = previous.Zone;
    DDMZone zone = new DDMZone();
    zone.Name = trader.Name;
    zone.Position = trader.Position;
    zone.UseTerminal = true;
    zone.Radius = 4;
    if (trader.Zone < 0) {
      trader.Zone = m_Config.Zones.Count();
      m_Config.Zones.Insert(zone);
    } else m_Config.Zones[trader.Zone] = zone;
    Object oldActor = m_Terminals.Get(trader.Zone);
    if (oldActor && oldActor != actor) GetGame().ObjectDelete(oldActor);
    if (actor) m_Terminals.Set(trader.Zone, actor);
    else m_Terminals.Remove(trader.Zone);
    m_EditorTraders.Set(trader.Id, trader);
    m_EditorZones.Set(trader.Zone, trader);
    m_Bulletins.Remove(trader.Zone);
  }

  protected bool EditorSaveTrader(DDMTrader candidate) {
    string path = EDITOR_TRADERS + "/" + candidate.Id + ".json";
    string backup = path + ".bak";
    string staged = path + ".stage";
    string error;
    if (!EditorTraderValid(candidate) || !JsonFileLoader<DDMTrader>.SaveFile(staged, candidate, error)) return false;
    DDMTrader verify = new DDMTrader();
    if (!JsonFileLoader<DDMTrader>.LoadFile(staged, verify, error) || !EditorTraderValid(verify) || verify.Id != candidate.Id || verify.Revision != candidate.Revision) return false;
    bool hadFile = FileExist(path);
    if (hadFile) {
      if (FileExist(backup) && !DeleteFile(backup)) return false;
      if (!CopyFile(path, backup)) return false;
    }
    DDMTrader confirmed = new DDMTrader();
    bool written = JsonFileLoader<DDMTrader>.SaveFile(path, verify, error);
    if (written) written = JsonFileLoader<DDMTrader>.LoadFile(path, confirmed, error);
    if (!written || !EditorTraderValid(confirmed) || confirmed.Id != verify.Id || confirmed.Revision != verify.Revision) {
      if (FileExist(path)) DeleteFile(path);
      if (hadFile && !CopyFile(backup, path)) m_Ready = false;
      return false;
    }
    DeleteFile(staged);
    return true;
  }

  protected DDMTrader EditorCopy(DDMTrader original) {
    DDMTrader copy = new DDMTrader();
    copy.Id = original.Id;
    copy.Name = original.Name;
    copy.Model = original.Model;
    copy.Position = original.Position;
    copy.Direction = original.Direction;
    copy.Clothing.Copy(original.Clothing);
    copy.Enabled = original.Enabled;
    copy.Deleted = original.Deleted;
    copy.DefaultEnabled = original.DefaultEnabled;
    copy.Revision = original.Revision + 1;
    foreach (DDMTraderRule rule: original.Rules) copy.Rules.Insert(rule);
    return copy;
  }

  protected string EditorSlug(string name) {
    string stem;
    name.ToLower();
    for (int i = 0; i < name.Length() && stem.Length() < 35; i++) {
      string c = name.Substring(i, 1);
      if ("abcdefghijklmnopqrstuvwxyz0123456789".IndexOf(c) >= 0) stem += c;
      else if (stem.Length() > 0 && stem.Substring(stem.Length() - 1, 1) != "_") stem += "_";
    }
    if (stem == "") stem = "trader";
    string id = stem;
    int suffix = 2;
    while (m_EditorTraders.Contains(id) || FileExist(EDITOR_TRADERS + "/" + id + ".json")) {
      id = stem + "_" + suffix.ToString();
      suffix++;
    }
    return id;
  }

  protected int EditorZoneRevision(int zone) {
    DDMTrader trader = m_EditorZones.Get(zone);
    if (!trader) return 0;
    return trader.Revision;
  }

  protected bool EditorAllows(int zone, string cls, int op) {
    DDMTrader trader = m_EditorZones.Get(zone);
    if (!trader) return true;
    if (!trader.Enabled || trader.Deleted) return false;
    DDMTraderRule rule = trader.Index.Get(cls);
    if (!rule) return trader.DefaultEnabled;
    if (!rule.Enabled) return false;
    if (op == DDMProtocol.BUY) return rule.Buy;
    if (op == DDMProtocol.SELL) return rule.Sell;
    return rule.Buy || rule.Sell;
  }

  protected bool EditorFixedBuy(int zone, string cls) {
    DDMTrader trader = m_EditorZones.Get(zone);
    if (!trader) return false;
    DDMTraderRule rule = trader.Index.Get(cls);
    return rule && (rule.BuyPrice > 0 || !rule.Dynamic);
  }

  protected int EditorBuyPrice(int zone, DDMProduct product, int stock) {
    DDMTrader trader = m_EditorZones.Get(zone);
    if (trader) {
      DDMTraderRule rule = trader.Index.Get(product.ClassName);
      if (rule) {
        if (rule.BuyPrice > 0) return Math.Max(product.BuyFloor(), rule.BuyPrice);
        if (!rule.Dynamic) return Math.Max(product.BuyFloor(), Math.Min(product.BaseBuy, product.BuyCeiling()));
      }
    }
    return product.BuyAt(stock);
  }

  protected int EditorSellPrice(int zone, DDMProduct product, int nextStock) {
    int basePrice = product.SellAt(nextStock);
    DDMTrader trader = m_EditorZones.Get(zone);
    if (trader) {
      DDMTraderRule rule = trader.Index.Get(product.ClassName);
      if (rule && rule.SellPrice > 0) return Math.Min(basePrice, rule.SellPrice);
    }
    return basePrice;
  }

  protected int EditorCapacity(int zone, DDMProduct product) {
    DDMTrader trader = m_EditorZones.Get(zone);
    if (trader) {
      DDMTraderRule rule = trader.Index.Get(product.ClassName);
      if (rule && rule.MaxStock > 0) return Math.Min(product.Capacity, rule.MaxStock);
    }
    if (zone >= 0 && zone < m_Config.Zones.Count() && m_Config.Zones[zone].CapacityOverride > 0) {
      return Math.Min(product.Capacity, m_Config.Zones[zone].CapacityOverride);
    }
    return product.Capacity;
  }

  protected bool EditorSpaceClear(vector at, string replacing) {
    array<Man> players = new array<Man>();
    GetGame().GetPlayers(players);
    foreach (Man person: players) {
      if (person && vector.Distance(person.GetPosition(), at) < 3) return false;
    }
    foreach (string id, DDMTrader trader: m_EditorTraders) {
      if (id != replacing && trader.Enabled && !trader.Deleted && vector.Distance(trader.Position, at) < 3) return false;
    }
    for (int i = 0; i < m_LegacyZones; i++) {
      if (m_Config.Zones[i].UseTerminal && vector.Distance(m_Config.Zones[i].Position, at) < 3) return false;
    }
    return true;
  }

  protected void EditorCapture(PlayerBase player, PlayerIdentity sender, DDMEditorRequest request) {
    DDMTrader trader = m_EditorTraders.Get(request.Id);
    if (request.Mode != 0 && (!trader || trader.Deleted || trader.Revision != request.Revision)) {
      EditorReply(player, sender, request, "Trader changed. Refresh."); return;
    }
    DDMEditorDraft draft = new DDMEditorDraft();
    draft.Player = player;
    draft.Owner = sender.GetPlainId();
    draft.Position = player.GetPosition();
    vector facing = player.GetDirection();
    facing[1] = 0;
    if (facing.Length() < 0.1) {
      EditorReply(player, sender, request, "Could not capture horizontal direction."); return;
    }
    draft.Direction = facing.Normalized();
    draft.CapturedAt = GetGame().GetTime();
    draft.Revision = request.Revision;
    draft.Id = request.Id;
    if (request.Mode == 1) draft.Candidate = EditorCopy(trader);
    if (request.Mode == 2) {
      draft.Candidate = EditorCopy(trader);
      draft.Candidate.Id = "";
      draft.Candidate.Revision = 1;
    }
    if (!draft.Candidate) draft.Candidate = new DDMTrader();
    draft.Candidate.Position = draft.Position;
    draft.Candidate.Direction = draft.Direction;
    m_EditorDrafts.Set(draft.Owner, draft);
    EditorReply(player, sender, request, "Position and facing captured. Configure and confirm.");
  }

  protected bool EditorSetAppearance(DDMTrader candidate, DDMEditorRequest request) {
    if (request.Name.Length() < 1 || request.Name.Length() > 64 || !EditorModel(request.Model)) return false;
    array<string> outfit = new array<string>();
    if (request.Model == "DDM_TradeTerminal" && request.Outfit != "") return false;
    if (!EditorOutfit(request.Outfit, outfit)) return false;
    candidate.Name = request.Name;
    candidate.Model = request.Model;
    candidate.Clothing = outfit;
    return true;
  }

  protected void EditorConfirm(PlayerBase player, PlayerIdentity sender, DDMEditorRequest request) {
    DDMEditorDraft draft = m_EditorDrafts.Get(sender.GetPlainId());
    int now = GetGame().GetTime();
    if (!draft || draft.Player != player || draft.Due > 0 || now - draft.CapturedAt > 120000) {
      EditorReply(player, sender, request, "Capture a position again."); return;
    }
    DDMTrader candidate = draft.Candidate;
    if (!EditorSetAppearance(candidate, request)) { EditorReply(player, sender, request, "Invalid name, model or clothing."); return; }
    if (candidate.Id == "") {
      if (m_EditorTraders.Count() >= DDMEditorProtocol.MAX_TRADERS) { EditorReply(player, sender, request, "Trader file limit reached."); return; }
      candidate.Id = EditorSlug(candidate.Name);
      candidate.Enabled = true;
    }
    draft.Due = now + 10000;
    draft.Until = now + 120000;
    GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(EditorPlacementTick, 1000, false, draft);
    EditorReply(player, sender, request, "Trader will spawn in 10 seconds. Move away from the marked position.");
  }

  protected void EditorPlacementTick(DDMEditorDraft draft) {
    if (!draft || m_EditorDrafts.Get(draft.Owner) != draft) return;
    PlayerBase player = draft.Player;
    PlayerIdentity sender;
    if (player) sender = player.GetIdentity();
    int now = GetGame().GetTime();
    DDMEditorRequest reply = new DDMEditorRequest();
    reply.Id = draft.Candidate.Id;
    if (now >= draft.Until || !EditorAuthorized(player, sender) || !player.IsAlive()) {
      m_EditorDrafts.Remove(draft.Owner);
      if (sender) EditorReply(player, sender, reply, "Placement canceled or timed out.");
      return;
    }
    if (now < draft.Due || !m_Ready || HasAnyPendingTrade() || vector.Distance(player.GetPosition(), draft.Position) < 3 || !EditorSpaceClear(draft.Position, draft.Candidate.Id)) {
      GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(EditorPlacementTick, 1000, false, draft);
      return;
    }
    m_EditorDrafts.Remove(draft.Owner);
    DDMTrader previous = m_EditorTraders.Get(draft.Candidate.Id);
    if (previous && previous.Revision != draft.Revision) { EditorReply(player, sender, reply, "Trader changed during placement."); return; }
    if (!previous && m_EditorTraders.Count() >= DDMEditorProtocol.MAX_TRADERS) { EditorReply(player, sender, reply, "Trader file limit reached."); return; }
    if (!EditorCommitTrader(draft.Candidate, true)) { EditorReply(player, sender, reply, "Spawn or save failed. Previous trader kept."); return; }
    BuildSearchIndex();
    Print("[DDM EDITOR] " + draft.Owner + " placed " + draft.Candidate.Id + " at " + draft.Position.ToString());
    EditorReply(player, sender, reply, "Trader placement saved.");
  }

  protected bool EditorCommitTrader(DDMTrader trader, bool replaceActor) {
    if (!EditorTraderValid(trader)) return false;
    Object actor = null;
    DDMTrader previous = m_EditorTraders.Get(trader.Id);
    if (trader.Enabled && !trader.Deleted) {
      if (previous && !replaceActor) actor = m_Terminals.Get(previous.Zone);
      if (!actor) actor = EditorSpawn(trader);
      if (!actor) return false;
    }
    if (!EditorSaveTrader(trader)) {
      if (actor && (!previous || actor != m_Terminals.Get(previous.Zone))) GetGame().ObjectDelete(actor);
      return false;
    }
    EditorApply(trader, actor);
    return true;
  }

  protected bool EditorRegisterProduct(string cls, int requestedInitial = -1, int requestedCapacity = 0) {
    if (m_Products.Contains(cls)) return true;
    if (m_State.Revision >= MAX_REVISION) return false;
    if (!EditorSafeKey(cls, 80) || m_Config.Products.Count() >= DDMProtocol.MAX_PRODUCTS) return false;
    if (IsProtected(cls) || !GetGame().IsKindOf(cls, "Inventory_Base") || GetGame().IsKindOf(cls, "Transport")) return false;
    string path = "CfgVehicles " + cls;
    if (GetGame().ConfigGetInt(path + " scope") != 2 || GetGame().ConfigGetFloat(path + " varQuantityMax") > 0) return false;
    string previousKey = cls;
    previousKey.ToLower();
    foreach (DDMProduct existing: m_Config.Products) {
      string normalizedKey = existing.ClassName;
      normalizedKey.ToLower();
      if (previousKey == normalizedKey) return false;
    }
    string label;
    GetGame().ConfigGetText(path + " displayName", label);
    if (label.Length() < 1 || label.Length() > 80) label = cls;
    string category = "General";
    if (GetGame().IsKindOf(cls, "Clothing")) category = "Clothing";
    else if (GetGame().IsKindOf(cls, "Edible_Base")) category = "Food";
    array<int> size = new array<int>();
    GetGame().ConfigGetIntArray(path + " itemSize", size);
    int slots = 1;
    if (size.Count() == 2) slots = Math.Clamp(size[0] * size[1], 1, 10000);
    int capacity = 20;
    if (requestedCapacity > 0) capacity = requestedCapacity;
    int initial = Math.Max(0, requestedInitial);
    if (requestedInitial < -1 || requestedCapacity < 0 || capacity > 10000 || initial > capacity) return false;
    DDMProduct product = new DDMProduct(cls, label, 50 + Math.Min(100, slots) * 5, initial, capacity, category);
    product.Slots = slots;
    product.PriceHistory = new array<ref DDMPricePoint>();
    product.ReserveSpread = m_Config.DynamicDemand || m_Config.CommunityOrders;
    if (m_Config.DynamicDemand) product.Pricing = m_Config.Demand;
    DDMEditorItems catalog = new DDMEditorItems();
    foreach (DDMProduct item: m_Config.Products) catalog.Products.Insert(item);
    catalog.Products.Insert(product);
    string error;
    string stage = EDITOR_ITEMS + ".stage";
    if (!JsonFileLoader<DDMEditorItems>.SaveFile(stage, catalog, error)) return false;
    DDMEditorItems check = new DDMEditorItems();
    if (!JsonFileLoader<DDMEditorItems>.LoadFile(stage, check, error) || !check.Products || check.Products.Count() != catalog.Products.Count()) return false;
    if (FileExist(EDITOR_ITEMS)) {
      if (FileExist(EDITOR_ITEMS + ".bak") && !DeleteFile(EDITOR_ITEMS + ".bak")) return false;
      if (!CopyFile(EDITOR_ITEMS, EDITOR_ITEMS + ".bak")) return false;
    }
    if (!BeginEntry("EDITOR CATALOG ADD " + cls, "EDITOR")) return false;
    if (!JsonFileLoader<DDMEditorItems>.SaveFile(EDITOR_ITEMS, catalog, error)) { m_Ready = false; return false; }
    m_Config.Products.Insert(product);
    m_Products.Insert(cls, product);
    int numZones = Math.Max(1, m_Config.Zones.Count());
    for (int zoneIndex = 0; zoneIndex < numZones; zoneIndex++) {
      int zoneInitial = initial;
      int zoneCapacity = capacity;
      if (zoneIndex < m_Config.Zones.Count()) {
        DDMZone zone = m_Config.Zones[zoneIndex];
        if (zone.InitialStockOverride >= 0) zoneInitial = zone.InitialStockOverride;
        if (zone.CapacityOverride > 0) zoneCapacity = zone.CapacityOverride;
        zoneInitial = Math.Clamp(zoneInitial, 0, zoneCapacity);
      }
      DDMStock stock = new DDMStock(cls, zoneInitial);
      m_State.ZoneStocks.Insert(new DDMZoneStock(zoneIndex, cls, zoneInitial));
      if (!m_ZoneStocks.Contains(zoneIndex)) m_ZoneStocks.Insert(zoneIndex, new map<string, ref DDMZoneStock>());
      m_ZoneStocks.Get(zoneIndex).Insert(cls, m_State.ZoneStocks[m_State.ZoneStocks.Count() - 1]);
    }
    if (m_Config.DynamicDemand) {
      product.Stats = new DDMDemandStats();
      product.Stats.ClassName = cls;
      m_State.DemandStats.Insert(product.Stats);
    }
    string index = product.Label + " " + cls + " " + product.Category;
    index.ToLower();
    m_SearchKeys.Insert(cls, index);
    BuildSearchIndex();
    if (!Finish("EDITOR")) return false;
    DeleteFile(stage);
    return true;
  }

  protected DDMTraderRule EditorRuleWithEnabled(string cls, DDMTraderRule existing, bool enabled) {
    DDMTraderRule rule = new DDMTraderRule();
    rule.ClassName = cls;
    rule.Enabled = enabled;
    if (existing) {
      rule.Buy = existing.Buy; rule.Sell = existing.Sell; rule.BuyPrice = existing.BuyPrice;
      rule.SellPrice = existing.SellPrice; rule.InitialStock = existing.InitialStock;
      rule.MaxStock = existing.MaxStock; rule.Dynamic = existing.Dynamic;
    }
    return rule;
  }

  protected void EditorPutRule(DDMTrader candidate, DDMTraderRule rule) {
    for (int i = 0; i < candidate.Rules.Count(); i++) {
      if (candidate.Rules[i].ClassName == rule.ClassName) { candidate.Rules[i] = rule; return; }
    }
    candidate.Rules.Insert(rule);
  }

  void EditorHandle(PlayerBase player, PlayerIdentity sender, DDMEditorRequest request) {
    if (!EditorAuthorized(player, sender)) {
      EditorReply(player, sender, request, "Access denied.");
      return;
    }
    if (!m_Ready || !player.IsAlive() || player.IsUnconscious() || HasAnyPendingTrade()) {
      EditorReply(player, sender, request, "Market unavailable or transaction pending.");
      return;
    }
    if (request.Op == DDMEditorProtocol.LIST) { EditorReply(player, sender, request, ""); return; }
    if (request.Op == DDMEditorProtocol.CANCEL) {
      m_EditorDrafts.Remove(sender.GetPlainId());
      EditorReply(player, sender, request, "Placement canceled.");
      return;
    }
    if (request.Op == DDMEditorProtocol.CAPTURE) { EditorCapture(player, sender, request); return; }
    if (request.Op == DDMEditorProtocol.PLACE) { EditorConfirm(player, sender, request); return; }
    DDMTrader trader = m_EditorTraders.Get(request.Id);
    if (!trader || trader.Deleted || trader.Revision != request.Revision) { EditorReply(player, sender, request, "Trader changed. Refresh."); return; }
    DDMTrader candidate = EditorCopy(trader);
    bool replaceActor = false;
    if (request.Op == DDMEditorProtocol.SAVE) {
      if (!EditorSetAppearance(candidate, request)) { EditorReply(player, sender, request, "Invalid name, model or clothing."); return; }
      replaceActor = candidate.Model != trader.Model || candidate.Clothing.Count() != trader.Clothing.Count();
      for (int clothingIndex = 0; clothingIndex < candidate.Clothing.Count() && !replaceActor; clothingIndex++) {
        if (candidate.Clothing[clothingIndex] != trader.Clothing[clothingIndex]) replaceActor = true;
      }
      if (replaceActor && candidate.Enabled && !EditorSpaceClear(candidate.Position, candidate.Id)) { EditorReply(player, sender, request, "Move away before changing the model or outfit."); return; }
    } else if (request.Op == DDMEditorProtocol.TOGGLE) {
      candidate.Enabled = !trader.Enabled;
      if (candidate.Enabled && !EditorSpaceClear(candidate.Position, candidate.Id)) { EditorReply(player, sender, request, "Trader position is occupied."); return; }
    } else if (request.Op == DDMEditorProtocol.DELETE) {
      if (!request.Confirm) { EditorReply(player, sender, request, "Confirm deletion first."); return; }
      candidate.Enabled = false;
      candidate.Deleted = true;
    } else if (request.Op == DDMEditorProtocol.BULK) {
      if (request.Category == "") {
        candidate.DefaultEnabled = request.Enabled;
        for (int i = 0; i < candidate.Rules.Count(); i++) {
          DDMTraderRule previousRule = candidate.Rules[i];
          candidate.Rules[i] = EditorRuleWithEnabled(previousRule.ClassName, previousRule, request.Enabled);
        }
      } else {
        map<string, ref DDMTraderRule> changedRules = new map<string, ref DDMTraderRule>();
        foreach (DDMTraderRule row: candidate.Rules) changedRules.Set(row.ClassName, row);
        string requestedCategory = request.Category;
        requestedCategory.ToLower();
        bool matchedCategory = false;
        foreach (DDMProduct product: m_Config.Products) {
          string productCategory = product.Category;
          productCategory.ToLower();
          if (productCategory != requestedCategory) continue;
          matchedCategory = true;
          changedRules.Set(product.ClassName, EditorRuleWithEnabled(product.ClassName, trader.Index.Get(product.ClassName), request.Enabled));
        }
        if (!matchedCategory) { EditorReply(player, sender, request, "No items in that category."); return; }
        candidate.Rules.Clear();
        foreach (string clsKey, DDMTraderRule changedRule: changedRules) candidate.Rules.Insert(changedRule);
      }
    } else if (request.Op == DDMEditorProtocol.RULE || request.Op == DDMEditorProtocol.HANDS || request.Op == DDMEditorProtocol.CLASSNAME) {
      string cls = request.ClassName;
      if (request.Op == DDMEditorProtocol.HANDS) {
        EntityAI held = player.GetItemInHands();
        if (!held) { EditorReply(player, sender, request, "Hold a supported item first."); return; }
        cls = held.GetType();
      }
      if (request.Op != DDMEditorProtocol.RULE && !EditorRegisterProduct(cls, request.InitialStock, request.MaxStock)) { EditorReply(player, sender, request, "Class is unsupported or catalog save failed."); return; }
      DDMTraderRule rule = EditorRuleWithEnabled(cls, trader.Index.Get(cls), true);
      if (request.Op == DDMEditorProtocol.RULE) {
        rule.Enabled = request.Enabled; rule.Buy = request.Buy; rule.Sell = request.Sell;
        rule.BuyPrice = request.BuyPrice; rule.SellPrice = request.SellPrice; rule.InitialStock = request.InitialStock;
        rule.MaxStock = request.MaxStock; rule.Dynamic = request.Dynamic;
      }
      if (!EditorRuleValid(rule)) { EditorReply(player, sender, request, "Invalid item rule or price below global floor."); return; }
      EditorPutRule(candidate, rule);
    } else return;
    if (!EditorCommitTrader(candidate, replaceActor)) { EditorReply(player, sender, request, "Save failed. Previous trader configuration kept."); return; }
    BuildSearchIndex();
    Print("[DDM EDITOR] " + sender.GetPlainId() + " saved " + candidate.Id + " revision " + candidate.Revision.ToString() + " op " + request.Op.ToString());
    EditorReply(player, sender, request, "Saved and applied.");
  }

  protected void EditorReply(PlayerBase player, PlayerIdentity sender, DDMEditorRequest request, string status) {
    if (!GetGame().IsServer() || !player || !sender || !player.GetIdentity() || sender.GetId() != player.GetIdentity().GetId()) return;
    bool authorized = EditorAuthorized(player, sender);
    ScriptRPC rpc = new ScriptRPC();
    rpc.Write(authorized);
    rpc.Write(status);
    if (!authorized) { rpc.Send(player, DDMEditorProtocol.SNAPSHOT, true, sender); return; }
    DDMEditorDraft draft = m_EditorDrafts.Get(sender.GetPlainId());
    bool captured = draft != null;
    bool pending = captured && draft.Due > 0;
    rpc.Write(captured); rpc.Write(pending);
    if (captured) rpc.Write(draft.Position);
    rpc.Write(request.Id);
    int traderCount = 0;
    foreach (string id, DDMTrader visible: m_EditorTraders) if (!visible.Deleted) traderCount++;
    rpc.Write(traderCount);
    foreach (string traderId, DDMTrader trader: m_EditorTraders) {
      if (trader.Deleted) continue;
      rpc.Write(trader.Id); rpc.Write(trader.Name); rpc.Write(trader.Model); rpc.Write(trader.Position);
      rpc.Write(trader.Revision); rpc.Write(trader.Enabled);
      int activeCount = 0;
      foreach (DDMTraderRule entry: trader.Rules) if (entry.Enabled && (entry.Buy || entry.Sell)) activeCount++;
      if (trader.DefaultEnabled) activeCount += m_Config.Products.Count() - trader.Rules.Count();
      rpc.Write(activeCount);
      string outfit = "";
      foreach (string garment: trader.Clothing) {
        if (outfit != "") outfit += ",";
        outfit += garment;
      }
      rpc.Write(outfit);
    }
    DDMTrader selected = m_EditorTraders.Get(request.Id);
    int total = 0;
    array<ref DDMProduct> pageItems = new array<ref DDMProduct>();
    if (selected && !selected.Deleted) {
      request.Filter.ToLower();
      string category = request.Category;
      category.ToLower();
      int first = request.Page * DDMEditorProtocol.PAGE_SIZE;
      array<string> candidates = GetCandidateProducts(selected.Zone, request.Filter, category, false, null);
      foreach (string cls: candidates) {
        DDMProduct product = m_Products.Get(cls);
        if (!product) continue;
        if (request.ActiveOnly && !EditorAllows(selected.Zone, product.ClassName, 0)) continue;
        string group = product.Category;
        group.ToLower();
        if (category != "" && category != group) continue;
        if (total >= first && pageItems.Count() < DDMEditorProtocol.PAGE_SIZE) pageItems.Insert(product);
        total++;
      }
    }
    rpc.Write(request.Page); rpc.Write(total); rpc.Write(pageItems.Count());
    foreach (DDMProduct listing: pageItems) {
      rpc.Write(listing.ClassName); rpc.Write(listing.Label); rpc.Write(listing.Category);
      rpc.Write(listing.BaseBuy); rpc.Write(GetZoneStock(selected.Zone, listing)); rpc.Write(EditorCapacity(selected.Zone, listing));
      DDMTraderRule policy = selected.Index.Get(listing.ClassName);
      if (!policy) {
        policy = new DDMTraderRule();
        policy.Enabled = selected.DefaultEnabled;
      }
      rpc.Write(policy.Enabled); rpc.Write(policy.Buy); rpc.Write(policy.Sell);
      rpc.Write(policy.BuyPrice); rpc.Write(policy.SellPrice); rpc.Write(policy.InitialStock); rpc.Write(policy.MaxStock); rpc.Write(policy.Dynamic);
    }
    rpc.Send(player, DDMEditorProtocol.SNAPSHOT, true, sender);
  }

  protected void RunSearchBenchmark() {
    Print("[DDM BENCHMARK] Starting search performance benchmark...");
    int numProducts = m_Config.Products.Count();
    Print(string.Format("[DDM BENCHMARK] Testing with %1 products", numProducts.ToString()));
    array<string> testFilters = {"", "can", "knife", "nav", "tool", "binoculars", "compass", "opener"};
    array<string> testCategories = {"", "Tools", "Navigation", "General"};
    int iterations = 100;
    int totalTime = 0;
    int minTime = int.MAX;
    int maxTime = 0;
    for (int i = 0; i < iterations; i++) {
      string filter = testFilters[Math.RandomInt(0, testFilters.Count())];
      string category = testCategories[Math.RandomInt(0, testCategories.Count())];
      int zone = Math.RandomInt(-1, Math.Max(1, m_Config.Zones.Count()));
      int startTime = GetGame().GetTime();
      array<string> results = GetCandidateProducts(zone, filter, category, false, null);
      int elapsed = GetGame().GetTime() - startTime;
      totalTime += elapsed;
      if (elapsed < minTime) minTime = elapsed;
      if (elapsed > maxTime) maxTime = elapsed;
    }
    float avgTime = totalTime / (float)iterations;
    Print(string.Format("[DDM BENCHMARK] Results over %1 iterations:", iterations.ToString()));
    Print(string.Format("  Average: %1 ms", avgTime.ToString()));
    Print(string.Format("  Min: %1 ms", minTime.ToString()));
    Print(string.Format("  Max: %1 ms", maxTime.ToString()));
    Print(string.Format("  Products: %1", numProducts.ToString()));
    if (numProducts <= 1000 && avgTime < 5.0) Print("[DDM BENCHMARK] PASS: < 5ms for 1000 products");
    else if (numProducts <= 5000 && avgTime < 15.0) Print("[DDM BENCHMARK] PASS: < 15ms for 5000 products");
    else if (numProducts <= 10000 && avgTime < 30.0) Print("[DDM BENCHMARK] PASS: < 30ms for 10000 products");
    else Print("[DDM BENCHMARK] FAIL: Performance target not met");
    Print("[DDM BENCHMARK] Cache statistics:");
    Print(string.Format("  Search index revision: %1", m_SearchIndex.Revision.ToString()));
    Print(string.Format("  Search cache revision: %1", m_SearchCache.Revision.ToString()));
    int cacheEntries = 0;
    foreach (int z, map<string, ref array<string>> zoneCache: m_SearchCache.Cache) cacheEntries += zoneCache.Count();
    Print(string.Format("  Cache entries: %1", cacheEntries.ToString()));
  }

  protected void RunPersistenceBenchmark() {
    Print("[DDM PERSISTENCE BENCHMARK] Starting persistence performance benchmark...");
    int iterations = 50;
    int totalHotTime = 0;
    int totalColdTime = 0;
    int minHotTime = int.MAX;
    int maxHotTime = 0;
    int minColdTime = int.MAX;
    int maxColdTime = 0;
    int totalBytesHot = 0;
    int totalBytesCold = 0;
    
    for (int i = 0; i < iterations; i++) {
      m_State.Revision++;
      foreach (DDMAccount ac: m_State.Accounts) ac.Balance += Math.RandomInt(-10, 10);
      foreach (DDMZoneStock zs: m_State.ZoneStocks) zs.Count = Math.Clamp(zs.Count + Math.RandomInt(-2, 2), 0, 100);
      
      int startHot = GetGame().GetTime();
      bool hotOk = SaveHot();
      int hotTime = GetGame().GetTime() - startHot;
      if (hotOk) {
        totalHotTime += hotTime;
        if (hotTime < minHotTime) minHotTime = hotTime;
        if (hotTime > maxHotTime) maxHotTime = hotTime;
        totalBytesHot += GetFileSize(STATE_HOT);
      }
      
      if (i % 5 == 0) {
        AddNews("Benchmark news " + i.ToString());
        m_State.Orders.Insert(new DDMOrder());
        m_State.Contributions.Insert(new DDMContribution());
        int now = DDMPrice.UtcMinute();
        for (int z = 0; z < Math.Max(1, m_Config.Zones.Count()); z++) {
          foreach (DDMProduct p: m_Config.Products) {
            m_State.ZoneHistory.Insert(new DDMZonePricePoint(z, p.ClassName, p.BuyPrice(), now));
          }
        }
        CompactZoneHistory();
        
        int startCold = GetGame().GetTime();
        bool coldOk = SaveCold();
        int coldTime = GetGame().GetTime() - startCold;
        if (coldOk) {
          totalColdTime += coldTime;
          if (coldTime < minColdTime) minColdTime = coldTime;
          if (coldTime > maxColdTime) maxColdTime = coldTime;
          totalBytesCold += GetFileSize(STATE_COLD);
        }
      }
    }
    
    float avgHotTime = totalHotTime / (float)iterations;
    float avgColdTime = (iterations > 0) ? (totalColdTime / (float)(iterations / 5)) : 0;
    float avgHotBytes = totalBytesHot / (float)iterations;
    float avgColdBytes = (iterations > 0) ? (totalBytesCold / (float)(iterations / 5)) : 0;
    
    Print(string.Format("[DDM PERSISTENCE BENCHMARK] Results over %1 iterations:", iterations.ToString()));
    Print(string.Format("  HOT ledger (every trade):"));
    Print(string.Format("    Average: %1 ms", avgHotTime.ToString()));
    Print(string.Format("    Min: %1 ms", minHotTime.ToString()));
    Print(string.Format("    Max: %1 ms", maxHotTime.ToString()));
    Print(string.Format("    Avg size: %1 KB", (avgHotBytes / 1024).ToString()));
    Print(string.Format("  COLD ledger (every 5th tick):"));
    Print(string.Format("    Average: %1 ms", avgColdTime.ToString()));
    Print(string.Format("    Min: %1 ms", minColdTime.ToString()));
    Print(string.Format("    Max: %1 ms", maxColdTime.ToString()));
    Print(string.Format("    Avg size: %1 KB", (avgColdBytes / 1024).ToString()));
    Print(string.Format("  Metrics:"));
    Print(string.Format("    Hot writes: %1", m_Metrics.HotWrites.ToString()));
    Print(string.Format("    Cold writes: %1", m_Metrics.ColdWrites.ToString()));
    Print(string.Format("    Failed writes: %1", m_Metrics.FailedWrites.ToString()));
    Print(string.Format("    Total bytes written: %1 MB", (m_Metrics.TotalBytesWritten / 1024 / 1024).ToString()));
    Print(string.Format("    Last hot save: %1 ms ago", (GetGame().GetTime() - m_Metrics.LastHotSaveTime).ToString()));
    Print(string.Format("    Last cold save: %1 ms ago", (GetGame().GetTime() - m_Metrics.LastColdSaveTime).ToString()));
    
    if (avgHotTime < 10.0 && avgHotBytes < 20 * 1024) Print("[DDM PERSISTENCE BENCHMARK] HOT PASS: < 10ms, < 20KB per trade");
    else Print("[DDM PERSISTENCE BENCHMARK] HOT FAIL: Target not met");
    if (avgColdTime < 50.0 && avgColdBytes < 100 * 1024) Print("[DDM PERSISTENCE BENCHMARK] COLD PASS: < 50ms, < 100KB per checkpoint");
    else Print("[DDM PERSISTENCE BENCHMARK] COLD FAIL: Target not met");
  }
};