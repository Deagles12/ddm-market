class DDMMenu extends UIScriptedMenu {
 protected TextListboxWidget m_List;
 protected ref DDMIconRack m_Icons;
 protected TextWidget m_BuyLabel;
 protected TextWidget m_SellLabel;
 protected ref DDMRow m_MetricRow;
 protected string m_MetricConfig;
 protected float m_ConfigWeight;
 protected int m_ConfigAmmo;
 protected int m_ConfigSlots;
 protected int m_ConfigCargo;
 protected float m_ConfigQuantity;
 protected bool m_ConfigLiquid;
 protected string m_ConfigCaliber;
 protected int m_NextMetricRefresh;
 protected bool m_CanBuyFocus;
 protected bool m_BuyHighlighted;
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
  m_BuyLabel = TextWidget.Cast(layoutRoot.FindAnyWidget("BuyLabel"));
  m_SellLabel = TextWidget.Cast(layoutRoot.FindAnyWidget("SellLabel"));
  if (m_Preview) m_Preview.Show(false);
  m_Icons = new DDMIconRack(layoutRoot);
  m_Icons.Tip(m_Search, "Search items, classes or categories");
  m_Icons.Tip(layoutRoot.FindAnyWidget("MarketFilter"), "Toggle owned items filter");
  m_Icons.Tip(m_Sort, "Sort by price, demand or proceeds per slot");
  m_Icons.Tip(m_Favorite, "Add or remove favorite");
  m_Icons.Tip(layoutRoot.FindAnyWidget("FavoritesView"), "Favorites");
  m_Icons.Tip(layoutRoot.FindAnyWidget("Refresh"), "Refresh market");
  m_Icons.Tip(m_PreviewButton, "Toggle item preview");
  m_Icons.Tip(m_SelectLoot, "Select loot for sale");
  m_Icons.Tip(m_SellBulk, "Sell selected loot");
  m_Icons.Tip(m_CartAdd, "Add to basket");
  m_Icons.Tip(m_CartClear, "Empty basket");
  m_Icons.Tip(m_CartCheckout, "Buy basket contents");
  m_Icons.Tip(layoutRoot.FindAnyWidget("Prev"), "Previous page");
  m_Icons.Tip(layoutRoot.FindAnyWidget("Next"), "Next page");
  m_Icons.Tip(layoutRoot.FindAnyWidget("Close"), "Close market");
  m_Icons.Tip(m_Buy, "Buy one item");
  m_Icons.Tip(m_Sell, "Sell matching item from hands");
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
  if (m_Preview) { if (m_PreviewEntity) m_Preview.SetItem(null); m_Preview.Show(false); }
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
  m_Preview.Show(true);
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
    Widget filterButton = layoutRoot.FindAnyWidget("MarketFilter");
    if (filterButton) filterButton.Show(m_Snapshot.SmartInventory);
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
  if (m_Icons && m_BuyLabel) {
   bool hovered = m_Icons.Hover(m_Buy) && m_CanBuyFocus;
   if (hovered != m_BuyHighlighted) {
    m_BuyHighlighted = hovered;
    if (hovered) m_BuyLabel.SetColor(ARGB(255,110,219,151));
    else m_BuyLabel.SetColor(ARGB(255,255,255,255));
   }
  }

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
  m_CartSummary.SetText(string.Format("%1/%2  |  %3 CR", m_Cart.Count(), DDMProtocol.MAX_CART, total));
  string entries = "";
  foreach (string basketClass, DDMRow item: m_CartRows) {
   int n = CartCount(basketClass);
   if (n > 0 && entries.Length() < 60) {
    if (entries != "") entries += ", ";
    entries += item.Label + " x" + n.ToString();
   }
  }
  if (entries == "") entries = "Basket is empty";
  m_Icons.Tip(m_CartSummary, entries);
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
   string counts = "";
   if (m_InventoryOnly) counts = string.Format("  %1/%2", row.Sellable, row.Owned);
   m_List.AddItem(row.Label + counts, null, 0);
  }
  if (m_Visible.Count() > 0) m_List.SelectRow(selected);
 }
 protected void ReadMetricConfig(DDMRow row) {
  if (m_MetricConfig == row.ClassName) return;
  m_MetricConfig = row.ClassName;
  string path = "CfgVehicles " + row.ClassName;
  string magazinePath = "CfgMagazines " + row.ClassName;
  if (GetGame().ConfigIsExisting(magazinePath)) path = magazinePath;
  m_ConfigWeight = GetGame().ConfigGetFloat(path + " weight");
  m_ConfigAmmo = 0;
  if (path == magazinePath) m_ConfigAmmo = GetGame().ConfigGetInt(path + " count");
  m_ConfigLiquid = GetGame().ConfigGetInt(path + " liquidContainerType") > 0;
  m_ConfigQuantity = GetGame().ConfigGetFloat(path + " varQuantityMax");
  m_ConfigCaliber = DDMIconRack.ReadCaliber(path);
  m_ConfigSlots = 0;
  m_ConfigCargo = 0;
  array<int> dimensions = new array<int>();
  GetGame().ConfigGetIntArray(path + " itemSize", dimensions);
  if (dimensions.Count() == 2 && dimensions[0] > 0 && dimensions[1] > 0) m_ConfigSlots = dimensions[0] * dimensions[1];
  dimensions.Clear();
  GetGame().ConfigGetIntArray(path + " itemsCargoSize", dimensions);
  if (dimensions.Count() == 2 && dimensions[0] > 0 && dimensions[1] > 0) m_ConfigCargo = dimensions[0] * dimensions[1];
 }

 protected void RenderMetrics(DDMRow row, ItemBase held) {
  if (!m_Icons) return;
  int now = GetGame().GetTime();
  if (m_MetricRow == row && now < m_NextMetricRefresh) return;
  m_MetricRow = row;
  m_NextMetricRefresh = now + 400;
  m_Icons.Begin();
  if (!row || m_PreviewEntity) { m_Icons.End(); return; }
  ReadMetricConfig(row);
  if (row.CanSell) m_Icons.Number("coins", row.Sell.ToString() + " CR", "Proceeds from one eligible sale");
  else if (row.CanBuy) m_Icons.Number("coins", row.Buy.ToString() + " CR", "Current purchase price");
  m_Icons.Number("stock", string.Format("%1/%2", row.Stock, row.Capacity), "Market stock / capacity");
  if (m_ConfigSlots > 0) {
   m_Icons.Number("grid", m_ConfigSlots.ToString(), "Inventory cells occupied");
   if (row.CanSell) m_Icons.Number("yield", DDMIconRack.NumberText(row.Sell / (1.0 * m_ConfigSlots)), "Credits per inventory cell");
  }
  if (m_Snapshot.ShowDemand) m_Icons.Number("demand", row.Demand.ToString() + "/100", "Current demand score");
  int samples = row.History.Count();
  if (samples >= 2 && row.History[samples - 2] > 0) {
   int previous = row.History[samples - 2];
   float movement = 100.0 * (row.History[samples - 1] - previous) / previous;
   if (movement > 0) m_Icons.Number("up", "+" + DDMIconRack.NumberText(movement) + "%", "Purchase price rose since the previous sample");
   else if (movement < 0) m_Icons.Number("down", DDMIconRack.NumberText(movement) + "%", "Purchase price fell since the previous sample");
  }
  if (held && held.GetType() == row.ClassName) {
   string condition = DDMIconRack.ConditionName(held.GetHealthLevel());
   if (condition != "") m_Icons.Number("shield", condition, "Condition of the item in your hands");
   int grams = held.GetWeight();
   if (grams > 0) m_Icons.Number("weight", DDMIconRack.NumberText(grams / 1000.0) + " kg", "Weight of the item in your hands");
   Magazine magazine = Magazine.Cast(held);
   if (magazine && magazine.GetAmmoMax() > 0) {
    m_Icons.Number("ammo", string.Format("%1/%2", magazine.GetAmmoCount(), magazine.GetAmmoMax()), "Rounds in hands / magazine capacity");
   } else if (held.HasQuantity() && held.GetQuantityMax() > 0) {
    string quantity = string.Format("%1/%2", DDMIconRack.NumberText(held.GetQuantity()), held.GetQuantityMax());
    if (m_ConfigLiquid || held.GetLiquidType() > 0) m_Icons.Number("liquid", quantity + " ml", "Liquid in hands / vessel capacity");
    else m_Icons.Number("stack", quantity, "Quantity in hands / stack limit");
   }
   CargoBase cargo = held.GetInventory().GetCargo();
   if (cargo && cargo.GetWidth() > 0 && cargo.GetHeight() > 0) m_Icons.Number("cargo", (cargo.GetWidth() * cargo.GetHeight()).ToString(), "Cargo cells in the container in your hands");
  } else {
   if (m_ConfigWeight > 0) m_Icons.Number("weight", DDMIconRack.NumberText(m_ConfigWeight / 1000.0) + " kg", "Base weight from the game configuration");
   if (m_ConfigAmmo > 0) m_Icons.Number("ammo", m_ConfigAmmo.ToString(), "Magazine capacity from the game configuration");
   else if (m_ConfigQuantity > 0) {
    if (m_ConfigLiquid) m_Icons.Number("liquid", DDMIconRack.NumberText(m_ConfigQuantity) + " ml", "Maximum capacity from the game configuration");
    else m_Icons.Number("stack", DDMIconRack.NumberText(m_ConfigQuantity), "Maximum quantity from the game configuration");
   }
   if (m_ConfigCargo > 0) m_Icons.Number("cargo", m_ConfigCargo.ToString(), "Cargo cells from the game configuration");
  }
  if (m_ConfigCaliber != "") m_Icons.Number("caliber", m_ConfigCaliber, "Caliber identifier from the ammunition configuration");
  m_Icons.End();
 }

 protected void Detail() {
  if (!m_Detail || !m_Buy || !m_Sell) return;
  DDMRow r = Selected();
  if (!r) { m_CanBuyFocus = false; RenderMetrics(null, null); if (m_BuyLabel) m_BuyLabel.SetText("Buy"); if (m_SellLabel) m_SellLabel.SetText("Sell"); if (m_History) m_History.SetText(""); if (m_Favorite) m_Favorite.Enable(false); ClearPreview(); if (m_PreviewButton) m_PreviewButton.Enable(false); m_Detail.SetText("Select an item"); m_Buy.Enable(false); m_Sell.Enable(false); return; }
  if (m_PreviewClass != "" && m_PreviewClass != r.ClassName) ClearPreview();
  m_SelectedClass = r.ClassName;
  m_Detail.SetText(r.Label + "  /  " + r.Category);
  if (m_History) {
   string historyText = "";
   for (int i = Math.Max(0, r.History.Count() - 5); i < r.History.Count(); i++) {
    if (historyText != "") historyText += " > ";
    historyText += r.History[i].ToString();
   }
   m_History.SetText(historyText);
  }
  if (m_Favorite) {
   m_Favorite.Enable(!m_Waiting && m_Snapshot.Favorites);
   if (m_Favorites.Classes.Find(r.ClassName) == -1) m_Icons.Tip(m_Favorite, "Add favorite");
   else m_Icons.Tip(m_Favorite, "Remove favorite");
  }
  bool active = !m_Waiting && m_Filter == m_SentFilter && m_Snapshot.Token > 0;
  if (m_PreviewButton) m_PreviewButton.Enable(active);
  m_CanBuyFocus = active && m_Snapshot.AllowBuy && r.CanBuy && r.Stock > 0 && m_Snapshot.Balance >= r.Buy;
  m_Buy.Enable(m_CanBuyFocus);
  if (m_BuyLabel) m_BuyLabel.SetText("Buy  " + r.Buy.ToString());
  if (m_SellLabel) m_SellLabel.SetText("Sell  " + r.Sell.ToString());
  PlayerBase player = PlayerBase.Cast(GetGame().GetPlayer());
  ItemBase held = null;
  if (player) held = ItemBase.Cast(player.GetItemInHands());
  bool validHands = held && held.GetType() == r.ClassName && held.GetHealthLevel() == GameConstants.STATE_PRISTINE;
  m_Sell.Enable(active && m_Snapshot.AllowSell && r.CanSell && validHands && r.Stock < r.TradeCapacity);
  RenderMetrics(r, held);
 }
 override bool OnClick(Widget w, int x, int y, int button) {
  if (!w) return false;
  string name = w.GetName();
  if (name == "Close") { Close(); return true; }
  if (GetGame().GetTime() - m_LastRequest < 500) return true;
  if (name == "Prev" && !m_Waiting && m_Snapshot && m_Page > 0) { m_Page--; Send(DDMProtocol.REFRESH, ""); return true; }
  if (name == "Next" && !m_Waiting && m_Snapshot && (m_Page + 1) * DDMProtocol.MAX_ROWS < m_Snapshot.Total) { m_Page++; Send(DDMProtocol.REFRESH, ""); return true; }
  if (name == "MarketFilter" && !m_Waiting && m_Snapshot && m_Snapshot.SmartInventory) {
   m_InventoryOnly = !m_InventoryOnly;
   m_Page = 0;
   m_Icons.Tip(w, "Filter: show owned items");
   if (m_InventoryOnly) m_Icons.Tip(w, "Filter: show all items");
   Send(DDMProtocol.REFRESH, "");
   return true;
  }
  if (name == "Refresh" && !m_Waiting) { Send(DDMProtocol.REFRESH, ""); return true; }
  if (name == "CartClear" && !m_Waiting) { m_Cart.Clear(); m_CartRows.Clear(); return true; }
  if (name == "Sort" && !m_Waiting) {
   m_SortMode = (m_SortMode + 1) % 3;
   if (m_SortMode == 0) m_Icons.Tip(m_Sort, "Sort: price");
   else if (m_SortMode == 1) m_Icons.Tip(m_Sort, "Sort: demand");
   else m_Icons.Tip(m_Sort, "Sort: credits per slot");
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
   if (name == "PreviewButton") { if (m_PreviewEntity) ClearPreview(); else ShowPreview(r); m_NextMetricRefresh = 0; return true; }
   if (name == "Buy" && m_Snapshot.AllowBuy && r.CanBuy) { Send(DDMProtocol.BUY, r.ClassName); return true; }
   if (name == "Sell" && m_Snapshot.AllowSell && r.CanSell) { Send(DDMProtocol.SELL, r.ClassName); return true; }
  }
  return super.OnClick(w, x, y, button);
 }
};
