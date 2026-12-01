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
 int DDMPage;
 string DDMFilter;
 ref array<string> DDMQuotedClasses = new array<string>();
 ref DDMSnapshot DDMClientSnapshot;
 int DDMClientRevision;
 void DDMRequest(int op, int token, string cls, int page, string filter, array<string> cart = null) {
  ScriptRPC rpc = new ScriptRPC();
  rpc.Write(op); rpc.Write(token); rpc.Write(cls); rpc.Write(page); rpc.Write(filter);
  int count = 0; if (cart) count = cart.Count();
  rpc.Write(count);
  if (cart) { foreach (string entry: cart) rpc.Write(entry); }
  rpc.Send(this, DDMProtocol.REQUEST, true, null);
 }
 override void OnRPC(PlayerIdentity sender, int rpc_type, ParamsReadContext ctx) {
  if (rpc_type == DDMProtocol.REQUEST) {
   if (!GetGame().IsServer() || !sender || !GetIdentity() || sender.GetId() != GetIdentity().GetId()) return;
   int op; int token; string cls; int page; string filter;
   if (!ctx.Read(op) || !ctx.Read(token) || !ctx.Read(cls) || !ctx.Read(page) || !ctx.Read(filter) || cls.Length() > 80 || filter.Length() > 64 || page < 0 || page >= DDMProtocol.MAX_PRODUCTS) return;
   int count;
   if (!ctx.Read(count) || count < 0 || count > DDMProtocol.MAX_CART || (op == DDMProtocol.CART && count == 0) || (op != DDMProtocol.CART && count != 0)) return;
   ref array<string> cart = new array<string>();
   for (int j = 0; j < count; j++) { string entry; if (!ctx.Read(entry) || entry == "" || entry.Length() > 80) return; cart.Insert(entry); }
   DDMServer.Get().Handle(this, sender, op, token, cls, page, filter, cart);
   return;
  }
  if (rpc_type == DDMProtocol.SNAPSHOT) {
   if (!GetGame().IsClient() || GetGame().GetPlayer() != this) return;
   DDMSnapshot snap = new DDMSnapshot();
   int count;
   if (!ctx.Read(snap.Token) || !ctx.Read(snap.Trader) || !ctx.Read(snap.AllowBuy) || !ctx.Read(snap.AllowSell) || !ctx.Read(snap.Page) || !ctx.Read(snap.Total) || !ctx.Read(snap.Balance) || !ctx.Read(snap.Status) || !ctx.Read(count)) return;
   if (snap.Page < 0 || snap.Total < 0 || snap.Total > DDMProtocol.MAX_PRODUCTS || count < 0 || count > DDMProtocol.MAX_ROWS) return;
   for (int i = 0; i < count; i++) {
    DDMRow row = new DDMRow();
    if (!ctx.Read(row.ClassName) || !ctx.Read(row.Label) || !ctx.Read(row.Category) || !ctx.Read(row.Buy) || !ctx.Read(row.Sell) || !ctx.Read(row.Stock) || !ctx.Read(row.Capacity) || !ctx.Read(row.BaseBuy) || row.Capacity < 1 || row.Capacity > 10000 || row.Stock < 0 || row.Stock > row.Capacity || row.BaseBuy < 10 || row.BaseBuy > 100000) return;
    snap.Rows.Insert(row);
   }
   DDMClientSnapshot = snap; DDMClientRevision++;
   return;
  }
  super.OnRPC(sender, rpc_type, ctx);
 }
};
