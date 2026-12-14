// One owning envelope retains counted RPC entries until synchronous dispatch finishes.
class DDMTradePayload {
 int BundleCeiling;
 ref array<string> Entries = new array<string>();
 ref map<string, string> Attachments = new map<string, string>();
};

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
	ref map<string, int> DDMSaleCounts = new map<string, int>();
	ref map<string, int> DDMSaleTotals = new map<string, int>();
	ref DDMSnapshot DDMClientSnapshot;
	int DDMClientRevision;
	// Refresh has no approval token. Negative values correlate only catalog reads.
	protected int DDMReadSequence;
	protected string DDMExpectedRead;
	protected bool DDMTaggedServer;
	
	int DDMCategoriesRev;
	int DDMBulletinRev;
	int DDMOrdersRev;
	int DDMInventoryRev;
	int DDMCatalogRev;
	int DDMLastFullSnapshotRev;
	bool DDMAwaitingDelta;
	
	void DDMRequest(int op, int token, string cls, int page, string filter, array<string> cart, int sort, bool inventoryOnly, string category, map<string, string> bundleAttachments = null, int approvedBundle = 0) {
		ScriptRPC rpc = new ScriptRPC();
		DDMExpectedRead = "";
		if (op == DDMProtocol.REFRESH) {
			DDMReadSequence++;
			if (DDMReadSequence <= 0) DDMReadSequence = 1;
			token = -DDMReadSequence;
			DDMExpectedRead = "DDM:R" + token.ToString();
		}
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
		if (op == DDMProtocol.BUY_BUNDLE) rpc.Write(approvedBundle);
		rpc.Send(this, DDMProtocol.REQUEST, true, null);
	}
	override void OnRPC(PlayerIdentity sender, int rpc_type, ParamsReadContext ctx) {
		if (rpc_type == DDMProtocol.REQUEST) {
			if (!GetGame().IsServer() || !sender || !GetIdentity() || sender.GetId() != GetIdentity().GetId()) return;
			int op; int token; string cls; int page; string filter;
			if (!ctx.Read(op) || !ctx.Read(token) || !ctx.Read(cls) || !ctx.Read(page) || !ctx.Read(filter) || cls.Length() > 80 || filter.Length() > 64 || page < 0 || page >= DDMProtocol.MAX_PRODUCTS) return;
			int sort; bool inventoryOnly;
			if (!ctx.Read(sort) || sort < 0 || sort > 2 || !ctx.Read(inventoryOnly)) return;
			int wireCount = 0;
			if (!ctx.Read(wireCount)) return;
			if (wireCount < 0) return;
			if (wireCount > DDMProtocol.MAX_CART) return;
			bool needsEntries = op == DDMProtocol.CART || op == DDMProtocol.SELL_BULK;
			if (needsEntries && wireCount == 0) return;
			if (!needsEntries && wireCount != 0) return;

			ref array<string> decodedEntries = new array<string>();
			int itemIndex = 0;
			while (itemIndex < wireCount) {
				string decodedClass = "";
				if (!ctx.Read(decodedClass)) return;
				if (decodedClass == "") return;
				if (decodedClass.Length() > 80) return;
				decodedEntries.Insert(decodedClass);
				itemIndex++;
			}
			DDMTradePayload payload = new DDMTradePayload();
			payload.Entries = decodedEntries;
			string category;
			if (!ctx.Read(category) || category.Length() > 40) return;
			// Read bundle attachments for BUY_BUNDLE
			if (payload.Entries.Count() != wireCount) return;
			if (op == DDMProtocol.BUY_BUNDLE) {
				int attCount;
				if (!ctx.Read(attCount) || attCount < 1 || attCount > 6 || wireCount != 0) return;
				for (int a = 0; a < attCount; a++) {
					string slotName; string attClass;
					if (!ctx.Read(slotName) || !ctx.Read(attClass) || slotName.Length() > 32 || attClass.Length() > 80) return;
					if (slotName == "" || attClass == "" || payload.Attachments.Contains(slotName)) return;
					payload.Attachments.Set(slotName, attClass);
				}
				if (!ctx.Read(payload.BundleCeiling) || payload.BundleCeiling < 1 || payload.BundleCeiling > DDMProtocol.MAX_MONEY) return;
			}
			DDMServer.Get().Handle(this, sender, payload, op, token, cls, page, filter, sort, inventoryOnly, category);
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
     if (!ctx.Read(row.SellAllCount) || !ctx.Read(row.SellAllTotal)) return;
     if (row.SellAllCount < 0 || row.SellAllCount > DDMProtocol.MAX_SELL_ALL || row.SellAllCount > row.Sellable || row.SellAllTotal < 0 || row.SellAllTotal > DDMProtocol.MAX_MONEY) return;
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
    // Match before committing a client revision, including across menu reopen.
    // Legacy servers return an empty status on refresh. No new wire fields.
    if (snap.Status.IndexOf("DDM:R-") == 0) {
     if (snap.Status != DDMExpectedRead) return;
     DDMTaggedServer = true;
     snap.Status = "";
    } else if (snap.Token > 0 && DDMExpectedRead != "" && (DDMTaggedServer || snap.Status != "")) return;
    DDMExpectedRead = "";
    DDMClientSnapshot = snap; DDMClientRevision++;
    DDMLastFullSnapshotRev = 0;
    if (snap.Categories.Count() > 0) DDMCategoriesRev = 1; else DDMCategoriesRev = 0;
    if (snap.Bulletin.Count() > 0) DDMBulletinRev = 1; else DDMBulletinRev = 0;
    if (snap.Orders.Count() > 0) DDMOrdersRev = 1; else DDMOrdersRev = 0;
    if (snap.Inventory.Count() > 0) DDMInventoryRev = 1; else DDMInventoryRev = 0;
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
    for (int i2 = 0; i2 < changedCount; i2++) {
     DDMDynamicRowDelta rowDelta = new DDMDynamicRowDelta();
     if (!ctx.Read(rowDelta.ClassName) || !ctx.Read(rowDelta.Buy) || !ctx.Read(rowDelta.Sell) || !ctx.Read(rowDelta.Stock) || !ctx.Read(rowDelta.Demand) || !ctx.Read(rowDelta.Trend) || !ctx.Read(rowDelta.Owned) || !ctx.Read(rowDelta.Sellable) || !ctx.Read(rowDelta.CanBuy) || !ctx.Read(rowDelta.CanSell) || !ctx.Read(rowDelta.TradeCapacity) || !ctx.Read(rowDelta.RequestedByOrder)) return;
     if (!ctx.Read(rowDelta.SellAllCount) || !ctx.Read(rowDelta.SellAllTotal)) return;
     if (rowDelta.SellAllCount < 0 || rowDelta.SellAllCount > DDMProtocol.MAX_SELL_ALL || rowDelta.SellAllCount > rowDelta.Sellable || rowDelta.SellAllTotal < 0 || rowDelta.SellAllTotal > DDMProtocol.MAX_MONEY) return;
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
    for (int inv2 = 0; inv2 < invCount; inv2++) {
     DDMInventoryRow invRow = new DDMInventoryRow();
     if (!ctx.Read(invRow.ClassName) || !ctx.Read(invRow.Label) || !ctx.Read(invRow.Count) || !ctx.Read(invRow.Price) || !ctx.Read(invRow.Protected) || !ctx.Read(invRow.Equipped) || !ctx.Read(invRow.Sellable)) return;
     delta.Inventory.Insert(invRow);
    }
    
    int orderCount2;
    if (!ctx.Read(orderCount2) || orderCount2 < 0 || orderCount2 > 5) return;
    for (int o2 = 0; o2 < orderCount2; o2++) {
     DDMOrderView order2 = new DDMOrderView();
     if (!ctx.Read(order2.Label) || !ctx.Read(order2.Target) || !ctx.Read(order2.Progress) || !ctx.Read(order2.Reward)) return;
     if (!ctx.Read(order2.Participants) || !ctx.Read(order2.Personal) || !ctx.Read(order2.MinutesLeft)) return;
     delta.Orders.Insert(order2);
    }
    
    int bulletinCount2;
    if (!ctx.Read(bulletinCount2) || bulletinCount2 < 0 || bulletinCount2 > 13) return;
    for (int b = 0; b < bulletinCount2; b++) {
     string newsLine2;
     if (!ctx.Read(newsLine2) || newsLine2.Length() > 160) return;
     delta.Bulletin.Insert(newsLine2);
    }
    
    int catCount;
    if (!ctx.Read(catCount) || catCount < 0 || catCount > DDMProtocol.MAX_CATEGORIES) return;
    for (int c2 = 0; c2 < catCount; c2++) {
     string catName2;
     if (!ctx.Read(catName2) || catName2.Length() > 40) return;
     delta.Categories.Insert(catName2);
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
     
     foreach (DDMDynamicRowDelta rowDelta2: delta.ChangedRows) {
      foreach (DDMRow existing: DDMClientSnapshot.Rows) {
       if (existing.ClassName == rowDelta2.ClassName) {
        existing.Buy = rowDelta2.Buy;
        existing.Sell = rowDelta2.Sell;
        existing.Stock = rowDelta2.Stock;
        existing.Demand = rowDelta2.Demand;
        existing.Trend = rowDelta2.Trend;
        existing.Owned = rowDelta2.Owned;
        existing.Sellable = rowDelta2.Sellable;
        existing.SellAllCount = rowDelta2.SellAllCount;
        existing.SellAllTotal = rowDelta2.SellAllTotal;
        existing.CanBuy = rowDelta2.CanBuy;
        existing.CanSell = rowDelta2.CanSell;
        existing.TradeCapacity = rowDelta2.TradeCapacity;
        existing.RequestedByOrder = rowDelta2.RequestedByOrder;
        break;
       }
      }
     }
     
     foreach (string newClass2: delta.NewClasses) {
      DDMProduct product = DDMServer.Get().FindProduct(newClass2);
      if (product) {
       DDMRow row2 = new DDMRow();
       row2.ClassName = product.ClassName;
       row2.Label = product.Label;
       row2.Category = product.Category;
       row2.BaseBuy = product.BaseBuy;
       row2.Slots = product.Slots;
       row2.Capacity = product.Capacity;
       row2.BuyFloor = product.BuyFloor();
       row2.BuyCeiling = product.BuyCeiling();
       row2.StableBuy = product.Pricing != null;
       DDMClientSnapshot.Rows.Insert(row2);
      }
     }
     
     foreach (string removedClass2: delta.RemovedClasses) {
      for (int i3 = DDMClientSnapshot.Rows.Count() - 1; i3 >= 0; i3--) {
       if (DDMClientSnapshot.Rows[i3].ClassName == removedClass2) {
        DDMClientSnapshot.Rows.RemoveOrdered(i3);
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
