class DDMMenu extends UIScriptedMenu {
 protected TextListboxWidget m_List;
 protected ref array<string> m_Cart = new array<string>();
 protected TextWidget m_CartSummary;
 protected TextWidget m_InventoryValue;
 protected ButtonWidget m_SellBulk;
 protected ButtonWidget m_Sort;
 protected ButtonWidget m_Favorite;
 protected static const string FAVORITES_FILE = "$profile:DDM_Market_Favorites.json";
 protected ref DDMFavorites m_Favorites = new DDMFavorites();
 protected TextWidget m_History;
 protected Widget m_SelectLoot;
 protected bool m_FavoritesOnly;
 protected bool m_InventoryOnly;
 protected int m_Tab;
 protected ButtonWidget m_InventoryView;
 protected int m_SortMode;
 protected ref array<string> m_Loot = new array<string>();
 protected ref map<string, ref DDMRow> m_CartRows = new map<string, ref DDMRow>();
 protected bool m_CheckoutPending;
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
  if (!layoutRoot) { Print("[DDM UI] Failed to load Market layout"); return null; }
  m_CartSummary = TextWidget.Cast(layoutRoot.FindAnyWidget("CartSummary"));
  m_InventoryValue = TextWidget.Cast(layoutRoot.FindAnyWidget("InventoryValue"));
  m_SellBulk = ButtonWidget.Cast(layoutRoot.FindAnyWidget("SellBulk"));
  m_Sort = ButtonWidget.Cast(layoutRoot.FindAnyWidget("Sort"));
  m_Favorite = ButtonWidget.Cast(layoutRoot.FindAnyWidget("Favorite"));
  m_History = TextWidget.Cast(layoutRoot.FindAnyWidget("History"));
  m_SelectLoot = layoutRoot.FindAnyWidget("SelectLoot");
  m_InventoryView = ButtonWidget.Cast(layoutRoot.FindAnyWidget("InventoryView"));
  if (FileExist(FAVORITES_FILE)) {
   string loadError;
   if (!JsonFileLoader<DDMFavorites>.LoadFile(FAVORITES_FILE, m_Favorites, loadError) || !m_Favorites || !m_Favorites.Classes || m_Favorites.Classes.Count() > DDMProtocol.MAX_PRODUCTS) m_Favorites = new DDMFavorites();
  }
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
  if (!m_List || !m_Status) return;
  layoutRoot.Show(true);
  Print("[DDM UI] Market opened");
  PlayerBase p = PlayerBase.Cast(GetGame().GetPlayer());
  if (p) m_Revision = p.DDMClientRevision;
  Send(DDMProtocol.REFRESH, "");
 }
 override void OnHide() {
  Print("[DDM UI] Market closed");
  ClearPreview();
  if (m_Cart) m_Cart.Clear();
  if (m_CartRows) m_CartRows.Clear();
  if (m_Loot) m_Loot.Clear();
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
  Object previewObject = GetGame().CreateObjectEx(row.ClassName, "0 0 0", ECE_LOCAL | ECE_CREATEPHYSICS | ECE_TRACE);
  m_PreviewEntity = EntityAI.Cast(previewObject);
  if (!m_PreviewEntity) { if (previewObject) GetGame().ObjectDelete(previewObject); m_Status.SetText("Preview unavailable."); return; }
  dBodyDestroy(m_PreviewEntity);
  m_PreviewEntity.DisableSimulation(true);
  m_PreviewEntity.SetAllowDamage(false);
  m_Preview.SetItem(m_PreviewEntity);
  m_PreviewClass = row.ClassName;
 }
 protected void Send(int op, string cls, array<string> overrideCart = null) {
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
  if (op == DDMProtocol.CART) { m_CheckoutPending = true; p.DDMRequest(op, token, cls, m_Page, m_Filter, m_Cart, m_SortMode, m_InventoryOnly); }
  else if (op == DDMProtocol.SELL_BULK) p.DDMRequest(op, token, cls, m_Page, m_Filter, overrideCart, m_SortMode, m_InventoryOnly);
  else p.DDMRequest(op, token, cls, m_Page, m_Filter, null, m_SortMode, m_InventoryOnly);
 }
 override void Update(float timeslice) {
  super.Update(timeslice);
  if (!m_List || !m_Search || !m_Status) return;
  PlayerBase p = PlayerBase.Cast(GetGame().GetPlayer());
  if (!p || !p.IsAlive() || p.IsUnconscious()) { Close(); return; }
  if (GetUApi().GetInputByID(UAUIBack).LocalPress()) { Close(); return; }
  if (p.DDMClientRevision != m_Revision) {
   m_Revision = p.DDMClientRevision; m_Snapshot = p.DDMClientSnapshot; m_Waiting = false;
   if (m_Snapshot) {
    if (m_CheckoutPending && m_Snapshot.CartDelivered > 0) {
     for (int delivered = 0; delivered < m_Snapshot.CartDelivered && m_Cart.Count() > 0; delivered++) m_Cart.RemoveOrdered(0);
    }
    m_CheckoutPending = false;
    foreach (DDMRow freshRow: m_Snapshot.Rows) {
     if (CartCount(freshRow.ClassName) > 0) m_CartRows.Set(freshRow.ClassName, freshRow);
    }
    m_Page = m_Snapshot.Page;
    if (m_SelectLoot) m_SelectLoot.Show(m_Snapshot.SmartInventory);
    if (m_SellBulk) m_SellBulk.Show(m_Snapshot.SmartInventory);
    if (m_InventoryView) m_InventoryView.Show(m_Snapshot.SmartInventory);
    if (m_InventoryValue) { m_InventoryValue.Show(m_Snapshot.SmartInventory); m_InventoryValue.SetText("INVENTORY " + m_Snapshot.InventoryValue.ToString() + " CR"); }
    if (m_Favorite) m_Favorite.Show(m_Snapshot.Favorites);
    Widget favoritesView = layoutRoot.FindAnyWidget("FavoritesView");
    if (favoritesView) favoritesView.Show(m_Snapshot.Favorites);
    if (!m_Snapshot.Favorites) m_FavoritesOnly = false;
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
  foreach (string cartClass, DDMRow row: m_CartRows) {
   int count = CartCount(cartClass);
   for (int i = 0; i < count; i++) {
    if (row.StableBuy) total += row.Buy;
    else total += Math.Clamp(DDMPrice.At(row.BaseBuy, Math.Max(0, row.Stock - i), row.Capacity), row.BuyFloor, row.BuyCeiling);
   }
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
   foreach (string basketClass, DDMRow item: m_CartRows) {
    int n = CartCount(item.ClassName);
    if (n > 0) contents += item.Label + " x" + n.ToString() + "; ";
   }
  }
  if (m_Snapshot && m_Snapshot.Orders.Count() > 0) {
   DDMOrderView firstOrder = m_Snapshot.Orders[0];
   contents += string.Format(" | ORDER %1 %2/%3", firstOrder.Label, firstOrder.Progress, firstOrder.Target);
  }
  m_CartSummary.SetText(string.Format("BASKET %1/%2 | EST. %3 CR | %4", m_Cart.Count(), DDMProtocol.MAX_CART, total, contents));
  if (m_SellBulk) m_SellBulk.Enable(!m_Waiting && m_Snapshot && m_Snapshot.AllowSell && m_Loot.Count() > 0);
  m_CartAdd.Enable(active && row && row.CanBuy && m_Cart.Count() < DDMProtocol.MAX_CART && CartCount(row.ClassName) < row.Stock);
  m_CartClear.Enable(!m_Waiting && m_Cart.Count() > 0);
  m_CartCheckout.Enable(active && m_Cart.Count() > 0 && total <= m_Snapshot.Balance);
 }
 protected DDMRow Selected() {
  if (m_Tab == 0 || m_Tab == 3) return null;
  int index = m_List.GetSelectedRow();
  if (!m_Snapshot || index < 0 || index >= m_Visible.Count()) return null;
  return m_Snapshot.Rows[m_Visible[index]];
 }
 protected void Rebuild() {
  if (!m_List) return;
  m_List.ClearItems(); m_Visible.Clear();
  int selected = 0;
  if (!m_Snapshot) return;
  if (m_Tab == 0) {
   foreach (string line: m_Snapshot.Bulletin) m_List.AddItem(line, null, 0);
   if (m_Snapshot.Bulletin.Count() == 0) m_List.AddItem("Market bulletin has no entries.", null, 0);
  }
  if (m_Tab == 0 || m_Tab == 3) {
   foreach (DDMOrderView order: m_Snapshot.Orders) {
    m_List.AddItem(string.Format("%1 | %2/%3 | %4 players | %5 min", order.Label, order.Progress, order.Target, order.Participants, order.MinutesLeft), null, 0);
    m_List.AddItem(string.Format("Your contribution: %1 | Potential bonus: %2 CR | Pool: %3 CR", order.Personal, order.Personal * order.Reward, order.Target * order.Reward), null, 0);
   }
   if (m_Tab == 3 && m_Snapshot.Orders.Count() == 0) m_List.AddItem("No active orders at this trader.", null, 0);
   return;
  }
  for (int i = 0; i < m_Snapshot.Rows.Count(); i++) {
   DDMRow r = m_Snapshot.Rows[i];
   if (m_FavoritesOnly && m_Favorites.Classes.Find(r.ClassName) == -1) continue;
   if (r.ClassName == m_SelectedClass) selected = m_Visible.Count();
   m_Visible.Insert(i);

  }
  for (int k = 0; k < m_Visible.Count(); k++) {
   DDMRow row = m_Snapshot.Rows[m_Visible[k]];
   if (row.ClassName == m_SelectedClass) selected = k;
   string tags = "";
   if (row.Trend > 0) tags += " UP";
   else if (row.Trend < 0) tags += " DOWN";
   if (m_InventoryOnly) tags += string.Format(" OWN %1 | SELLABLE %2", row.Owned, row.Sellable);
   if (row.RequestedByOrder) tags += " ORDER";
   if (row.Demand >= 85) tags += " CRITICAL";
   else if (row.Demand >= 65) tags += " HIGH";
   if (m_Snapshot.Favorites && m_Favorites.Classes.Find(row.ClassName) != -1) tags += " [FAV]";
   if (m_Loot.Find(row.ClassName) != -1) tags += " [TO SELL]";
   m_List.AddItem(string.Format("%1 | BUY %2 | SELL %3 | STOCK %4/%5", row.Label + tags + " [" + row.Category + "]", row.Buy, row.Sell, row.Stock, row.Capacity), null, 0);
  }
  if (m_Visible.Count() > 0) m_List.SelectRow(selected);
 }
 protected void Detail() {
  if (!m_Detail || !m_Buy || !m_Sell) return;
  DDMRow r = Selected();
  if (!r) { if (m_History) m_History.SetText(""); if (m_Favorite) m_Favorite.Enable(false); ClearPreview(); if (m_PreviewButton) m_PreviewButton.Enable(false); m_Detail.SetText("Select an item"); m_Buy.Enable(false); m_Sell.Enable(false); return; }
  if (m_PreviewClass != "" && m_PreviewClass != r.ClassName) ClearPreview();
  m_SelectedClass = r.ClassName;
  m_Detail.SetText(string.Format("%1 | %2 slots | %3.%4 CR/slot", r.Label, r.Slots, r.Sell / r.Slots, (r.Sell * 10 / r.Slots) % 10));
  if (m_History) {
   string historyText = "";
   foreach (int price: r.History) {
    if (historyText != "") historyText += " > ";
    historyText += price.ToString();
   }
   if (historyText != "") historyText = "BUY HISTORY, OLDEST FIRST: " + historyText;
   m_History.SetText(historyText);
  }
  if (m_Favorite) {
   m_Favorite.Enable(!m_Waiting && m_Snapshot.Favorites);
   if (m_Favorites.Classes.Find(r.ClassName) == -1) m_Favorite.SetText("ADD FAVORITE");
   else m_Favorite.SetText("REMOVE FAVORITE");
  }
  bool active = !m_Waiting && m_Filter == m_SentFilter && m_Snapshot.Token > 0;
  if (m_PreviewButton) m_PreviewButton.Enable(active);
  m_Buy.Enable(active && m_Snapshot.AllowBuy && r.CanBuy && r.Stock > 0 && m_Snapshot.Balance >= r.Buy);
  PlayerBase player = PlayerBase.Cast(GetGame().GetPlayer());
  ItemBase held = null;
  if (player) held = ItemBase.Cast(player.GetItemInHands());
  bool validHands = held && held.GetType() == r.ClassName && held.GetHealthLevel() == GameConstants.STATE_PRISTINE;
  m_Sell.Enable(active && m_Snapshot.AllowSell && r.CanSell && validHands && r.Stock < r.TradeCapacity);
 }
 override bool OnClick(Widget w, int x, int y, int button) {
  if (!w) return false;
  string name = w.GetName();
  if (name == "Close") { Close(); return true; }
  if (GetGame().GetTime() - m_LastRequest < 500) return true;
  if (name == "Prev" && !m_Waiting && m_Snapshot && m_Page > 0) { m_Page--; Send(DDMProtocol.REFRESH, ""); return true; }
  if (name == "Next" && !m_Waiting && m_Snapshot && (m_Page + 1) * DDMProtocol.MAX_ROWS < m_Snapshot.Total) { m_Page++; Send(DDMProtocol.REFRESH, ""); return true; }
  if (name == "Refresh" && !m_Waiting) { Send(DDMProtocol.REFRESH, ""); return true; }
  if (name == "CartClear" && !m_Waiting) { m_Cart.Clear(); m_CartRows.Clear(); return true; }
  if (name == "Sort" && !m_Waiting) {
   m_SortMode = (m_SortMode + 1) % 3;
   if (m_SortMode == 0) m_Sort.SetText("SORT: PRICE");
   else if (m_SortMode == 1) m_Sort.SetText("SORT: DEMAND");
   else m_Sort.SetText("SORT: CR/SLOT");
   m_Page = 0; Send(DDMProtocol.REFRESH, "");
   return true;
  }
  if (!m_Waiting && m_Snapshot) {
   int newTab = -1;
   if (name == "OverviewTab") newTab = 0;
   if (name == "MarketTab") newTab = 1;
   if (name == "InventoryView" && m_Snapshot.SmartInventory) newTab = 2;
   if (name == "OrdersTab") newTab = 3;
   if (name == "FavoritesView" && m_Snapshot.Favorites) newTab = 4;
   if (newTab >= 0 && newTab != m_Tab) {
    m_Tab = newTab;
    m_FavoritesOnly = m_Tab == 4;
    m_InventoryOnly = m_Tab == 2;
    m_Page = 0;
    Rebuild();
    if (m_Tab != 0 && m_Tab != 3) Send(DDMProtocol.REFRESH, "");
    return true;
   }
  }
  if (name == "Favorite" && !m_Waiting && m_Snapshot && m_Snapshot.Favorites) {
   DDMRow favoriteRow = Selected();
   if (!favoriteRow) return true;
   int existing = m_Favorites.Classes.Find(favoriteRow.ClassName);
   if (existing != -1) m_Favorites.Classes.RemoveOrdered(existing);
   else if (m_Favorites.Classes.Count() < DDMProtocol.MAX_PRODUCTS) m_Favorites.Classes.Insert(favoriteRow.ClassName);
   string saveError;
   if (!JsonFileLoader<DDMFavorites>.SaveFile(FAVORITES_FILE, m_Favorites, saveError)) m_Status.SetText("Favorites could not be saved to your profile.");
   Rebuild();
   return true;
  }
  if (name == "SelectLoot" && !m_Waiting && m_Snapshot && m_Snapshot.AllowSell) {
   DDMRow lootRow = Selected();
   if (!lootRow) return true;
   int index = m_Loot.Find(lootRow.ClassName);
   if (index != -1) { m_Loot.RemoveOrdered(index); Rebuild(); return true; }
   if (lootRow.Sellable < 1) m_Status.SetText("Select pristine empty loot from cargo.");
   else if (m_Loot.Count() >= DDMProtocol.MAX_CART) m_Status.SetText("Sale list is full.");
   else { m_Loot.Insert(lootRow.ClassName); Rebuild(); }
   return true;
  }
  if (name == "SellBulk" && !m_Waiting && m_Snapshot && m_Snapshot.AllowSell && m_Loot.Count() > 0) {
   Send(DDMProtocol.SELL_BULK, "", m_Loot);
   m_Loot.Clear(); Rebuild(); return true;
  }
  DDMRow r = Selected();
  if (name == "CartCheckout" && !m_Waiting && m_Filter == m_SentFilter && m_Snapshot && m_Snapshot.Token > 0 && m_Snapshot.AllowBuy && r.CanBuy && m_Cart.Count() > 0 && CartTotal() <= m_Snapshot.Balance) { Send(DDMProtocol.CART, ""); return true; }
  if (r && !m_Waiting && m_Filter == m_SentFilter && m_Snapshot.Token > 0) {
   if (name == "CartAdd" && m_Snapshot.AllowBuy && r.CanBuy && m_Cart.Count() < DDMProtocol.MAX_CART && CartCount(r.ClassName) < r.Stock) { m_Cart.Insert(r.ClassName); m_CartRows.Set(r.ClassName, r); return true; }
   if (name == "PreviewButton") { ShowPreview(r); return true; }
   if (name == "Buy" && m_Snapshot.AllowBuy && r.CanBuy) { Send(DDMProtocol.BUY, r.ClassName); return true; }
   if (name == "Sell" && m_Snapshot.AllowSell && r.CanSell) { Send(DDMProtocol.SELL, r.ClassName); return true; }
  }
  return super.OnClick(w, x, y, button);
 }
};
