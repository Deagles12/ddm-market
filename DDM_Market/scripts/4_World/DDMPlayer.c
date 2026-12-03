class DDMActionTrade extends ActionInteractBase {
 void DDMActionTrade() {
  m_CommandUID = DayZPlayerConstants.CMD_ACTIONMOD_INTERACTONCE;
  m_StanceMask = DayZPlayerConstants.STANCEMASK_ERECT | DayZPlayerConstants.STANCEMASK_CROUCH;
  m_Text = "Trade";
 }
 override void CreateConditionComponents() {
  m_ConditionItem = new CCINone; m_ConditionTarget = new CCTObject(2.5);
 }
 override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item) {
  if (!player || !target || !target.GetObject()) return false;
  Object actor = target.GetObject();
  return (actor.IsKindOf("DDM_TradeTerminal") || actor.IsKindOf("DDM_TraderMale") || actor.IsKindOf("DDM_TraderFemale")) && player.IsAlive() && !player.IsUnconscious();
 }
 override void OnExecuteClient(ActionData action_data) {
  if (action_data && action_data.m_Player && ActionCondition(action_data.m_Player, action_data.m_Target, null)) action_data.m_Player.DDMOpenRequested = true;
 }
};
modded class PlayerBase {
	bool DDMOpenRequested;
	override void SetActions(out TInputActionMap InputActionMap) {
		super.SetActions(InputActionMap); AddAction(DDMActionTrade, InputActionMap);
	}
	int DDMLastRequest;
	int DDMQuoteToken;
	int DDMQuoteRevision;
	int DDMQuoteTime;
	int DDMQuoteZone;
	int DDMQuoteZoneRevision;
	int DDMPage;
	int DDMSort;
	bool DDMInventoryOnly;
	string DDMFilter;
	string DDMCategory;
	ref array<string> DDMQuotedClasses = new array<string>();
	ref DDMSnapshot DDMClientSnapshot;
	int DDMClientRevision;
	
	int DDMCategoriesRev;
	int DDMBulletinRev;
	int DDMOrdersRev;
	int DDMInventoryRev;
	int DDMCatalogRev;
	int DDMLastFullSnapshotRev;
	bool DDMAwaitingDelta;
	
	void DDMRequest(int op, int token, string cls, int page, string filter, array<string> cart, int sort, bool inventoryOnly, string category, map<string, string> bundleAttachments = null) {
		ScriptRPC rpc = new ScriptRPC();
		rpc.Write(op); rpc.Write(token); rpc.Write(cls); rpc.Write(page); rpc.Write(filter); rpc.Write(sort); rpc.Write(inventoryOnly);
		int count = 0; if (cart) count = cart.Count();
		rpc.Write(count);
		if (cart) { foreach (string entry: cart) rpc.Write(entry); }
		rpc.Write(category);
		// Bundle attachments: map<slotName, attachmentClass>
		if (bundleAttachments) {
			rpc.Write(bundleAttachments.Count());
			foreach (string slotName, string attClass: bundleAttachments) {
				rpc.Write(slotName);
				rpc.Write(attClass);
			}
		} else {
			rpc.Write(0);
		}
		rpc.Send(this, DDMProtocol.REQUEST, true, null);
	}
	override void OnRPC(PlayerIdentity sender, int rpc_type, ParamsReadContext ctx) {
		if (rpc_type == DDMProtocol.REQUEST) {
			if (!GetGame().IsServer() || !sender || !GetIdentity() || sender.GetId() != GetIdentity().GetId()) return;
			int op; int token; string cls; int page; string filter;
			if (!ctx.Read(op) || !ctx.Read(token) || !ctx.Read(cls) || !ctx.Read(page) || !ctx.Read(filter) || cls.Length() > 80 || filter.Length() > 64 || page < 0 || page >= DDMProtocol.MAX_PRODUCTS) return;
			int sort; bool inventoryOnly;
			if (!ctx.Read(sort) || sort < 0 || sort > 2 || !ctx.Read(inventoryOnly)) return;
			int count;
			if (!ctx.Read(count) || count < 0 || count > DDMProtocol.MAX_CART || ((op == DDMProtocol.CART || op == DDMProtocol.SELL_BULK) && count == 0) || (op != DDMProtocol.CART && op != DDMProtocol.SELL_BULK && op != DDMProtocol.BUY_BUNDLE && count != 0)) return;
			ref array<string> cart = new array<string>();
			for (int j = 0; j < count; j++) { string entry; if (!ctx.Read(entry) || entry == "" || entry.Length() > 80) return; cart.Insert(entry); }
			string category;
			if (!ctx.Read(category) || category.Length() > 40) return;
			// Read bundle attachments for BUY_BUNDLE
			map<string, string> bundleAttachments = new map<string, string>();
			if (op == DDMProtocol.BUY_BUNDLE) {
				int attCount;
				if (!ctx.Read(attCount) || attCount < 0 || attCount > 6) return;
				for (int a = 0; a < attCount; a++) {
					string slotName; string attClass;
					if (!ctx.Read(slotName) || !ctx.Read(attClass) || slotName.Length() > 32 || attClass.Length() > 80) return;
					bundleAttachments.Set(slotName, attClass);
				}
			}
			DDMServer.Get().Handle(this, sender, op, token, cls, page, filter, cart, sort, inventoryOnly, category, bundleAttachments);
			return;
		}
   if (rpc_type == DDMProtocol.SNAPSHOT) {
    if (!GetGame().IsClient() || GetGame().GetPlayer() != this) return;
    DDMSnapshot snap = new DDMSnapshot();
    int rowCount;
    if (!ctx.Read(snap.Token) || !ctx.Read(snap.Trader) || !ctx.Read(snap.AllowBuy) || !ctx.Read(snap.AllowSell) || !ctx.Read(snap.Page) || !ctx.Read(snap.Total) || !ctx.Read(snap.Balance) || !ctx.Read(snap.Status)) return;
    if (snap.Page < 0 || snap.Total < 0 || snap.Total > DDMProtocol.MAX_PRODUCTS) return;
    if (!ctx.Read(snap.CartDelivered) || snap.CartDelivered < 0 || snap.CartDelivered > DDMProtocol.MAX_CART) return;
    if (!ctx.Read(snap.Favorites) || !ctx.Read(snap.SmartInventory) || !ctx.Read(snap.ShowDemand)) return;
    int inventoryCount; if (!ctx.Read(snap.InventoryValue) || !ctx.Read(inventoryCount) || inventoryCount < 0 || inventoryCount > DDMProtocol.MAX_INVENTORY_ROWS) return;
    for (int k = 0; k < inventoryCount; k++) { DDMInventoryRow inv = new DDMInventoryRow(); if (!ctx.Read(inv.ClassName) || !ctx.Read(inv.Label) || !ctx.Read(inv.Count) || !ctx.Read(inv.Price) || !ctx.Read(inv.Protected) || !ctx.Read(inv.Equipped) || !ctx.Read(inv.Sellable)) return; if (inv.ClassName.Length() > 80 || inv.Count < 1 || inv.Count > 10000 || inv.Sellable < 0 || inv.Sellable > inv.Count || inv.Price < 0) return; snap.Inventory.Insert(inv); }
    int orderCount;
    if (!ctx.Read(orderCount) || orderCount < 0 || orderCount > 5) return;
    for (int o = 0; o < orderCount; o++) {
     DDMOrderView order = new DDMOrderView();
     if (!ctx.Read(order.Label) || !ctx.Read(order.Target) || !ctx.Read(order.Progress) || !ctx.Read(order.Reward)) return;
     if (!ctx.Read(order.Participants) || !ctx.Read(order.Personal) || !ctx.Read(order.MinutesLeft)) return;
     if (order.Target < 1 || order.Progress < 0 || order.Progress > order.Target || order.Reward < 0) return;
     snap.Orders.Insert(order);
    }
    int bulletinCount;
    if (!ctx.Read(bulletinCount) || bulletinCount < 0 || bulletinCount > 13) return;
    for (int k2 = 0; k2 < bulletinCount; k2++) {
     string newsLine;
     if (!ctx.Read(newsLine) || newsLine.Length() > 160) return;
     snap.Bulletin.Insert(newsLine);
    }
    if (snap.InventoryValue < 0 || snap.InventoryValue > DDMProtocol.MAX_MONEY) return;
    if (!ctx.Read(rowCount) || rowCount < 0 || rowCount > DDMProtocol.MAX_ROWS) return;
    for (int i = 0; i < rowCount; i++) {
     DDMRow row = new DDMRow();
     if (!ctx.Read(row.ClassName) || !ctx.Read(row.Label) || !ctx.Read(row.Category) || !ctx.Read(row.Buy) || !ctx.Read(row.Sell) || !ctx.Read(row.Stock) || !ctx.Read(row.Capacity) || !ctx.Read(row.BaseBuy) || !ctx.Read(row.Demand) || !ctx.Read(row.Trend)) return;
     if (row.Demand < 0 || row.Demand > 10100 || row.Trend < -1 || row.Trend > 1) return;
     if (row.Capacity < 1 || row.Capacity > 10000 || row.Stock < 0 || row.Stock > row.Capacity || row.BaseBuy < 10 || row.BaseBuy > 100000) return;
     int historyCount;
     if (!ctx.Read(row.Slots) || row.Slots < 1 || row.Slots > 10000) return;
     if (!ctx.Read(row.Owned) || !ctx.Read(row.Sellable) || row.Owned < 0 || row.Sellable < 0 || row.Sellable > row.Owned) return;
     if (!ctx.Read(historyCount) || historyCount < 0 || historyCount > DDMProtocol.MAX_HISTORY) return;
     if (!ctx.Read(row.CanBuy) || !ctx.Read(row.CanSell) || !ctx.Read(row.TradeCapacity)) return;
     if (row.TradeCapacity < 1 || row.TradeCapacity > row.Capacity) return;
     if (!ctx.Read(row.BuyFloor) || !ctx.Read(row.BuyCeiling) || !ctx.Read(row.StableBuy) || !ctx.Read(row.RequestedByOrder)) return;
     if (row.BuyFloor < 2 || row.BuyCeiling < row.BuyFloor || row.BuyCeiling > DDMProtocol.MAX_PRICE) return;
     for (int h = 0; h < historyCount; h++) {
      int historicalPrice;
      if (!ctx.Read(historicalPrice) || historicalPrice < 1 || historicalPrice > DDMProtocol.MAX_PRICE) return;
      row.History.Insert(historicalPrice);
     }
     snap.Rows.Insert(row);
    }
    int categoryCount;
    if (!ctx.Read(categoryCount) || categoryCount < 0 || categoryCount > DDMProtocol.MAX_CATEGORIES) return;
    for (int c = 0; c < categoryCount; c++) {
     string categoryName;
     if (!ctx.Read(categoryName) || categoryName == "" || categoryName.Length() > 40) return;
     snap.Categories.Insert(categoryName);
    }
    DDMClientSnapshot = snap; DDMClientRevision++;
    DDMLastFullSnapshotRev = 0;
    DDMCategoriesRev = snap.Categories.Count() > 0 ? 1 : 0;
    DDMBulletinRev = snap.Bulletin.Count() > 0 ? 1 : 0;
    DDMOrdersRev = snap.Orders.Count() > 0 ? 1 : 0;
    DDMInventoryRev = snap.Inventory.Count() > 0 ? 1 : 0;
    DDMCatalogRev = 0;
    DDMAwaitingDelta = false;
    return;
   }
   if (rpc_type == DDMProtocol.SNAPSHOT_DELTA) {
    if (!GetGame().IsClient() || GetGame().GetPlayer() != this) return;
    DDMDeltaSnapshot delta = new DDMDeltaSnapshot();
    if (!ctx.Read(delta.Token) || !ctx.Read(delta.FullSnapshot) || !ctx.Read(delta.Page) || !ctx.Read(delta.Total) || !ctx.Read(delta.Balance) || !ctx.Read(delta.Status)) return;
    if (!ctx.Read(delta.CartDelivered) || !ctx.Read(delta.InventoryValue) || !ctx.Read(delta.Demand) || !ctx.Read(delta.Trend)) return;
    
    int changedCount;
    if (!ctx.Read(changedCount) || changedCount < 0 || changedCount > DDMProtocol.MAX_ROWS) return;
    for (int i = 0; i < changedCount; i++) {
     DDMDynamicRowDelta rowDelta = new DDMDynamicRowDelta();
     if (!ctx.Read(rowDelta.ClassName) || !ctx.Read(rowDelta.Buy) || !ctx.Read(rowDelta.Sell) || !ctx.Read(rowDelta.Stock) || !ctx.Read(rowDelta.Demand) || !ctx.Read(rowDelta.Trend) || !ctx.Read(rowDelta.Owned) || !ctx.Read(rowDelta.Sellable) || !ctx.Read(rowDelta.CanBuy) || !ctx.Read(rowDelta.CanSell) || !ctx.Read(rowDelta.TradeCapacity) || !ctx.Read(rowDelta.RequestedByOrder)) return;
     delta.ChangedRows.Insert(rowDelta);
    }
    
    int newCount;
    if (!ctx.Read(newCount) || newCount < 0 || newCount > DDMProtocol.MAX_PRODUCTS) return;
    for (int n = 0; n < newCount; n++) {
     string newClass;
     if (!ctx.Read(newClass) || newClass.Length() > 80) return;
     delta.NewClasses.Insert(newClass);
    }
    
    int removedCount;
    if (!ctx.Read(removedCount) || removedCount < 0 || removedCount > DDMProtocol.MAX_PRODUCTS) return;
    for (int r = 0; r < removedCount; r++) {
     string removedClass;
     if (!ctx.Read(removedClass) || removedClass.Length() > 80) return;
     delta.RemovedClasses.Insert(removedClass);
    }
    
    int invCount;
    if (!ctx.Read(invCount) || invCount < 0 || invCount > DDMProtocol.MAX_INVENTORY_ROWS) return;
    for (int inv = 0; inv < invCount; inv++) {
     DDMInventoryRow invRow = new DDMInventoryRow();
     if (!ctx.Read(invRow.ClassName) || !ctx.Read(invRow.Label) || !ctx.Read(invRow.Count) || !ctx.Read(invRow.Price) || !ctx.Read(invRow.Protected) || !ctx.Read(invRow.Equipped) || !ctx.Read(invRow.Sellable)) return;
     delta.Inventory.Insert(invRow);
    }
    
    int orderCount;
    if (!ctx.Read(orderCount) || orderCount < 0 || orderCount > 5) return;
    for (int o = 0; o < orderCount; o++) {
     DDMOrderView order = new DDMOrderView();
     if (!ctx.Read(order.Label) || !ctx.Read(order.Target) || !ctx.Read(order.Progress) || !ctx.Read(order.Reward)) return;
     if (!ctx.Read(order.Participants) || !ctx.Read(order.Personal) || !ctx.Read(order.MinutesLeft)) return;
     delta.Orders.Insert(order);
    }
    
    int bulletinCount;
    if (!ctx.Read(bulletinCount) || bulletinCount < 0 || bulletinCount > 13) return;
    for (int b = 0; b < bulletinCount; b++) {
     string newsLine;
     if (!ctx.Read(newsLine) || newsLine.Length() > 160) return;
     delta.Bulletin.Insert(newsLine);
    }
    
    int catCount;
    if (!ctx.Read(catCount) || catCount < 0 || catCount > DDMProtocol.MAX_CATEGORIES) return;
    for (int c = 0; c < catCount; c++) {
     string catName;
     if (!ctx.Read(catName) || catName.Length() > 40) return;
     delta.Categories.Insert(catName);
    }
    
     if (!ctx.Read(delta.CategoriesRev) || !ctx.Read(delta.BulletinRev) || !ctx.Read(delta.OrdersRev) || !ctx.Read(delta.InventoryRev) || !ctx.Read(delta.CatalogRev)) return;
     
     if (!DDMClientSnapshot) return;
     DDMClientSnapshot.Token = delta.Token;
     DDMClientSnapshot.Page = delta.Page;
     DDMClientSnapshot.Total = delta.Total;
     DDMClientSnapshot.Balance = delta.Balance;
     DDMClientSnapshot.Status = delta.Status;
     DDMClientSnapshot.CartDelivered = delta.CartDelivered;
     DDMClientSnapshot.InventoryValue = delta.InventoryValue;
     DDMClientSnapshot.Demand = delta.Demand;
     DDMClientSnapshot.Trend = delta.Trend;
     
     foreach (DDMDynamicRowDelta rowDelta: delta.ChangedRows) {
      foreach (DDMRow existing: DDMClientSnapshot.Rows) {
       if (existing.ClassName == rowDelta.ClassName) {
        existing.Buy = rowDelta.Buy;
        existing.Sell = rowDelta.Sell;
        existing.Stock = rowDelta.Stock;
        existing.Demand = rowDelta.Demand;
        existing.Trend = rowDelta.Trend;
        existing.Owned = rowDelta.Owned;
        existing.Sellable = rowDelta.Sellable;
        existing.CanBuy = rowDelta.CanBuy;
        existing.CanSell = rowDelta.CanSell;
        existing.TradeCapacity = rowDelta.TradeCapacity;
        existing.RequestedByOrder = rowDelta.RequestedByOrder;
        break;
       }
      }
     }
     
     foreach (string newClass: delta.NewClasses) {
      DDMProduct product = DDMServer.Get().FindProduct(newClass);
      if (product) {
       DDMRow row = new DDMRow();
       row.ClassName = product.ClassName;
       row.Label = product.Label;
       row.Category = product.Category;
       row.BaseBuy = product.BaseBuy;
       row.Slots = product.Slots;
       row.Capacity = product.Capacity;
       row.BuyFloor = product.BuyFloor();
       row.BuyCeiling = product.BuyCeiling();
       row.StableBuy = product.Pricing != null;
       DDMClientSnapshot.Rows.Insert(row);
      }
     }
     
     foreach (string removedClass: delta.RemovedClasses) {
      for (int i = DDMClientSnapshot.Rows.Count() - 1; i >= 0; i--) {
       if (DDMClientSnapshot.Rows[i].ClassName == removedClass) {
        DDMClientSnapshot.Rows.RemoveOrdered(i);
        break;
       }
      }
     }
     
     if (delta.Inventory.Count() > 0) {
      DDMClientSnapshot.Inventory = delta.Inventory;
     }
     if (delta.Orders.Count() > 0) {
      DDMClientSnapshot.Orders = delta.Orders;
     }
     if (delta.Bulletin.Count() > 0) {
      DDMClientSnapshot.Bulletin = delta.Bulletin;
     }
     if (delta.Categories.Count() > 0) {
      DDMClientSnapshot.Categories = delta.Categories;
     }
     
     DDMCategoriesRev = delta.CategoriesRev;
     DDMBulletinRev = delta.BulletinRev;
     DDMOrdersRev = delta.OrdersRev;
     DDMInventoryRev = delta.InventoryRev;
     DDMCatalogRev = delta.CatalogRev;
     DDMAwaitingDelta = false;
     DDMClientRevision++;
     return;
   }
  super.OnRPC(sender, rpc_type, ctx);
 }
};
