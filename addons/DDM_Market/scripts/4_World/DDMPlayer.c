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
 void DDMRequest(int op, int token, string cls, int page, string filter, array<string> cart, int sort, bool inventoryOnly, string category) {
  ScriptRPC rpc = new ScriptRPC();
  rpc.Write(op); rpc.Write(token); rpc.Write(cls); rpc.Write(page); rpc.Write(filter); rpc.Write(sort); rpc.Write(inventoryOnly);
  int count = 0; if (cart) count = cart.Count();
  rpc.Write(count);
  if (cart) { foreach (string entry: cart) rpc.Write(entry); }
  rpc.Write(category);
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
   if (!ctx.Read(count) || count < 0 || count > DDMProtocol.MAX_CART || ((op == DDMProtocol.CART || op == DDMProtocol.SELL_BULK) && count == 0) || (op != DDMProtocol.CART && op != DDMProtocol.SELL_BULK && count != 0)) return;
   ref array<string> cart = new array<string>();
   for (int j = 0; j < count; j++) { string entry; if (!ctx.Read(entry) || entry == "" || entry.Length() > 80) return; cart.Insert(entry); }
   string category;
   if (!ctx.Read(category) || category.Length() > 40) return;
   DDMServer.Get().Handle(this, sender, op, token, cls, page, filter, cart, sort, inventoryOnly, category);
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
   return;
  }
  super.OnRPC(sender, rpc_type, ctx);
 }
};
