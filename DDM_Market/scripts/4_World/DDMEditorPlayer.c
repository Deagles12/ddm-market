modded class PlayerBase {
 ref DDMEditorSnapshot DDMEditorSnapshotClient;
 int DDMEditorClientRevision;
 protected int m_DDMEditorRequestTime;

 void DDMEditorSend(DDMEditorRequest data) {
  ScriptRPC rpc = new ScriptRPC();
  rpc.Write(data.Op); rpc.Write(data.Id); rpc.Write(data.Revision); rpc.Write(data.Name); rpc.Write(data.Model);
  rpc.Write(data.Filter); rpc.Write(data.Category); rpc.Write(data.ClassName); rpc.Write(data.Outfit);
  rpc.Write(data.ActiveOnly); rpc.Write(data.Page); rpc.Write(data.Mode);
  rpc.Write(data.Enabled); rpc.Write(data.Buy); rpc.Write(data.Sell); rpc.Write(data.Dynamic); rpc.Write(data.Confirm);
  rpc.Write(data.BuyPrice); rpc.Write(data.SellPrice); rpc.Write(data.InitialStock); rpc.Write(data.MaxStock);
  rpc.Send(this, DDMEditorProtocol.REQUEST, true, null);
 }

 override void OnRPC(PlayerIdentity sender, int rpc_type, ParamsReadContext ctx) {
  if (rpc_type == DDMEditorProtocol.REQUEST) {
   if (!GetGame().IsServer() || !sender || !GetIdentity() || sender.GetId() != GetIdentity().GetId()) return;
   int now = GetGame().GetTime();
   if (m_DDMEditorRequestTime != 0 && now - m_DDMEditorRequestTime < 400) return;
   m_DDMEditorRequestTime = now;
   DDMEditorRequest request = new DDMEditorRequest();
   if (!ctx.Read(request.Op) || !ctx.Read(request.Id) || !ctx.Read(request.Revision) || !ctx.Read(request.Name) || !ctx.Read(request.Model)) return;
   if (!ctx.Read(request.Filter) || !ctx.Read(request.Category) || !ctx.Read(request.ClassName) || !ctx.Read(request.Outfit)) return;
   if (!ctx.Read(request.ActiveOnly) || !ctx.Read(request.Page) || !ctx.Read(request.Mode)) return;
   if (!ctx.Read(request.Enabled) || !ctx.Read(request.Buy) || !ctx.Read(request.Sell) || !ctx.Read(request.Dynamic) || !ctx.Read(request.Confirm)) return;
   if (!ctx.Read(request.BuyPrice) || !ctx.Read(request.SellPrice) || !ctx.Read(request.InitialStock) || !ctx.Read(request.MaxStock)) return;
   if (request.Op < 0 || request.Op > DDMEditorProtocol.CLASSNAME || request.Id.Length() > 48 || request.Name.Length() > 64 || request.Model.Length() > 40) return;
   if (request.ClassName.Length() > 80 || request.Filter.Length() > 64 || request.Category.Length() > 40 || request.Outfit.Length() > 480) return;
   if (request.Page < 0 || request.Page > DDMProtocol.MAX_PRODUCTS / DDMEditorProtocol.PAGE_SIZE || request.Mode < 0 || request.Mode > 2) return;
   DDMServer.Get().EditorHandle(this, sender, request);
   return;
  }
  if (rpc_type == DDMEditorProtocol.SNAPSHOT) {
   if (!GetGame().IsClient() || GetGame().GetPlayer() != this) return;
   DDMEditorSnapshot snapshot = EditorReadSnapshot(ctx);
   if (!snapshot) return;
   DDMEditorSnapshotClient = snapshot;
   DDMEditorClientRevision++;
   return;
  }
  super.OnRPC(sender, rpc_type, ctx);
 }

 protected DDMEditorSnapshot EditorReadSnapshot(ParamsReadContext ctx) {
  DDMEditorSnapshot snapshot = new DDMEditorSnapshot();
  if (!ctx.Read(snapshot.Authorized) || !ctx.Read(snapshot.Status) || snapshot.Status.Length() > 160) return null;
  if (!snapshot.Authorized) return snapshot;
  if (!ctx.Read(snapshot.Captured) || !ctx.Read(snapshot.Pending)) return null;
  if (snapshot.Captured && !ctx.Read(snapshot.Position)) return null;
  int traderCount;
  if (!ctx.Read(snapshot.Selected) || !ctx.Read(traderCount) || traderCount < 0 || traderCount > DDMEditorProtocol.MAX_TRADERS) return null;
  for (int i = 0; i < traderCount; i++) {
   DDMEditorTraderRow trader = new DDMEditorTraderRow();
   if (!ctx.Read(trader.Id) || !ctx.Read(trader.Name) || !ctx.Read(trader.Model) || !ctx.Read(trader.Position)) return null;
   if (!ctx.Read(trader.Revision) || !ctx.Read(trader.Enabled) || !ctx.Read(trader.Count) || !ctx.Read(trader.Outfit)) return null;
   snapshot.Traders.Insert(trader);
  }
  int itemCount;
  if (!ctx.Read(snapshot.Page) || !ctx.Read(snapshot.Total) || !ctx.Read(itemCount)) return null;
  if (snapshot.Total < 0 || snapshot.Total > DDMProtocol.MAX_PRODUCTS || itemCount < 0 || itemCount > DDMEditorProtocol.PAGE_SIZE) return null;
  for (int k = 0; k < itemCount; k++) {
   DDMEditorItemRow item = new DDMEditorItemRow();
   if (!ctx.Read(item.ClassName) || !ctx.Read(item.Label) || !ctx.Read(item.Category)) return null;
   if (!ctx.Read(item.BaseBuy) || !ctx.Read(item.Stock) || !ctx.Read(item.Capacity)) return null;
   if (!ctx.Read(item.Rule.Enabled) || !ctx.Read(item.Rule.Buy) || !ctx.Read(item.Rule.Sell)) return null;
   if (!ctx.Read(item.Rule.BuyPrice) || !ctx.Read(item.Rule.SellPrice) || !ctx.Read(item.Rule.InitialStock) || !ctx.Read(item.Rule.MaxStock) || !ctx.Read(item.Rule.Dynamic)) return null;
   snapshot.Items.Insert(item);
  }
  return snapshot;
 }
};
