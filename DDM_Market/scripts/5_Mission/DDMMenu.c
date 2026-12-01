class DDMMenu extends UIScriptedMenu {
 protected TextListboxWidget m_List;
 protected ref array<string> m_Cart = new array<string>();
 protected TextWidget m_CartSummary;
 protected ButtonWidget m_CartAdd;
 protected ButtonWidget m_CartClear;
 protected ButtonWidget m_CartCheckout;
 protected EditBoxWidget m_Search;
 protected TextWidget m_Balance;
 protected TextWidget m_Status;
 protected TextWidget m_Detail;
 protected ButtonWidget m_Buy;
 protected ButtonWidget m_Sell;
 protected ref array<int> m_Visible = new array<int>();
 protected ref DDMSnapshot m_Snapshot;
 protected int m_Revision;
 protected int m_LastRequest;
 protected bool m_Waiting;
 protected string m_Filter;
 protected string m_SentFilter;
 protected int m_Page;
 protected int m_FilterChanged;
 protected TextWidget m_PageLabel;
 protected TextWidget m_Title;
 protected ItemPreviewWidget m_Preview;
 protected EntityAI m_PreviewEntity;
 protected string m_PreviewClass;
 protected ButtonWidget m_PreviewButton;
 protected string m_SelectedClass;
 override Widget Init() {
  layoutRoot = GetGame().GetWorkspace().CreateWidgets("DDM_Market/gui/market.layout");
  if (!layoutRoot) return null;
  m_CartSummary = TextWidget.Cast(layoutRoot.FindAnyWidget("CartSummary"));
  m_CartAdd = ButtonWidget.Cast(layoutRoot.FindAnyWidget("CartAdd"));
  m_CartClear = ButtonWidget.Cast(layoutRoot.FindAnyWidget("CartClear"));
  m_CartCheckout = ButtonWidget.Cast(layoutRoot.FindAnyWidget("CartCheckout"));
  m_Title = TextWidget.Cast(layoutRoot.FindAnyWidget("Title"));
  m_Preview = ItemPreviewWidget.Cast(layoutRoot.FindAnyWidget("Preview"));
  m_PreviewButton = ButtonWidget.Cast(layoutRoot.FindAnyWidget("PreviewButton"));
  m_PageLabel = TextWidget.Cast(layoutRoot.FindAnyWidget("PageLabel"));
  m_List = TextListboxWidget.Cast(layoutRoot.FindAnyWidget("Catalog"));
  m_Search = EditBoxWidget.Cast(layoutRoot.FindAnyWidget("Search"));
  m_Balance = TextWidget.Cast(layoutRoot.FindAnyWidget("Balance"));
  m_Status = TextWidget.Cast(layoutRoot.FindAnyWidget("Status"));
  m_Detail = TextWidget.Cast(layoutRoot.FindAnyWidget("Detail"));
  m_Buy = ButtonWidget.Cast(layoutRoot.FindAnyWidget("Buy"));
  m_Sell = ButtonWidget.Cast(layoutRoot.FindAnyWidget("Sell"));
  return layoutRoot;
 }
 override void OnShow() {
  super.OnShow();
  PlayerBase p = PlayerBase.Cast(GetGame().GetPlayer());
  if (p) m_Revision = p.DDMClientRevision;
  Send(DDMProtocol.REFRESH, "");
 }
 override void OnHide() {
  ClearPreview(); m_Cart.Clear();
  super.OnHide();
 }
 void ~DDMMenu() { ClearPreview(); }
 protected void ClearPreview() {
  if (m_Preview && m_PreviewEntity) m_Preview.SetItem(null);
  if (m_PreviewEntity && GetGame()) GetGame().ObjectDelete(m_PreviewEntity);
  m_PreviewEntity = null; m_PreviewClass = "";
 }
 protected void ShowPreview(DDMRow row) {
  ClearPreview();
  if (!row || !m_Preview || !GetGame().IsClient()) return;
  if (!GetGame().IsKindOf(row.ClassName, "Inventory_Base")) return;
  bool previous = DayZGame.m_IsPreviewSpawn;
  DayZGame.m_IsPreviewSpawn = true;
  Object previewObject = GetGame().CreateObjectEx(row.ClassName, "0 0 0", ECE_LOCAL | ECE_CREATEPHYSICS | ECE_TRACE);
  DayZGame.m_IsPreviewSpawn = previous;
  m_PreviewEntity = EntityAI.Cast(previewObject);
  if (!m_PreviewEntity) { if (previewObject) GetGame().ObjectDelete(previewObject); m_Status.SetText("Preview unavailable."); return; }
  dBodyDestroy(m_PreviewEntity);
  m_PreviewEntity.DisableSimulation(true);
  m_PreviewEntity.SetAllowDamage(false);
  m_Preview.SetItem(m_PreviewEntity);
  m_PreviewClass = row.ClassName;
 }
 protected void Send(int op, string cls) {
  if (!m_Status || !m_Buy || !m_Sell) return;
  PlayerBase p = PlayerBase.Cast(GetGame().GetPlayer());
  if (!p) return;
  int now = GetGame().GetTime();
  if (m_LastRequest != 0 && now - m_LastRequest < 500) return;
  int token = 0;
  if (m_Snapshot) token = m_Snapshot.Token;
  ClearPreview();
  m_LastRequest = now; m_Waiting = true;
  m_Status.SetText("Waiting for server...");
  m_Buy.Enable(false); m_Sell.Enable(false);
  m_SentFilter = m_Filter;
  if (op == DDMProtocol.CART) p.DDMRequest(op, token, cls, m_Page, m_Filter, m_Cart);
  else p.DDMRequest(op, token, cls, m_Page, m_Filter);
  m_Cart.Clear();
 }
 override void Update(float timeslice) {
  super.Update(timeslice);
  if (!m_List || !m_Search || !m_Status) return;
  PlayerBase p = PlayerBase.Cast(GetGame().GetPlayer());
  if (!p || !p.IsAlive() || p.IsUnconscious()) { Close(); return; }
  if (GetUApi().GetInputByID(UAUIBack).LocalPress()) { Close(); return; }
  if (p.DDMClientRevision != m_Revision) {
   m_Revision = p.DDMClientRevision; m_Snapshot = p.DDMClientSnapshot; m_Waiting = false; m_Cart.Clear();
   if (m_Snapshot) {
    m_Page = m_Snapshot.Page;
    int pages = 1;
    if (m_Snapshot.Total > 0) pages = (m_Snapshot.Total - 1) / DDMProtocol.MAX_ROWS + 1;
    if (m_PageLabel) m_PageLabel.SetText(string.Format("PAGE %1 / %2 | %3 items", m_Page + 1, pages, m_Snapshot.Total));
    m_Status.SetText(m_Snapshot.Status);
    if (m_Title) m_Title.SetText("MARKET / " + m_Snapshot.Trader);
    if (m_Snapshot.Token > 0) m_Balance.SetText("CREDITS  " + m_Snapshot.Balance.ToString());
    else m_Balance.SetText("CREDITS  --");
   }
   Rebuild();
  }
  if (m_Waiting && GetGame().GetTime() - m_LastRequest > 5000) {
   m_Waiting = false; m_Snapshot = null; Rebuild(); m_Balance.SetText("CREDITS --"); if (m_PageLabel) m_PageLabel.SetText("NO DATA"); m_Status.SetText("No reply. Press Refresh.");
  }
  string filter = m_Search.GetText();
  filter.ToLower();
  if (filter.Length() > 64) filter = filter.Substring(0, 64);
  if (filter != m_Filter) { m_Filter = filter; m_FilterChanged = GetGame().GetTime(); }
  if (!m_Waiting && m_Filter != m_SentFilter && GetGame().GetTime() - m_FilterChanged >= 550) { m_Page = 0; Send(DDMProtocol.REFRESH, ""); }
  Detail();
  UpdateCart();
 }
 protected int CartCount(string cls) {
  int n = 0; foreach (string entry: m_Cart) { if (entry == cls) n++; } return n;
 }
 protected int CartTotal() {
  if (!m_Snapshot) return 0;
  int total = 0;
  foreach (DDMRow row: m_Snapshot.Rows) {
   int count = CartCount(row.ClassName);
   for (int i = 0; i < count; i++) total += DDMPrice.At(row.BaseBuy, row.Stock - i, row.Capacity);
  }
  return total;
 }
 protected void UpdateCart() {
  if (!m_CartSummary || !m_CartAdd || !m_CartClear || !m_CartCheckout) return;
  bool active = !m_Waiting && m_Filter == m_SentFilter && m_Snapshot && m_Snapshot.Token > 0 && m_Snapshot.AllowBuy;
  DDMRow row = Selected();
  int total = CartTotal();
  string contents = "";
  if (m_Snapshot) {
   foreach (DDMRow item: m_Snapshot.Rows) {
    int n = CartCount(item.ClassName);
    if (n > 0) contents += item.Label + " x" + n.ToString() + "; ";
   }
  }
  m_CartSummary.SetText(string.Format("BASKET %1/%2 | %3 CR | %4", m_Cart.Count(), DDMProtocol.MAX_CART, total, contents));
  m_CartAdd.Enable(active && row && m_Cart.Count() < DDMProtocol.MAX_CART && CartCount(row.ClassName) < row.Stock);
  m_CartClear.Enable(!m_Waiting && m_Cart.Count() > 0);
  m_CartCheckout.Enable(active && m_Cart.Count() > 0 && total <= m_Snapshot.Balance);
 }
 protected DDMRow Selected() {
  int index = m_List.GetSelectedRow();
  if (!m_Snapshot || index < 0 || index >= m_Visible.Count()) return null;
  return m_Snapshot.Rows[m_Visible[index]];
 }
 protected void Rebuild() {
  if (!m_List) return;
  m_List.ClearItems(); m_Visible.Clear();
  int selected = 0;
  if (!m_Snapshot) return;
  for (int i = 0; i < m_Snapshot.Rows.Count(); i++) {
   DDMRow r = m_Snapshot.Rows[i];
   if (r.ClassName == m_SelectedClass) selected = m_Visible.Count();
   m_Visible.Insert(i);
   m_List.AddItem(string.Format("%1    |    BUY %2    |    SELL %3    |    STOCK %4/%5", r.Label + " [" + r.Category + "]", r.Buy, r.Sell, r.Stock, r.Capacity), null, 0);
  }
  if (m_Visible.Count() > 0) m_List.SelectRow(selected);
 }
 protected void Detail() {
  if (!m_Detail || !m_Buy || !m_Sell) return;
  DDMRow r = Selected();
  if (!r) { ClearPreview(); if (m_PreviewButton) m_PreviewButton.Enable(false); m_Detail.SetText("Select an item"); m_Buy.Enable(false); m_Sell.Enable(false); return; }
  if (m_PreviewClass != "" && m_PreviewClass != r.ClassName) ClearPreview();
  m_SelectedClass = r.ClassName;
  m_Detail.SetText(r.Label + "  |  " + r.ClassName);
  bool active = !m_Waiting && m_Filter == m_SentFilter && m_Snapshot.Token > 0;
  if (m_PreviewButton) m_PreviewButton.Enable(active);
  m_Buy.Enable(active && m_Snapshot.AllowBuy && r.Stock > 0 && m_Snapshot.Balance >= r.Buy);
  PlayerBase player = PlayerBase.Cast(GetGame().GetPlayer());
  ItemBase held = null;
  if (player) held = ItemBase.Cast(player.GetItemInHands());
  bool validHands = held && held.GetType() == r.ClassName && held.GetHealthLevel() == GameConstants.STATE_PRISTINE;
  m_Sell.Enable(active && m_Snapshot.AllowSell && validHands && r.Stock < r.Capacity);
 }
 override bool OnClick(Widget w, int x, int y, int button) {
  if (!w) return false;
  string name = w.GetName();
  if (name == "Close") { Close(); return true; }
  if (GetGame().GetTime() - m_LastRequest < 500) return true;
  if (name == "Prev" && !m_Waiting && m_Snapshot && m_Page > 0) { m_Page--; Send(DDMProtocol.REFRESH, ""); return true; }
  if (name == "Next" && !m_Waiting && m_Snapshot && (m_Page + 1) * DDMProtocol.MAX_ROWS < m_Snapshot.Total) { m_Page++; Send(DDMProtocol.REFRESH, ""); return true; }
  if (name == "Refresh" && !m_Waiting) { Send(DDMProtocol.REFRESH, ""); return true; }
  if (name == "CartClear" && !m_Waiting) { m_Cart.Clear(); return true; }
  DDMRow r = Selected();
  if (name == "CartCheckout" && !m_Waiting && m_Filter == m_SentFilter && m_Snapshot && m_Snapshot.Token > 0 && m_Snapshot.AllowBuy && m_Cart.Count() > 0 && CartTotal() <= m_Snapshot.Balance) { Send(DDMProtocol.CART, ""); return true; }
  if (r && !m_Waiting && m_Filter == m_SentFilter && m_Snapshot.Token > 0) {
   if (name == "CartAdd" && m_Snapshot.AllowBuy && m_Cart.Count() < DDMProtocol.MAX_CART && CartCount(r.ClassName) < r.Stock) { m_Cart.Insert(r.ClassName); return true; }
   if (name == "PreviewButton") { ShowPreview(r); return true; }
   if (name == "Buy" && m_Snapshot.AllowBuy) { Send(DDMProtocol.BUY, r.ClassName); return true; }
   if (name == "Sell" && m_Snapshot.AllowSell) { Send(DDMProtocol.SELL, r.ClassName); return true; }
  }
  return super.OnClick(w, x, y, button);
 }
};
