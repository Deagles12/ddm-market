class DDMCardPreview {
	ItemPreviewWidget PreviewWidgetRef;
	EntityAI PreviewObjectRef;
	string ClassName;
	bool NeedsLoad;
};

class DDMMenu extends UIScriptedMenu {
	protected TextListboxWidget m_List;
	protected ref DDMIconRack m_Icons;
	protected ref DDMCatalogGrid m_CatalogGrid;
	protected ref array<TextWidget> m_CardStockLabels = new array<TextWidget>();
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
	protected ref array<string> m_Cart = new array<string>();
	protected TextWidget m_CartQuantity;
	protected int m_PurchaseQty = 1;
	protected string m_QtyClass;
	protected ButtonWidget m_CartStage;
	protected ref array<ButtonWidget> m_BasketButtons = new array<ButtonWidget>();
	protected ref array<string> m_BasketClasses = new array<string>();
	protected TextWidget m_CartSummary;
	protected TextWidget m_CartContents;
	protected TextWidget m_InventorySelection;
	protected ButtonWidget m_CartRemove;
	protected ButtonWidget m_PagePrev;
	protected ButtonWidget m_PageNext;
	protected Widget m_SearchHint;
	protected bool m_SearchHadText;
	protected string m_ReceivedFilter;
	protected string m_AttachmentClass;
	protected int m_PreviewRefreshAt;
	protected int m_NextCardPreview;
	protected int m_LootConfirmUntil;
	protected ItemBase m_LastDetailHands;
	protected int m_LastDetailCondition = -1;
	protected int m_LastContents;
	protected int m_HandsPollAt;
	protected ref array<ref DDMCardPreview> m_CardPreviews = new array<ref DDMCardPreview>();
	protected TextWidget m_CatalogTitle;
	protected TextWidget m_CatalogCount;
	protected TextWidget m_InventoryValue;
	protected ButtonWidget m_SellBulk;
	protected ButtonWidget m_SellAll;
	protected TextWidget m_SellAllLabel;
	protected TextWidget m_SellAllEstimate;
	protected TextWidget m_SellAllHint;
	protected TextWidget m_DetailOwned;
	protected ButtonWidget m_Sort;
	protected Widget m_SortMenu;
	protected Widget m_FilterMenu;
	protected TextWidget m_DetailCategory;
	protected ref map<Widget, string> m_CategoryArt = new map<Widget, string>();
	protected ButtonWidget m_Favorite;
	protected static const string FAVORITES_FILE = "$profile:DDM_Market_Favorites.json";
	protected ref DDMFavorites m_Favorites = new DDMFavorites();
	protected TextWidget m_History;
	protected Widget m_SelectLoot;
	protected bool m_FavoritesOnly;
	protected bool m_InventoryOnly;
	protected int m_Tab = 1;
	protected int m_SelectedIndex = -1;
	protected string m_Category;
	protected int m_CategoryPage;
	protected ref array<Widget> m_Cards = new array<Widget>();
	protected ref array<Widget> m_Categories = new array<Widget>();
	protected ref array<Widget> m_Tabs = new array<Widget>();
	protected ButtonWidget m_InventoryView;
	protected int m_SortMode;
	protected ref array<string> m_Loot = new array<string>();
	protected ref map<string, ref DDMRow> m_CartRows = new map<string, ref DDMRow>();
	protected bool m_CheckoutPending;
	protected ButtonWidget m_CartAdd;
	protected ButtonWidget m_CartMax;
	protected ButtonWidget m_StatsToggle;
	protected TextWidget m_StatsCaption;
	protected TextWidget m_TradeSummary;
	protected bool m_ShowStats;
	protected ButtonWidget m_CartClear;
	protected ButtonWidget m_CartCheckout;
	protected EditBoxWidget m_Search;
	protected ButtonWidget m_ClearSearch;
	protected TextWidget m_Balance;
	protected TextWidget m_Status;
	protected TextWidget m_Detail;
	protected ButtonWidget m_Buy;
	protected ButtonWidget m_Sell;
	protected ButtonWidget m_AttachmentsToggle;
	protected ButtonWidget m_TryOn;
	protected Widget m_AttachmentSlotsPanel;
	protected ref array<int> m_Visible = new array<int>();
	protected ref DDMSnapshot m_Snapshot;
	protected int m_Revision;
	protected int m_LastRequest;
	protected int m_QuoteReceivedAt;
	protected bool m_SaleListPending;
	protected int m_ConfirmAfter;
	protected bool m_Waiting;
	protected bool m_ReadQueued;
	protected bool m_TimedOut;
	protected int m_SentTab;
	protected int m_SentSort;
	protected string m_SentCategory;
	protected bool m_Reading;
	protected string m_Filter;
	protected string m_SentFilter;
	protected int m_Page;
	protected int m_FilterChanged;
	protected TextWidget m_PageLabel;
	protected TextWidget m_TraderLabel;
	protected bool m_GameplaySuppressed;
	protected ItemPreviewWidget m_Preview;
	protected Widget m_DetailSpecs;
	protected EntityAI m_PreviewEntity;
	protected string m_PreviewClass;
	// Keep the native view out of the title, side buttons and quote summary.
	protected void FitPreview(float height) {
		m_Preview.SetPos(0.039, 0.089, false);
		m_Preview.SetSize(0.825, height, true);
	}
	protected string m_SelectedClass;
	protected EntityAI m_TryOnEntity;
	protected string m_TryOnClass;
	protected bool m_TryOnMode = false;
	protected ref map<string, string> m_SelectedAttachments = new map<string, string>();
	protected ref array<Widget> m_AttachmentSlotWidgets = new array<Widget>();

	protected bool m_DirtyTabs;
	protected bool m_DirtyCards;
	protected bool m_DirtyCategories;
	protected bool m_DirtyCart;
	protected bool m_DirtyPreview;
	protected bool m_DirtyDetail;
	protected bool m_DirtyEmpty;
	protected bool m_DirtyPageLabel;

	protected ref map<string, ref array<string>> m_WeaponAttachmentSlots = new map<string, ref array<string>>();
	protected bool m_ShowAttachments = true;
	protected ref array<ref DDMRow> m_PagePreview = new array<ref DDMRow>();
	protected ref array<ref DDMRow> m_LocalFilteredRows = new array<ref DDMRow>();
	protected bool m_LocalFilterActive = false;

	protected int m_OpenedAt;
	protected int m_QuoteMs = -1;
	protected ref array<int> m_FrameBins = new array<int>();
	protected int m_Samples;

	override Widget Init() {
		m_OpenedAt = GetGame().GetTime();
		m_FrameBins.Resize(501);
		layoutRoot = GetGame().GetWorkspace().CreateWidgets("DDM_Market/gui/market.layout");
		if (!layoutRoot) { Print("[DDM UI] Failed to load Market layout"); return null; }
		m_CartQuantity = TextWidget.Cast(layoutRoot.FindAnyWidget("CartQuantity"));
		m_CartStage = ButtonWidget.Cast(layoutRoot.FindAnyWidget("CartStage"));
		for (int lineIndex = 0; lineIndex < DDMProtocol.MAX_CART; lineIndex++) {
			m_BasketButtons.Insert(ButtonWidget.Cast(layoutRoot.FindAnyWidget("CartLine" + lineIndex.ToString())));
		}
		m_CartSummary = TextWidget.Cast(layoutRoot.FindAnyWidget("CartSummary"));
		m_CartContents = TextWidget.Cast(layoutRoot.FindAnyWidget("CartContents"));
		m_InventorySelection = TextWidget.Cast(layoutRoot.FindAnyWidget("InventorySelection"));
		m_CartRemove = ButtonWidget.Cast(layoutRoot.FindAnyWidget("CartRemove"));
		m_PagePrev = ButtonWidget.Cast(layoutRoot.FindAnyWidget("Prev"));
		m_PageNext = ButtonWidget.Cast(layoutRoot.FindAnyWidget("Next"));
		m_SearchHint = layoutRoot.FindAnyWidget("SearchHint");
		m_InventoryValue = TextWidget.Cast(layoutRoot.FindAnyWidget("InventoryValue"));
		m_SellBulk = ButtonWidget.Cast(layoutRoot.FindAnyWidget("SellBulk"));
		m_SellAll = ButtonWidget.Cast(layoutRoot.FindAnyWidget("SellAll"));
		m_SellAllLabel = TextWidget.Cast(layoutRoot.FindAnyWidget("SellAllLabel"));
		m_SellAllEstimate = TextWidget.Cast(layoutRoot.FindAnyWidget("SellAllEstimate"));
		m_SellAllHint = TextWidget.Cast(layoutRoot.FindAnyWidget("SellAllHint"));
		m_DetailOwned = TextWidget.Cast(layoutRoot.FindAnyWidget("DetailOwned"));
		m_Sort = ButtonWidget.Cast(layoutRoot.FindAnyWidget("Sort"));
		m_SortMenu = layoutRoot.FindAnyWidget("SortMenu");
		m_FilterMenu = layoutRoot.FindAnyWidget("FilterMenu");
		m_DetailCategory = TextWidget.Cast(layoutRoot.FindAnyWidget("DetailCategory"));
		m_Favorite = ButtonWidget.Cast(layoutRoot.FindAnyWidget("Favorite"));
		m_History = TextWidget.Cast(layoutRoot.FindAnyWidget("History"));
		m_SelectLoot = layoutRoot.FindAnyWidget("SelectLoot");
		m_InventoryView = ButtonWidget.Cast(layoutRoot.FindAnyWidget("InventoryView"));
		if (FileExist(FAVORITES_FILE)) {
			string loadError;
			if (!JsonFileLoader<DDMFavorites>.LoadFile(FAVORITES_FILE, m_Favorites, loadError) || !m_Favorites || !m_Favorites.Classes || m_Favorites.Classes.Count() > DDMProtocol.MAX_PRODUCTS) m_Favorites = new DDMFavorites();
		}
		m_CartMax = ButtonWidget.Cast(layoutRoot.FindAnyWidget("CartMax"));
		m_StatsToggle = ButtonWidget.Cast(layoutRoot.FindAnyWidget("StatsToggle"));
		m_StatsCaption = TextWidget.Cast(layoutRoot.FindAnyWidget("StatsCaption"));
		m_TradeSummary = TextWidget.Cast(layoutRoot.FindAnyWidget("TradeSummary"));
		m_CartAdd = ButtonWidget.Cast(layoutRoot.FindAnyWidget("CartAdd"));
		m_CartClear = ButtonWidget.Cast(layoutRoot.FindAnyWidget("CartClear"));
		m_CartCheckout = ButtonWidget.Cast(layoutRoot.FindAnyWidget("CartCheckout"));
		m_TraderLabel = TextWidget.Cast(layoutRoot.FindAnyWidget("TraderLabel"));
		m_Preview = ItemPreviewWidget.Cast(layoutRoot.FindAnyWidget("Preview"));
		m_DetailSpecs = layoutRoot.FindAnyWidget("DetailSpecs");
		m_PageLabel = TextWidget.Cast(layoutRoot.FindAnyWidget("PageLabel"));
		m_List = TextListboxWidget.Cast(layoutRoot.FindAnyWidget("Catalog"));
		m_Search = EditBoxWidget.Cast(layoutRoot.FindAnyWidget("Search"));
		m_ClearSearch = ButtonWidget.Cast(layoutRoot.FindAnyWidget("ClearSearch"));
		m_Balance = TextWidget.Cast(layoutRoot.FindAnyWidget("Balance"));
		m_Status = TextWidget.Cast(layoutRoot.FindAnyWidget("Status"));
		m_Detail = TextWidget.Cast(layoutRoot.FindAnyWidget("Detail"));
		m_Buy = ButtonWidget.Cast(layoutRoot.FindAnyWidget("Buy"));
		m_Sell = ButtonWidget.Cast(layoutRoot.FindAnyWidget("Sell"));
		m_AttachmentsToggle = ButtonWidget.Cast(layoutRoot.FindAnyWidget("AttachmentsToggle"));
		m_TryOn = ButtonWidget.Cast(layoutRoot.FindAnyWidget("TryOn"));
		m_BuyLabel = TextWidget.Cast(layoutRoot.FindAnyWidget("BuyLabel"));
		m_SellLabel = TextWidget.Cast(layoutRoot.FindAnyWidget("SellLabel"));
		m_AttachmentSlotsPanel = layoutRoot.FindAnyWidget("AttachmentSlotsPanel");
		m_Icons = new DDMIconRack(layoutRoot);
		for (int slot = 0; slot < 6; slot++) {
			Widget slotWidget = layoutRoot.FindAnyWidget("AttachSlot" + slot.ToString());
			if (slotWidget) m_AttachmentSlotWidgets.Insert(slotWidget);
			ButtonWidget toggle = ButtonWidget.Cast(layoutRoot.FindAnyWidget("AttachSlot" + slot.ToString() + "Toggle"));
			if (toggle) m_Icons.Tip(toggle, "Select attachment for this slot");
		}
		if (m_Preview) m_Preview.Show(false);
		m_Icons.Tip(m_Search, "Search items, classes or categories");
		if (m_ClearSearch) { m_ClearSearch.Show(false); m_Icons.Tip(m_ClearSearch, "Clear search"); }
		m_Icons.Tip(layoutRoot.FindAnyWidget("MarketFilter"), "Choose all items, owned items, or favorites");
		m_Icons.Tip(layoutRoot.FindAnyWidget("FilterAll"), "Browse the full catalog");
		m_Icons.Tip(layoutRoot.FindAnyWidget("FilterOwned"), "Show tradable items you carry");
		m_Icons.Tip(layoutRoot.FindAnyWidget("FilterFavorites"), "Show items you marked as favorites");
		m_Icons.Tip(layoutRoot.FindAnyWidget("SortPrice"), "Sort the catalog by purchase price, lowest first");
		m_Icons.Tip(layoutRoot.FindAnyWidget("SortDemand"), "Sort by market demand, highest first");
		m_Icons.Tip(layoutRoot.FindAnyWidget("SortValue"), "Sort by sale proceeds per inventory cell");
		m_Icons.Tip(m_Sort, "Sort by price, demand or proceeds per slot");
		m_Icons.Tip(m_Favorite, "Add or remove favorite");
		m_Icons.Tip(m_AttachmentsToggle, "Toggle weapon attachments preview");
		m_Icons.Tip(m_TryOn, "Try on clothing/armor");
		m_Icons.Tip(layoutRoot.FindAnyWidget("FavoritesView"), "Favorites");
		m_Icons.Tip(layoutRoot.FindAnyWidget("Refresh"), "Refresh market");
		m_Icons.Tip(m_SelectLoot, "Select loot for sale");
		m_Icons.Tip(m_SellBulk, "Sell selected loot");
		m_Icons.Tip(m_CartMax, "Maximum affordable quantity for a direct purchase");
		m_Icons.Tip(m_CartAdd, "Increase purchase quantity; scroll here to adjust");
		m_Icons.Tip(m_CartRemove, "Decrease purchase quantity; scroll here to adjust");
		m_Icons.Tip(m_CartClear, "Empty basket");
		m_Icons.Tip(m_CartCheckout, "Buy basket contents");
		m_Icons.Tip(m_Sell, "Sell the single item in hands; use Inventory for bulk sales");
		m_Icons.Tip(layoutRoot.FindAnyWidget("Prev"), "Previous page");
		m_Icons.Tip(layoutRoot.FindAnyWidget("Next"), "Next page");
		m_Icons.Tip(layoutRoot.FindAnyWidget("Close"), "Close market");
		m_Icons.Tip(m_Buy, "Buy one item");
		m_Icons.Tip(m_Sell, "Sell one matching item from hands.");
		m_Icons.Tip(m_SellAll, "Sell eligible cargo items of the selected type without moving them to your hands.");
		m_Tabs.Insert(layoutRoot.FindAnyWidget("OverviewTab"));
		m_Tabs.Insert(layoutRoot.FindAnyWidget("MarketTab"));
		m_Tabs.Insert(layoutRoot.FindAnyWidget("InventoryView"));
		m_Tabs.Insert(layoutRoot.FindAnyWidget("OrdersTab"));
		m_Tabs.Insert(layoutRoot.FindAnyWidget("FavoritesView"));
		m_CatalogTitle = TextWidget.Cast(layoutRoot.FindAnyWidget("CatalogTitle"));
		m_CatalogCount = TextWidget.Cast(layoutRoot.FindAnyWidget("CatalogCount"));
		for (int i = 0; i < DDMProtocol.MAX_ROWS; i++) {
			Widget card = layoutRoot.FindAnyWidget("Card" + i.ToString());
			m_Cards.Insert(card);
			TextWidget stockLabel;
			if (card) stockLabel = TextWidget.Cast(card.FindAnyWidget("CardStock"));
			m_CardStockLabels.Insert(stockLabel);
			DDMCardPreview thumbnail = new DDMCardPreview();
			if (card) thumbnail.PreviewWidgetRef = ItemPreviewWidget.Cast(card.FindAnyWidget("CardPreview"));
			m_CardPreviews.Insert(thumbnail);
		}
		m_CatalogGrid = new DDMCatalogGrid(layoutRoot);
		m_CatalogGrid.Reflow(m_Cards, 0);
		for (int c = 0; c < 8; c++) m_Categories.Insert(layoutRoot.FindAnyWidget("Category" + c.ToString()));
		MarkAllDirty();
		return layoutRoot;
	}
	override void OnShow() {
		super.OnShow();
		if (!m_List || !m_Status) return;
		layoutRoot.Show(true);
		SuppressGameplay();
		Print("[DDM UI] Market opened");
		PlayerBase p = PlayerBase.Cast(GetGame().GetPlayer());
		if (p) m_Revision = p.DDMClientRevision;
		Send(DDMProtocol.REFRESH, "");
	}
	override void OnHide() {
		Print("[DDM UI] Market closed");
		RestoreGameplay();
		ClearAllPreviews();
		int heldModels = 0;
		if (m_PreviewEntity) heldModels++;
		if (m_TryOnEntity) heldModels++;
		foreach (DDMCardPreview cardRef: m_CardPreviews) {
			if (cardRef.PreviewObjectRef) heldModels++;
		}
		int samples = 0;
		int percentile = 0;
		for (int bin = 0; bin < m_FrameBins.Count(); bin++) {
			samples += m_FrameBins[bin];
			if (samples * 100 >= m_Samples * 95) {
				percentile = bin;
				break;
			}
		}
		Print(string.Format("[DDM UI v2] quote_ms=%1 frame_p95_ms=%2 samples=%3 retained_refs=%4", m_QuoteMs, percentile, m_Samples, heldModels));
		if (m_Cart) m_Cart.Clear();
		if (m_CartRows) m_CartRows.Clear();
		if (m_Loot) m_Loot.Clear();
		super.OnHide();
	}
	void ~DDMMenu() { RestoreGameplay(); ClearAllPreviews(); }
	protected void SuppressGameplay() {
		if (m_GameplaySuppressed || !GetGame()) return;
		Mission mission = GetGame().GetMission();
		if (!mission) return;
		mission.AddActiveInputExcludes({"menu"});
		mission.AddActiveInputRestriction(EInputRestrictors.INVENTORY);
		Hud hud = mission.GetHud();
		if (hud) { hud.ShowHudUI(false); hud.ShowQuickbarUI(false); }
		GetGame().GetUIManager().ShowUICursor(true);
		m_GameplaySuppressed = true;
	}
	protected void RestoreGameplay() {
		if (!m_GameplaySuppressed) return;
		m_GameplaySuppressed = false;
		if (!GetGame()) return;
		Mission mission = GetGame().GetMission();
		if (!mission) return;
		mission.RemoveActiveInputExcludes({"menu"}, true);
		mission.RemoveActiveInputRestriction(EInputRestrictors.INVENTORY);
		Hud hud = mission.GetHud();
		if (hud) { hud.ShowHudUI(true); hud.ShowQuickbarUI(true); }
	}
	protected void ClearPreview() {
		if (m_Preview) { m_Preview.SetItem(null); m_Preview.Show(false); }
		if (m_PreviewEntity && GetGame()) GetGame().ObjectDelete(m_PreviewEntity);
		if (m_TryOnEntity && GetGame()) GetGame().ObjectDelete(m_TryOnEntity);
		m_PreviewEntity = null;
		m_PreviewClass = "";
		m_TryOnEntity = null;
		m_TryOnClass = "";
		m_TryOnMode = false;
	}
	protected void ClearAllPreviews() {
		ClearPreview();
		foreach (DDMCardPreview thumbnail: m_CardPreviews) ReleaseCardPreview(thumbnail);
		m_NextCardPreview = m_CardPreviews.Count();
		m_WeaponAttachmentSlots.Clear();
		m_SelectedAttachments.Clear();
		m_AttachmentClass = "";
		m_PreviewRefreshAt = 0;
	}
	protected void ReleaseCardPreview(DDMCardPreview thumbnail) {
		if (thumbnail.PreviewWidgetRef) { thumbnail.PreviewWidgetRef.SetItem(null); thumbnail.PreviewWidgetRef.Show(false); }
		if (thumbnail.PreviewObjectRef && GetGame()) GetGame().ObjectDelete(thumbnail.PreviewObjectRef);
		thumbnail.PreviewObjectRef = null;
		thumbnail.ClassName = "";
		thumbnail.NeedsLoad = false;
	}
	protected void QueueCardPreview(int index, string className) {
		DDMCardPreview thumbnail = m_CardPreviews[index];
		if (!thumbnail.PreviewWidgetRef || thumbnail.ClassName == className) return;
		ReleaseCardPreview(thumbnail);
		thumbnail.ClassName = className;
		thumbnail.NeedsLoad = className != "";
		if (thumbnail.NeedsLoad && index < m_NextCardPreview) m_NextCardPreview = index;
	}
	protected bool SupportsItemPreview(string className) {
		return GetGame().IsKindOf(className, "Inventory_Base") || GetGame().IsKindOf(className, "Weapon_Base");
	}
	protected void LoadNextCardPreview() {
		// A finished page stays idle until a changed card rewinds this cursor.
		while (m_NextCardPreview < m_CardPreviews.Count()) {
			DDMCardPreview thumbnail = m_CardPreviews[m_NextCardPreview];
			m_NextCardPreview++;
			if (!thumbnail.NeedsLoad) continue;
			thumbnail.NeedsLoad = false;
			if (!thumbnail.PreviewWidgetRef || !SupportsItemPreview(thumbnail.ClassName)) continue;
			thumbnail.PreviewObjectRef = CreateLocalPreview(thumbnail.ClassName);
			if (thumbnail.PreviewObjectRef) {
				thumbnail.PreviewWidgetRef.SetItem(thumbnail.PreviewObjectRef);
				thumbnail.PreviewWidgetRef.SetView(thumbnail.PreviewObjectRef.GetViewIndex());
				thumbnail.PreviewWidgetRef.Show(ThumbnailOutsideMarketMenus(thumbnail.PreviewWidgetRef));
			}
			// Use one native preview render model per visible card, created over successive frames.
			return;
		}
	}
	protected EntityAI CreateLocalPreview(string className) {
		Object previewObject = GetGame().CreateObjectEx(className, "0 0 0", ECE_LOCAL | ECE_CREATEPHYSICS | ECE_TRACE);
		EntityAI entity = EntityAI.Cast(previewObject);
		if (!entity) { if (previewObject) GetGame().ObjectDelete(previewObject); return null; }
		dBodyDestroy(entity);
		entity.DisableSimulation(true);
		entity.SetAllowDamage(false);
		return entity;
	}
	protected void ShowPreview(string className) {
		if (!m_Preview || !GetGame() || !GetGame().IsClient()) return;
		ClearPreview();
		if (!SupportsItemPreview(className)) return;
		m_PreviewEntity = CreateLocalPreview(className);
		if (!m_PreviewEntity) return;
		if (m_ShowAttachments && m_AttachmentClass == className && GetGame().IsKindOf(className, "Weapon_Base")) {
			foreach (string slotName, string attachmentClass: m_SelectedAttachments) {
				int inventorySlot = InventorySlots.GetSlotIdFromString(slotName);
				if (inventorySlot >= 0 && attachmentClass != "") m_PreviewEntity.GetInventory().CreateAttachmentEx(attachmentClass, inventorySlot);
			}
		}
		m_Preview.SetItem(m_PreviewEntity);
		m_Preview.SetView(m_PreviewEntity.GetViewIndex());
		// Native inventory framing is retained; bring compact items closer in the inspector.
		vector bounds[2];
		m_PreviewEntity.GetCollisionBox(bounds);
		vector extent = bounds[1] - bounds[0];
		float longest = Math.Max(extent[0], Math.Max(extent[1], extent[2]));
		float previewDepth = Math.Clamp(longest * 0.58, 0.075, 0.85);
		if (longest <= 0) previewDepth = 0.35;
		if (GetGame().IsKindOf(className, "Weapon_Base")) previewDepth = 0.90;
		else if (longest <= 0 && m_ConfigSlots > 0 && m_ConfigSlots <= 4) previewDepth = 0.09;
		// Zoom with the camera, never by growing the widget into nearby controls.
		if (longest > 0 && longest < 0.16) previewDepth = Math.Max(0.06, previewDepth / 1.44);
		else if (longest <= 0 && m_ConfigSlots > 0 && m_ConfigSlots <= 4) previewDepth = Math.Max(0.06, previewDepth / 1.36);
		m_Preview.SetModelPosition(Vector(0, 0, previewDepth));
		m_Preview.Show(true);
		m_PreviewClass = className;
	}

	protected void GetWeaponAttachmentSlots(string weaponClass, out array<string> slots) {
		if (m_WeaponAttachmentSlots.Contains(weaponClass)) {
			slots = m_WeaponAttachmentSlots.Get(weaponClass);
			return;
		}
		slots = new array<string>();
		string path = "CfgWeapons " + weaponClass;
		if (GetGame().ConfigIsExisting(path + " attachments")) {
			int count = GetGame().ConfigGetChildrenCount(path + " attachments");
			for (int i = 0; i < count; i++) {
				string childName;
				GetGame().ConfigGetChildName(path + " attachments", i, childName);
				slots.Insert(childName);
			}
		} else {
			array<string> defaultSlots = {"weaponButtstock", "weaponHandguard", "weaponMuzzle", "weaponOptics", "weaponFlashlight", "weaponWrap"};
			foreach (string slot: defaultSlots) {
				if (GetGame().ConfigIsExisting(path + " " + slot)) slots.Insert(slot);
			}
		}
		if (m_WeaponAttachmentSlots.Count() >= 32) m_WeaponAttachmentSlots.Clear();
		m_WeaponAttachmentSlots.Insert(weaponClass, slots);
	}

	protected void LoadPreviewForSelection() {
		DDMRow r = Selected();
		if (!r) { if (m_PreviewEntity || m_TryOnEntity) ClearPreview(); return; }
		if (m_PreviewClass != r.ClassName && m_TryOnClass != r.ClassName) ShowPreview(r.ClassName);
	}
	protected void UpdatePreview() {
		if (m_PreviewRefreshAt == 0 || GetGame().GetTime() < m_PreviewRefreshAt) return;
		m_PreviewRefreshAt = 0;
		LoadPreviewForSelection();
	}
	protected bool HasConfirmedQuote() {
		return SameView() && !CatalogPending() && !m_TimedOut && !m_Waiting && m_Snapshot && m_Snapshot.Token > 0 && m_Page == m_Snapshot.Page && m_Filter == m_SentFilter && !m_LocalFilterActive && m_Filter == m_ReceivedFilter;
	}
	protected bool SameView() {
		return m_SentCategory == m_Category && m_SentSort == m_SortMode && m_SentTab == m_Tab;
	}
	protected bool CatalogPending() {
		if (m_TimedOut) return false;
		return m_ReadQueued || (m_Waiting && m_Reading) || m_Filter != m_ReceivedFilter;
	}
	protected void ResetFilters() {
		m_Search.SetText("");
		m_Filter = "";
		m_Category = "";
		m_CategoryPage = 0;
		m_SortMode = 0;
		TextWidget.Cast(layoutRoot.FindAnyWidget("SortCaption")).SetText("Price");
		m_Icons.Tip(m_Sort, "Sort: lowest price first");
		m_FavoritesOnly = false;
		m_InventoryOnly = false;
		m_Tab = 1;
		m_Page = 0;
		m_LootConfirmUntil = 0;
		m_PagePreview.Clear();
		MarkAllDirty();
		Send(DDMProtocol.REFRESH, "");
	}
	protected void Send(int op, string cls, array<string> overrideCart = null, map<string, string> bundleAttachments = null) {
		if (!m_Status || !m_Buy || !m_Sell) return;
		PlayerBase p = PlayerBase.Cast(GetGame().GetPlayer());
		if (!p) return;
		int now = GetGame().GetTime();
		// Coalesce reads across the server cooldown; never queue money operations.
		if (op == DDMProtocol.REFRESH) {
			m_TimedOut = false;
			m_ReadQueued = true;
			MarkCardsDirty();
			MarkDetailDirty();
			MarkCartDirty();
		}
		if (m_Waiting || (m_LastRequest != 0 && now - m_LastRequest < 500)) return;
		m_Reading = op == DDMProtocol.REFRESH;
		m_SaleListPending = op == DDMProtocol.SELL_BULK;
		m_LootConfirmUntil = 0;
		if (m_Reading) {
			m_ReadQueued = false;
			if (!SameView()) m_PagePreview.Clear();
		}
		m_SentCategory = m_Category;
		m_SentSort = m_SortMode;
		m_SentTab = m_Tab;
		int token = 0;
		if (m_Snapshot) token = m_Snapshot.Token;
		m_LastRequest = now; m_Waiting = true;
		if (m_Reading) m_Status.SetText("Searching...");
		else m_Status.SetText("Waiting for server...");
		m_Buy.Enable(false); m_Sell.Enable(false);
		MarkDetailDirty();
		if (m_SellAll) m_SellAll.Enable(false);
		if (op == DDMProtocol.SELL_ALL && m_SellAllHint) m_SellAllHint.SetText("Checking and selling eligible items...");
		m_SentFilter = m_Filter;
		MarkCartDirty();
		m_DirtyPageLabel = true;
		if (op == DDMProtocol.CART) {
			array<string> purchase = m_Cart;
			int approvedTotal = CartTotal();
			m_CheckoutPending = overrideCart == null;
			if (overrideCart) { purchase = overrideCart; approvedTotal = cls.ToInt(); }
			p.DDMRequest(op, token, approvedTotal.ToString(), m_Page, m_Filter, purchase, m_SortMode, m_InventoryOnly, m_Category);
		}
		else if (op == DDMProtocol.SELL_BULK) p.DDMRequest(op, token, cls, m_Page, m_Filter, overrideCart, m_SortMode, m_InventoryOnly, m_Category);
		else if (op == DDMProtocol.BUY_BUNDLE) p.DDMRequest(op, token, cls, m_Page, m_Filter, null, m_SortMode, m_InventoryOnly, m_Category, bundleAttachments, CalculateBundlePrice(Selected()));
		else p.DDMRequest(op, token, cls, m_Page, m_Filter, null, m_SortMode, m_InventoryOnly, m_Category);
	}
	override void Update(float timeslice) {
		super.Update(timeslice);
		int frameBin = Math.Clamp(Math.Round(timeslice * 1000), 0, 500);
		m_FrameBins[frameBin] = m_FrameBins[frameBin] + 1;
		m_Samples++;
		if (m_CatalogGrid) m_CatalogGrid.Reflow(m_Cards, timeslice);
		if (m_Icons) m_Icons.Hover(null);
		LoadNextCardPreview();
		if (!m_List || !m_Search || !m_Status) return;
		PlayerBase p = PlayerBase.Cast(GetGame().GetPlayer());
		if (!p || !p.IsAlive() || p.IsUnconscious()) { Close(); return; }
		if (GetUApi().GetInputByID(UAUIBack).LocalPress()) {
			if (CloseMarketMenus()) return;
			Close();
			return;
		}
		// A single sale first acknowledges removal, then returns the final balance.
		if (p.DDMClientRevision != m_Revision && m_Waiting && !m_Reading && p.DDMClientSnapshot && p.DDMClientSnapshot.Status == "Verifying item removal...") {
			m_Revision = p.DDMClientRevision;
			m_Status.SetText(p.DDMClientSnapshot.Status);
		}
		if (p.DDMClientRevision != m_Revision && (!m_Waiting || (m_Reading && (!SameView() || m_Filter != m_SentFilter || m_ReadQueued)))) {
			m_Revision = p.DDMClientRevision;
			if (m_Waiting) {
				m_Waiting = false;
				m_ReadQueued = true;
			}
		}
		if (p.DDMClientRevision != m_Revision) {
			m_Revision = p.DDMClientRevision; m_Snapshot = p.DDMClientSnapshot; m_Waiting = false;
			if (m_Snapshot) {
				m_QuoteReceivedAt = GetGame().GetTime();
				// ConfirmBulkSale acknowledges only a committed batch with "Sold ...".
				// A rejected or timed out request must leave the user's list editable.
				if (m_SaleListPending && m_Snapshot.Token > 0 && m_Snapshot.Status.IndexOf("Sold ") == 0) m_Loot.Clear();
				m_SaleListPending = false;
				if (m_CheckoutPending && m_Snapshot.CartDelivered > 0) {
					for (int delivered = 0; delivered < m_Snapshot.CartDelivered && m_Cart.Count() > 0; delivered++) m_Cart.RemoveOrdered(0);
				}
				m_CheckoutPending = false;
				PruneCartRows();
				m_ReceivedFilter = m_SentFilter;
				foreach (DDMRow freshRow: m_Snapshot.Rows) {
					if (CartCount(freshRow.ClassName) > 0) m_CartRows.Set(freshRow.ClassName, freshRow);
				}
				m_Page = m_Snapshot.Page;
				m_InventoryValue.SetText("Inventory value   " + m_Snapshot.InventoryValue.ToString() + " CR");
				if (!m_Snapshot.Favorites && m_Tab == 4) { m_Tab = 1; m_FavoritesOnly = false; }
				if (!m_Snapshot.SmartInventory && m_Tab == 2) { m_Tab = 1; m_InventoryOnly = false; }
				m_Status.SetText(m_Snapshot.Status);
				if (m_TraderLabel) {
					string traderLabel = m_Snapshot.Trader;
					if (traderLabel.LengthUtf8() > 20) traderLabel = traderLabel.SubstringUtf8(0, 17) + "...";
					m_TraderLabel.SetText(traderLabel);
				}
				if (m_Snapshot.Token > 0) m_Balance.SetText(m_Snapshot.Balance.ToString() + " CR");
				else m_Balance.SetText("-- CR");
				if (m_ReceivedFilter == "") {
					m_PagePreview.Clear();
					foreach (DDMRow row: m_Snapshot.Rows) m_PagePreview.Insert(row);
				}
			}
			m_LocalFilterActive = false;
			m_LocalFilteredRows.Clear();
			MarkAllDirty();
		}
		// Refresh a displayed quote just before the server's 30 s expiry.
		// Do not replay a purchase, a sale or a confirmation.
		if (m_Tab != 0 && m_Tab != 3 && HasConfirmedQuote() && GetGame().GetTime() - m_QuoteReceivedAt >= 28500) {
			Send(DDMProtocol.REFRESH, "");
		}
		if (m_Waiting && GetGame().GetTime() - m_LastRequest > 5000) {
			m_Waiting = false; m_ReadQueued = false; m_TimedOut = true; m_CheckoutPending = false;
			m_PagePreview.Clear(); m_Snapshot = null; MarkAllDirty(); m_Balance.SetText("-- CR"); m_Status.SetText("No reply. Press Refresh.");
		}
		string filter = m_Search.GetText();
		bool hasSearchText = filter != "";
		if (m_SearchHadText != hasSearchText) {
			m_SearchHadText = hasSearchText;
			if (m_SearchHint) m_SearchHint.Show(!hasSearchText);
			if (m_ClearSearch) m_ClearSearch.Show(hasSearchText);
		}
		filter.ToLower();
		if (filter.Length() > 64) {
			int chars = Math.Min(64, filter.LengthUtf8());
			filter = filter.SubstringUtf8(0, chars);
			while (filter.Length() > 64 && chars > 0) {
				chars--;
				filter = filter.SubstringUtf8(0, chars);
			}
		}
		bool filterChanged = filter != m_Filter;
		if (filterChanged) {
			m_Filter = filter;
			m_TimedOut = false;
			m_ReadQueued = true;
			m_Page = 0;
			m_Status.SetText("Searching...");
			m_FilterChanged = GetGame().GetTime();
			MarkCardsDirty();
			MarkDetailDirty();
			MarkPreviewDirty();
			MarkCartDirty();
		}
		if (m_DirtyCards) {
			m_LocalFilterActive = m_Snapshot && (m_Filter != m_ReceivedFilter || !SameView() || m_ReadQueued) && m_Tab != 0 && m_Tab != 3;
			if (m_LocalFilterActive) ApplyLocalFilter();
			else m_LocalFilteredRows.Clear();
		}
		if (!m_Waiting && m_ReadQueued && GetGame().GetTime() - m_FilterChanged >= 550 && GetGame().GetTime() - m_LastRequest >= 500) Send(DDMProtocol.REFRESH, "");
		int now = GetGame().GetTime();
		if (now >= m_HandsPollAt) {
			m_HandsPollAt = now + 250;
			ItemBase heldNow = ItemBase.Cast(p.GetItemInHands());
			int conditionNow = -1;
			if (heldNow) conditionNow = heldNow.GetHealthLevel();
			int contents = 0;
			if (heldNow) {
				contents = heldNow.GetInventory().AttachmentCount();
				if (heldNow.GetInventory().GetCargo()) contents += heldNow.GetInventory().GetCargo().GetItemCount();
			}
			if (heldNow != m_LastDetailHands || conditionNow != m_LastDetailCondition || contents != m_LastContents) {
				m_LastContents = contents;
				m_LastDetailHands = heldNow;
				m_LastDetailCondition = conditionNow;
				m_MetricRow = null;
				MarkDetailDirty();
			}
		}
		ApplyDirty();
		if (m_QuoteMs < 0 && HasConfirmedQuote()) m_QuoteMs = GetGame().GetTime() - m_OpenedAt;
		UpdatePreview();
		if (m_LootConfirmUntil > 0 && GetGame().GetTime() >= m_LootConfirmUntil) { m_LootConfirmUntil = 0; MarkCartDirty(); }
	}
	protected int CartCount(string cls) {
		int n = 0; foreach (string entry: m_Cart) { if (entry == cls) n++; } return n;
	}
	protected void PruneCartRows() {
		array<string> stale = new array<string>();
		foreach (string cls, DDMRow row: m_CartRows) { if (CartCount(cls) == 0) stale.Insert(cls); }
		foreach (string removeClass: stale) m_CartRows.Remove(removeClass);
	}
	protected int LineTotal(DDMRow row, int count) {
		if (!row || count <= 0) return 0;
		int total = 0;
		for (int i = 0; i < count; i++) {
			if (i == 0 || row.StableBuy) total += row.Buy;
			else total += Math.Clamp(DDMPrice.At(row.BaseBuy, Math.Max(0, row.Stock - i), row.Capacity), row.BuyFloor, row.BuyCeiling);
		}
		return total;
	}
	protected int CartTotal() {
		int total = 0;
		foreach (string cartClass, DDMRow row: m_CartRows) total += LineTotal(row, CartCount(cartClass));
		return total;
	}
	protected bool HasBundleParts(DDMRow row) {
		if (!row || m_AttachmentClass != row.ClassName) return false;
		foreach (string slot, string part: m_SelectedAttachments) { if (part != "") return true; }
		return false;
	}
	protected int QtyLimit(DDMRow row) {
		if (!row || !row.CanBuy || HasBundleParts(row)) return 1;
		return Math.Clamp(row.Stock, 1, DDMProtocol.MAX_CART);
	}
	protected int PurchaseQty(DDMRow row) {
		if (!row) return 1;
		if (m_QtyClass != row.ClassName) { m_QtyClass = row.ClassName; m_PurchaseQty = 1; }
		m_PurchaseQty = Math.Clamp(m_PurchaseQty, 1, QtyLimit(row));
		return m_PurchaseQty;
	}
	protected int PurchaseTotal(DDMRow row) {
		if (HasBundleParts(row)) return CalculateBundlePrice(row);
		return LineTotal(row, PurchaseQty(row));
	}
	protected int AffordableQuantity(DDMRow row) {
		if (!HasConfirmedQuote() || !m_Snapshot.AllowBuy || !row || !row.CanBuy || row.Stock < 1 || HasBundleParts(row)) return 0;
		for (int n = QtyLimit(row); n > 0; n--) {
			int cost = LineTotal(row, n);
			if (cost > 0 && cost <= m_Snapshot.Balance) return n;
		}
		return 0;
	}
	protected void StepPurchase(int delta) {
		DDMRow row = Selected();
		if (!row || m_Waiting || !HasConfirmedQuote() || !m_Snapshot.AllowBuy || !row.CanBuy) return;
		int current = PurchaseQty(row);
		m_PurchaseQty = Math.Clamp(current + delta, 1, QtyLimit(row));
		MarkCartDirty(); MarkDetailDirty();
	}
	protected int CalculateBundlePrice(DDMRow row) {
		if (!m_Snapshot || !row || !HasBundleParts(row)) return 0;
		int total = row.Buy;
		array<string> quotedParts = new array<string>();
		foreach (string slotName, string attClass: m_SelectedAttachments) {
			if (attClass == "") continue;
			if (quotedParts.Find(attClass) >= 0) return -1;
			DDMRow part = null;
			foreach (DDMRow quoted: m_Snapshot.Rows) {
				if (quoted.ClassName == attClass) { part = quoted; break; }
			}
			if (!part || !part.CanBuy || part.Stock < 1 || part.Buy < 1 || part.Buy > DDMProtocol.MAX_MONEY - total) return -1;
			quotedParts.Insert(attClass);
			total += part.Buy;
		}
		return total;
	}
	// Wheel over the stepper edits locally. It never sends a trade, changes selection,
	// or steals scrolling from the catalog, search or another menu.
	override bool OnMouseWheel(Widget w, int x, int y, int wheel) {
		Widget target = w;
		while (target && target != layoutRoot) {
			if (target == m_CartQuantity || target == m_CartAdd || target == m_CartRemove) {
				if (wheel > 0) StepPurchase(1);
				else if (wheel < 0) StepPurchase(-1);
				return true;
			}
			target = target.GetParent();
		}
		return super.OnMouseWheel(w, x, y, wheel);
	}
	protected bool CartOnCurrentQuote() {
		if (!HasConfirmedQuote()) return false;
		foreach (string cls: m_Cart) {
			bool found = false;
			foreach (DDMRow visible: m_Snapshot.Rows) {
				if (visible.ClassName == cls && visible.CanBuy) { found = true; break; }
			}
			if (!found) return false;
		}
		return true;
	}
	protected void UpdateCart() {
		if (!m_CartSummary || !m_CartAdd || !m_CartClear || !m_CartCheckout) return;
		bool active = HasConfirmedQuote() && m_Snapshot.AllowBuy;
		DDMRow row = Selected();
		int total = CartTotal();
		int qty = PurchaseQty(row);
		if (m_CartQuantity) m_CartQuantity.SetText(qty.ToString());
		bool staleBasket = m_Cart.Count() > 0 && !HasConfirmedQuote();
		string priceLabel = total.ToString() + " CR";
		if (staleBasket) priceLabel += " (last quote)";
		if (m_Cart.Count() == 0) m_CartSummary.SetText("Basket empty");
		else m_CartSummary.SetText(string.Format("Basket  %1/%2  |  %3", m_Cart.Count(), DDMProtocol.MAX_CART, priceLabel));
		m_BasketClasses.Clear();
		foreach (string basketClass: m_Cart) {
			if (m_BasketClasses.Find(basketClass) == -1) m_BasketClasses.Insert(basketClass);
		}
		for (int idx = 0; idx < m_BasketButtons.Count(); idx++) {
			ButtonWidget chip = m_BasketButtons[idx];
			if (!chip) continue;
			bool show = idx < m_BasketClasses.Count();
			chip.Show(show);
			if (!show) continue;
			string cls = m_BasketClasses[idx];
			DDMRow item = m_CartRows.Get(cls);
			string title = cls;
			if (item && item.Label != "") title = item.Label;
			int units = CartCount(cls);
			string compact = title;
			if (compact.LengthUtf8() > 18) compact = compact.SubstringUtf8(0, 15) + "...";
			TextWidget caption = TextWidget.Cast(chip.FindAnyWidget(chip.GetName() + "Label"));
			if (caption) caption.SetText(string.Format("%1 x%2 | %3 CR", compact, units, LineTotal(item, units)));
			m_Icons.Tip(chip, title + ": remove one unit");
			chip.Enable(!m_Waiting);
		}
		bool occupied = m_Cart.Count() > 0;
		layoutRoot.FindAnyWidget("BasketSurface").Show(occupied);
		m_CartClear.Show(occupied);
		m_CartCheckout.Show(occupied);
		if (m_CartContents) {
			m_CartContents.Show(occupied);
			if (!occupied) m_CartContents.SetText("");
			else if (staleBasket) m_CartContents.SetText("Refresh prices before checkout.");
			else m_CartContents.SetText("Click an item to remove one.");
		}
		if (m_CartStage) {
			m_CartStage.Enable(active && row && row.CanBuy && !HasBundleParts(row) && m_Cart.Count() + qty <= DDMProtocol.MAX_CART && CartCount(row.ClassName) + qty <= row.Stock);
			m_Icons.Tip(m_CartStage, "Add the displayed quantity of the base item to your basket");
		}
		bool saleList = m_Loot.Count() > 0;
		layoutRoot.FindAnyWidget("InventorySurface").Show(saleList);
		if (m_SellBulk) m_SellBulk.Show(saleList);
		if (m_InventorySelection) m_InventorySelection.Show(saleList);
		if (m_InventorySelection) m_InventorySelection.SetText(string.Format("%1/%2 selected for sale", m_Loot.Count(), DDMProtocol.MAX_CART));
		if (m_SelectLoot) {
			bool selectedForSale = row && m_Loot.Find(row.ClassName) != -1;
			m_SelectLoot.Enable(m_Tab == 2 && HasConfirmedQuote() && m_Snapshot.AllowSell && row && (selectedForSale || row.Sellable > 0));
			TextWidget selectLabel = TextWidget.Cast(m_SelectLoot.FindAnyWidget("SelectLootLabel"));
			if (selectLabel) {
				if (selectedForSale) selectLabel.SetText("Deselect");
				else selectLabel.SetText("Select for sale");
			}
		}
		if (m_SellBulk) {
			m_SellBulk.Enable(CanSellBulk());
			TextWidget bulkLabel = TextWidget.Cast(m_SellBulk.FindAnyWidget("SellBulkLabel"));
			if (bulkLabel) {
				if (m_LootConfirmUntil > 0) bulkLabel.SetText("Confirm sale");
				else bulkLabel.SetText("Sell selected");
			}
		}
		if (m_CartRemove) m_CartRemove.Enable(active && row && row.CanBuy && qty > 1);
		if (m_CartMax) {
			int affordable = AffordableQuantity(row);
			m_CartMax.Enable(affordable > 0 && affordable != qty);
		}
		m_CartAdd.Enable(active && row && row.CanBuy && qty < QtyLimit(row));
		m_CartClear.Enable(!m_Waiting && m_Cart.Count() > 0);
		bool currentBasket = active && CartOnCurrentQuote();
		m_CartCheckout.Enable(currentBasket && m_Cart.Count() > 0 && total <= m_Snapshot.Balance);
		if (m_CartContents && active && m_Cart.Count() > 0 && !currentBasket) {
			m_CartContents.SetText("Basket includes items outside the current quote.");
			m_Icons.Tip(m_CartContents, "Return to the quoted page or remove the unavailable items.");
		}
	}
	protected void MarkAllDirty() {
		m_DirtyTabs = true;
		m_DirtyCards = true;
		m_DirtyCategories = true;
		m_DirtyCart = true;
		m_DirtyPreview = true;
		m_DirtyDetail = true;
		m_DirtyEmpty = true;
		m_DirtyPageLabel = true;
	}
	protected void MarkCardsDirty() { m_DirtyCards = true; m_DirtyEmpty = true; m_DirtyPageLabel = true; }
	protected void MarkCategoriesDirty() { m_DirtyCategories = true; }
	protected void MarkCartDirty() { m_DirtyCart = true; }
	protected void MarkPreviewDirty() { m_DirtyPreview = true; }
	protected void MarkDetailDirty() { m_DirtyDetail = true; }
	protected void ApplyDirty() {
		if (m_DirtyTabs) ApplyTabs();
		if (m_DirtyCategories) ApplyCategories();
		if (m_DirtyCards) ApplyCards();
		if (m_DirtyCart) UpdateCart();
		if (m_DirtyDetail) ApplyDetail();
		if (m_DirtyPreview) m_PreviewRefreshAt = GetGame().GetTime() + 90;
		if (m_DirtyEmpty) ApplyEmpty();
		if (m_DirtyPageLabel) ApplyPageLabel();
		m_DirtyTabs = false;
		m_DirtyCards = false;
		m_DirtyCategories = false;
		m_DirtyCart = false;
		m_DirtyPreview = false;
		m_DirtyDetail = false;
		m_DirtyEmpty = false;
		m_DirtyPageLabel = false;
	}
	protected void ApplyTabs() {
		bool trade = m_Tab != 0 && m_Tab != 3;
		// Keep the three catalog shortcuts accessible on the full-width bulletin.
		if (trade) {
			m_Tabs[1].SetPos(0.015, 0.202);
			m_Tabs[2].SetPos(0.015, 0.154);
			m_Tabs[4].SetPos(0.015, 0.106);
		} else {
			m_Tabs[1].SetPos(0.303, 0.028);
			m_Tabs[2].SetPos(0.396, 0.028);
			m_Tabs[4].SetPos(0.489, 0.028);
		}
		float shortcutWidth = 0.113;
		float shortcutHeight = 0.042;
		if (!trade) shortcutHeight = 0.054;
		if (!trade) shortcutWidth = 0.089;
		m_Tabs[1].SetSize(shortcutWidth, shortcutHeight);
		m_Tabs[2].SetSize(shortcutWidth, shortcutHeight);
		m_Tabs[4].SetSize(shortcutWidth, shortcutHeight);
		layoutRoot.FindAnyWidget("TradePanel").Show(trade);
		layoutRoot.FindAnyWidget("BulletinPanel").Show(!trade);
		layoutRoot.FindAnyWidget("BasketPanel").Show(trade && m_Tab != 2);
		layoutRoot.FindAnyWidget("InventoryPanel").Show(m_Tab == 2 && m_Snapshot && m_Snapshot.SmartInventory);
		layoutRoot.FindAnyWidget("MarketFilter").Show(trade);
		if (!trade) CloseMarketMenus();
		Mark(layoutRoot.FindAnyWidget("MarketFilter"), m_InventoryOnly && m_Tab == 1);
		m_Favorite.Show(m_Snapshot && m_Snapshot.Favorites);
		for (int tab = 0; tab < m_Tabs.Count(); tab++) Mark(m_Tabs[tab], tab == m_Tab);
		if (m_CatalogTitle) {
			string headingText = "Browse supplies";
			if (m_Tab == 2) headingText = "Your inventory";
			else if (m_Tab == 4) headingText = "Your favorites";
			m_CatalogTitle.SetText(headingText);
		}
		m_Tabs[2].Show(m_Snapshot && m_Snapshot.SmartInventory);
		m_Tabs[4].Show(m_Snapshot && m_Snapshot.Favorites);
		TextWidget heading = TextWidget.Cast(layoutRoot.FindAnyWidget("BulletinTitle"));
		TextWidget subtitle = TextWidget.Cast(layoutRoot.FindAnyWidget("BulletinSubtitle"));
		TextWidget section = TextWidget.Cast(layoutRoot.FindAnyWidget("BulletinSection"));
		TextWidget stat = TextWidget.Cast(layoutRoot.FindAnyWidget("BulletinStat"));
		if (m_Tab == 3) {
			heading.SetText("Community orders");
			if (subtitle) subtitle.SetText("Fulfil contracts at this trader");
			if (section) section.SetText("Current contracts");
		} else {
			heading.SetText("Market overview");
			if (subtitle) subtitle.SetText("Prices and trader activity");
			if (section) section.SetText("Market notices");
		}
		if (stat) {
			if (m_Snapshot) stat.SetText(m_Snapshot.Orders.Count().ToString());
			else stat.SetText("-");
		}
	}
	protected bool ThumbnailOutsideMarketMenus(Widget thumbnail) {
		if (!thumbnail) return false;
		Widget menuPanel = null;
		if (m_SortMenu && m_SortMenu.IsVisible()) menuPanel = m_SortMenu;
		else if (m_FilterMenu && m_FilterMenu.IsVisible()) menuPanel = m_FilterMenu;
		if (!menuPanel) return true;
		float x, y, width, height, px, py, panelWidth, panelHeight;
		thumbnail.GetScreenPos(x, y);
		thumbnail.GetScreenSize(width, height);
		menuPanel.GetScreenPos(px, py);
		menuPanel.GetScreenSize(panelWidth, panelHeight);
		return x + width <= px || px + panelWidth <= x || y + height <= py || py + panelHeight <= y;
	}
	protected void UpdateDropdownPreviews() {
		foreach (DDMCardPreview thumbnail: m_CardPreviews) {
			if (thumbnail.PreviewWidgetRef && thumbnail.PreviewObjectRef)
				thumbnail.PreviewWidgetRef.Show(ThumbnailOutsideMarketMenus(thumbnail.PreviewWidgetRef));
		}
	}
	protected void MarkDropdownChoice(Widget option, bool selected) {
		if (!option) return;
		TextWidget label = TextWidget.Cast(option.FindAnyWidget(option.GetName() + "Label"));
		if (!label) return;
		int tint = DDMTheme.PRIMARY_TEXT;
		if (selected) tint = DDMTheme.PRICE_ACCENT;
		label.SetColor(tint);
	}
	protected bool CloseMarketMenus() {
		bool closed = false;
		if (m_SortMenu && m_SortMenu.IsVisible()) { m_SortMenu.Show(false); closed = true; }
		if (m_FilterMenu && m_FilterMenu.IsVisible()) { m_FilterMenu.Show(false); closed = true; }
		if (closed) UpdateDropdownPreviews();
		return closed;
	}
	protected void OpenMarketMenu(Widget panel) {
		if (!panel) return;
		bool showMenu = !panel.IsVisible();
		CloseMarketMenus();
		panel.Show(showMenu);
		if (!showMenu) return;
		UpdateDropdownPreviews();
		if (panel == m_FilterMenu) {
			Widget ownedOption = panel.FindAnyWidget("FilterOwned");
			Widget favoriteOption = panel.FindAnyWidget("FilterFavorites");
			if (ownedOption) ownedOption.Enable(m_Snapshot && m_Snapshot.SmartInventory);
			if (favoriteOption) favoriteOption.Enable(m_Snapshot && m_Snapshot.Favorites);
			MarkDropdownChoice(panel.FindAnyWidget("FilterAll"), !m_InventoryOnly && !m_FavoritesOnly);
			MarkDropdownChoice(ownedOption, m_InventoryOnly);
			MarkDropdownChoice(favoriteOption, m_FavoritesOnly);
		} else {
			MarkDropdownChoice(panel.FindAnyWidget("SortPrice"), m_SortMode == 0);
			MarkDropdownChoice(panel.FindAnyWidget("SortDemand"), m_SortMode == 1);
			MarkDropdownChoice(panel.FindAnyWidget("SortValue"), m_SortMode == 2);
		}
	}
	protected string CategoryIcon(string label) {
		label.ToLower();
		if (label.Contains("medical") || label.Contains("health")) return "medical";
		if (label.Contains("navigation") || label.Contains("maps")) return "location";
		if (label.Contains("tool") || label.Contains("workshop") || label.Contains("craft")) return "tool";
		if (label.Contains("food") || label.Contains("kitchen") || label.Contains("pantry")) return "food";
		if (label.Contains("cloth") || label.Contains("apparel")) return "clothing";
		if (label.Contains("carry") || label.Contains("bag")) return "bag";
		if (label.Contains("gear")) return "gear";
		return "cargo";
	}
	protected void PaintCategoryIcon(Widget option, string icon) {
		if (!option || m_CategoryArt.Get(option) == icon) return;
		ImageWidget glyph = ImageWidget.Cast(option.FindAnyWidget("CategoryGlyph"));
		if (!glyph) return;
		glyph.LoadImageFile(0, "set:ddm_icons image:" + icon);
		glyph.SetImage(0);
		m_CategoryArt.Set(option, icon);
	}
	protected void ApplyCategories() {
		Mark(m_Categories[0], m_Category == "");
		PaintCategoryIcon(m_Categories[0], "grid");
		int count = 0;
		if (m_Snapshot) count = m_Snapshot.Categories.Count();
		int perPage = m_Categories.Count() - 1;
		m_CategoryPage = Math.Min(m_CategoryPage, Math.Max(0, count - 1) / perPage);
		for (int i = 1; i <= perPage; i++) {
			int index = m_CategoryPage * perPage + i - 1;
			Widget category = m_Categories[i];
			category.Show(index < count);
			if (index >= count) continue;
			string label = m_Snapshot.Categories[index];
			FitTitle(TextWidget.Cast(category.FindAnyWidget("CategoryText" + i.ToString())), label);
			m_Icons.Tip(category, label);
			Mark(category, m_Category == label);
			PaintCategoryIcon(category, CategoryIcon(label));
		}
		Widget previous = layoutRoot.FindAnyWidget("CategoryPrev");
		Widget next = layoutRoot.FindAnyWidget("CategoryNext");
		if (previous && next) {
			previous.Show(count > perPage);
			next.Show(count > perPage);
			previous.Enable(m_CategoryPage > 0);
			next.Enable((m_CategoryPage + 1) * perPage < count);
		}
	}
	protected void ApplyLocalFilter() {
		m_LocalFilteredRows.Clear();
		if (m_PagePreview.Count() == 0) return;
		string filter = m_Filter;
		filter.ToLower();
		foreach (DDMRow row: m_PagePreview) {
			if (m_FavoritesOnly && m_Favorites.Classes.Find(row.ClassName) == -1) continue;
			if (filter != "") {
				string search = row.Label + " " + row.ClassName + " " + row.Category;
				search.ToLower();
				if (search.IndexOf(filter) == -1) continue;
			}
			m_LocalFilteredRows.Insert(row);
		}
	}

	protected void FeedText(string id, string value) {
		TextWidget text = TextWidget.Cast(layoutRoot.FindAnyWidget(id));
		if (!text) return;
		text.Show(value != "");
		if (value != "") text.SetText(value);
	}
	protected void ReadBulletinNotice(string line, out string kind, out string title, out string detail, out string notice) {
		kind = "NEWS";
		title = "";
		detail = "";
		notice = line;
		int split = line.IndexOf(" | ");
		if (split < 1 || line.Length() <= split + 3) return;
		string prefix = line.Substring(0, split);
		string fields = line.Substring(split + 3, line.Length() - split - 3);
		if (prefix == "NEWS") { notice = fields; return; }
		if (prefix != "HOT" && prefix != "LOOT" && prefix != "PRICE MOVE") return;
		int fieldSplit = fields.IndexOf(" | ");
		if (fieldSplit < 1 || fields.Length() <= fieldSplit + 3) return;
		kind = prefix;
		if (prefix == "HOT") kind = "DEMAND";
		else if (prefix == "PRICE MOVE") kind = "PRICE";
		title = fields.Substring(0, fieldSplit);
		detail = fields.Substring(fieldSplit + 3, fields.Length() - fieldSplit - 3);
		if (prefix == "LOOT") {
			int slotsSplit = detail.IndexOf(" | ");
			if (slotsSplit > 0 && detail.Length() > slotsSplit + 3) {
				string unitSlots = detail.Substring(slotsSplit + 3, detail.Length() - slotsSplit - 3);
				if (unitSlots == "1 slots") unitSlots = "1 slot";
				detail = detail.Substring(0, slotsSplit) + "  /  " + unitSlots;
			}
		}
		notice = "";
	}
	protected void PaintTraderFeed() {
		bool contracts = m_Tab == 3;
		int count = 0;
		if (m_Snapshot) {
			if (contracts) count = m_Snapshot.Orders.Count();
			else count = m_Snapshot.Bulletin.Count();
		}
		string empty = "";
		if (!m_Snapshot) empty = "Waiting for trader data";
		else if (count == 0 && contracts) empty = "No active contracts";
		else if (count == 0) empty = "No market notices yet";
		FeedText("FeedEmpty", empty);
		Widget bulletin = layoutRoot.FindAnyWidget("BulletinPanel");
		bool showEmpty = count == 0;
		bulletin.FindAnyWidget("FeedEmptySurface").Show(showEmpty);
		bulletin.FindAnyWidget("FeedEmptyOrders").Show(showEmpty && contracts);
		bulletin.FindAnyWidget("FeedEmptyNotices").Show(showEmpty && !contracts);
		string foot = "Price changes and trader news appear here.";
		if (contracts) foot = "Sell requested items to earn a contract bonus.";
		if (!m_Snapshot) foot = "Waiting for the exchange to send its first update.";
		Widget footWidget = bulletin.FindAnyWidget("FeedFootnote");
		if (showEmpty) footWidget.SetPos(0.333, 0.207);
		else if (contracts) footWidget.SetPos(0.280, 0.162 + 0.123 * Math.Min(count, 5));
		else footWidget.SetPos(0.280, 0.166 + 0.055 * Math.Min(count, 13));
		FeedText("FeedFootnote", foot);
		bool headers = contracts && count > 0;
		bulletin.FindAnyWidget("FeedHeadName").Show(headers);
		bulletin.FindAnyWidget("FeedHeadProgress").Show(headers);
		bulletin.FindAnyWidget("FeedHeadPeople").Show(headers);
		bulletin.FindAnyWidget("FeedHeadTime").Show(headers);
		bulletin.FindAnyWidget("FeedHeadBonus").Show(headers);
		for (int i = 0; i < 5; i++) {
			string idx = i.ToString();
			bulletin.FindAnyWidget("ContractSurface" + idx).Show(contracts && i < count);
			string name = ""; string progress = ""; string people = ""; string timeLeft = ""; string bonus = ""; string personal = "";
			if (contracts && i < count) {
				DDMOrderView order = m_Snapshot.Orders[i];
				name = order.Label;
				progress = string.Format("%1 / %2", order.Progress, order.Target);
				people = order.Participants.ToString();
				int hrs = order.MinutesLeft / 60;
				if (hrs > 0) timeLeft = string.Format("%1h %2m", hrs, order.MinutesLeft % 60);
				else timeLeft = order.MinutesLeft.ToString() + "m";
				bonus = (order.Personal * order.Reward).ToString() + " CR";
				personal = string.Format("Your contribution: %1    /    Bonus per unit: %2 CR    /    Reward pool: %3 CR", order.Personal, order.Reward, order.Target * order.Reward);
			}
			FeedText("ContractName" + idx, name);
			FeedText("ContractProgress" + idx, progress);
			FeedText("ContractPeople" + idx, people);
			FeedText("ContractTime" + idx, timeLeft);
			FeedText("ContractBonus" + idx, bonus);
			FeedText("ContractPersonal" + idx, personal);
		}
		for (int j = 0; j < 13; j++) {
			string ni = j.ToString();
			bulletin.FindAnyWidget("NoticeSurface" + ni).Show(!contracts && j < count);
			string kind = ""; string title = ""; string detail = ""; string notice = "";
			if (!contracts && j < count) ReadBulletinNotice(m_Snapshot.Bulletin[j], kind, title, detail, notice);
			FeedText("NoticeKind" + ni, kind);
			FeedText("NoticeName" + ni, title);
			FeedText("NoticeNote" + ni, detail);
			FeedText("NoticeNews" + ni, notice);
		}
	}
	// Fit by measured width so Cyrillic and Latin labels use the same space.
	protected void FitTitle(TextWidget target, string fullTitle) {
		if (!target) return;
		target.SetText(fullTitle);
		target.Update();
		float available, height;
		target.GetScreenSize(available, height);
		int pixels, lines;
		target.GetTextSize(pixels, lines);
		if (available <= 0 || pixels <= available) return;
		int low = 0;
		int high = fullTitle.LengthUtf8();
		while (low < high) {
			int pivot = (low + high + 1) / 2;
			target.SetText(fullTitle.SubstringUtf8(0, pivot) + "…");
			target.Update();
			target.GetTextSize(pixels, lines);
			if (pixels > available) high = pivot - 1;
			else low = pivot;
		}
		target.SetText(fullTitle.SubstringUtf8(0, low) + "…");
	}
	protected void ApplyCards() {
		m_List.ClearItems();
		m_Visible.Clear();
		m_SelectedIndex = -1;
		if (m_Tab == 0 || m_Tab == 3) {
			ClearPreview();
			for (int previewIndex = 0; previewIndex < m_CardPreviews.Count(); previewIndex++) QueueCardPreview(previewIndex, "");
			PaintTraderFeed();
			return;
		}
		ref array<ref DDMRow> sourceRows;
		if (m_LocalFilterActive) sourceRows = m_LocalFilteredRows;
		else if (m_Snapshot) sourceRows = m_Snapshot.Rows;
		else sourceRows = new array<ref DDMRow>();
		for (int i = 0; i < sourceRows.Count(); i++) {
			DDMRow row = sourceRows[i];
			if (m_FavoritesOnly && m_Favorites.Classes.Find(row.ClassName) == -1) continue;
			if (m_Tab == 2 && row.Owned <= 0) continue;
			if (m_SelectedIndex == -1 || row.ClassName == m_SelectedClass) m_SelectedIndex = m_Visible.Count();
			m_Visible.Insert(i);
		}
		for (int k = 0; k < m_Cards.Count(); k++) {
			Widget card = m_Cards[k];
			if (!card) continue;
			card.Show(k < m_Visible.Count());
			if (k >= m_Visible.Count()) { QueueCardPreview(k, ""); continue; }
			DDMRow product = sourceRows[m_Visible[k]];
			string price = "Unavailable";
			if ((m_Tab == 2 || !product.CanBuy) && product.CanSell) price = product.Sell.ToString() + " CR";
			else if (product.CanBuy) price = product.Buy.ToString() + " CR";
			DDMCatalogGrid.PaintStock(m_CardStockLabels[k], product, m_Tab == 2);
			card.FindAnyWidget("SaleBadge").Show(m_Tab == 2 && m_Loot.Find(product.ClassName) != -1);
			TextWidget titleWidget = TextWidget.Cast(card.FindAnyWidget("CardTitle" + k.ToString()));
			FitTitle(titleWidget, product.Label);
			if (m_Tab != 2 && product.Stock <= 0) titleWidget.SetColor(DDMTheme.SECONDARY_TEXT);
			else titleWidget.SetColor(DDMTheme.PRIMARY_TEXT);
			TextWidget priceWidget = TextWidget.Cast(card.FindAnyWidget("CardPrice" + k.ToString()));
			priceWidget.SetText(price);
			if (price == "Unavailable") priceWidget.SetColor(DDMTheme.SECONDARY_TEXT);
			else if ((m_Tab == 2 || !product.CanBuy) && product.CanSell) priceWidget.SetColor(DDMTheme.PRIMARY_TEXT);
			else priceWidget.SetColor(DDMTheme.PRIMARY_TEXT);
			QueueCardPreview(k, product.ClassName);
			m_Icons.Tip(card, product.Label);
		}
		if (m_CatalogCount) {
			int typeCount = m_Visible.Count();
			// Inventory and favorites can hide rows from the server page.
			if (m_Snapshot && m_Tab == 1 && !m_LocalFilterActive) typeCount = m_Snapshot.Total;
			string countLabel = typeCount.ToString() + " item types";
			if (typeCount == 1) countLabel = "1 item type";
			if (CatalogPending()) countLabel = "Searching...";
			else if (m_TimedOut) countLabel = "Timed out";
			else if (m_Waiting) countLabel = "Updating...";
			m_CatalogCount.SetText(countLabel);
		}
		PaintCards();
	}
	protected void ApplyEmpty() {
		Widget empty = layoutRoot.FindAnyWidget("EmptyCatalog");
		empty.Show(m_Visible.Count() == 0);
		bool filtered = m_Category != "" || m_Filter != "" || m_Tab == 4;
		layoutRoot.FindAnyWidget("RetryCatalog").Show(m_TimedOut && !m_Waiting);
		layoutRoot.FindAnyWidget("ResetCatalog").Show(m_Visible.Count() == 0 && filtered && !CatalogPending() && !m_TimedOut);
		string emptyText = "No matching items";
		string recovery = "";
		if (CatalogPending()) emptyText = "Searching...";
		else if (!m_Snapshot) {
			emptyText = "No reply. Use Refresh to retry.";
			if (m_Waiting) emptyText = "Loading catalog...";
		}
		else if (m_Snapshot.Token == 0) {
			emptyText = m_Snapshot.Status;
			if (emptyText == "") emptyText = "Market unavailable";
		}
		else if (!filtered && m_Tab == 2) emptyText = "No tradeable items in inventory";
		else if (!filtered) emptyText = "Catalog is empty";
		else if (m_LocalFilterActive || (m_Waiting && m_Filter != "")) emptyText = "Searching...";
		else if (m_Tab == 2 && m_Waiting) emptyText = "Checking your inventory...";
		else if (m_Tab == 2) {
			emptyText = "No tradable items match";
			recovery = "Check your cargo, or clear search and filters.";
		} else if (m_Tab == 4) {
			emptyText = "No favorites match";
			recovery = "Clear search, or use the star in Market to save an item.";
		} else {
			recovery = "Clear search or choose another category.";
		}
		TextWidget.Cast(empty).SetText(emptyText);
		TextWidget hint = TextWidget.Cast(layoutRoot.FindAnyWidget("EmptyCatalogHint"));
		if (hint) {
			hint.Show(m_Visible.Count() == 0 && recovery != "");
			hint.SetText(recovery);
		}
	}
	protected void ApplyPageLabel() {
		int pages = 0;
		if (m_Snapshot && m_Snapshot.Total > 0) pages = (m_Snapshot.Total - 1) / DDMProtocol.MAX_ROWS + 1;
		bool multiple = pages > 1 && !CatalogPending() && !m_TimedOut;
		m_PagePrev.Show(multiple);
		m_PageNext.Show(multiple);
		m_PageLabel.Show(multiple);
		if (!multiple) return;
		bool canPage = HasConfirmedQuote();
		m_PagePrev.Enable(canPage && m_Page > 0);
		m_PageNext.Enable(canPage && m_Page + 1 < pages);
		string pageText = string.Format("%1 / %2", m_Page + 1, pages);
		if (m_Tab == 4) pageText = "Catalog page " + pageText;
		m_PageLabel.SetText(pageText);
	}
	protected bool CanSellSelectedBatch(DDMRow row) {
		if (m_Tab != 1 && m_Tab != 2 && m_Tab != 4) return false;
		if (!row || !HasConfirmedQuote() || !m_Snapshot.SmartInventory || !m_Snapshot.AllowSell) return false;
		return row.CanSell && row.SellAllCount > 0 && row.SellAllTotal > 0;
	}
	protected void ActionIcon(ButtonWidget action, bool available) {
		string key = action.GetName();
		action.FindAnyWidget(key + "Icon").Show(available);
		action.FindAnyWidget(key + "Lock").Show(!available);
	}
	protected string HandBlock(DDMRow row, ItemBase held) {
		if (!HasConfirmedQuote()) return "Waiting for quote";
		if (!m_Snapshot.AllowSell || !row.CanSell || row.Sell < 1) return "Sale unavailable";
		if (row.Stock >= row.TradeCapacity) return "Trader full";
		if (m_Snapshot.Balance > DDMProtocol.MAX_MONEY - row.Sell) return "Wallet full";
		foreach (DDMInventoryRow entry: m_Snapshot.Inventory) {
			if (entry.ClassName == row.ClassName && entry.Protected) return "Protected item";
		}
		if (!held || held.GetType() != row.ClassName) return "Hold item in hands";
		if (held.GetHealthLevel() != GameConstants.STATE_PRISTINE) return "Pristine only";
		if (held.GetInventory().AttachmentCount() > 0 || (held.GetInventory().GetCargo() && held.GetInventory().GetCargo().GetItemCount() > 0)) return "Empty item first";
		return "";
	}
	protected void RenderSellAll(DDMRow row) {
		if (!m_SellAll || !m_SellAllLabel || !m_SellAllEstimate || !m_SellAllHint || !m_DetailOwned) return;
		m_DetailOwned.SetText("");
		m_SellAllLabel.SetText("Sell all");
		m_Icons.Tip(m_SellAll, "Sell eligible copies of this item from cargo");
		m_SellAllEstimate.SetText("");
		m_SellAll.Enable(CanSellSelectedBatch(row));
		ActionIcon(m_SellAll, CanSellSelectedBatch(row));
		if (!row) { m_SellAllHint.SetText("Select an item to check your inventory."); return; }
		m_DetailOwned.SetText("Owned: " + row.Owned.ToString());
		if (m_Waiting || !HasConfirmedQuote()) { m_SellAllHint.SetText("Waiting for an updated trader quote."); return; }
		if (!m_Snapshot.SmartInventory || !m_Snapshot.AllowSell || !row.CanSell) { m_SellAllHint.SetText("Bulk sale is unavailable here."); return; }
		// The server reports zero sellable items when the trader is full.
		if (row.Stock >= row.TradeCapacity) { m_SellAllHint.SetText("Trader stock is full."); return; }
		if (row.Sellable < 1) { m_SellAllHint.SetText("No eligible copies in cargo."); return; }
		if (row.SellAllCount < 1 || row.SellAllTotal < 1) {
			m_SellAllHint.SetText("Trade limit reached");
			return;
		}
		m_SellAllLabel.SetText("Sell all ×" + row.SellAllCount.ToString());
		m_Icons.Tip(m_SellAll, string.Format("Sell %1 × %2 from cargo for %3 CR", row.SellAllCount, row.Label, row.SellAllTotal));
		m_SellAllEstimate.SetText(row.SellAllTotal.ToString() + " CR");
		if (row.SellAllCount < row.Sellable) m_SellAllHint.SetText("Trade limit for this batch");
		else if (row.Owned > row.Sellable) m_SellAllHint.SetText("Excluded: " + (row.Owned - row.Sellable).ToString());
		else m_SellAllHint.SetText("");
	}
	protected void ApplyDetail() {
		if (!m_Detail || !m_Buy || !m_Sell) return;
		DDMRow r = Selected();
		bool hasSelection = r != null;
		if (m_DetailSpecs) m_DetailSpecs.Show(hasSelection && m_ShowStats);
		if (m_CartMax) m_CartMax.Show(hasSelection);
		if (m_StatsToggle) m_StatsToggle.Show(hasSelection);
		if (m_StatsCaption) {
			if (m_ShowStats) m_StatsCaption.SetText("Back to preview");
			else m_StatsCaption.SetText("Item details");
		}
		if (m_TradeSummary) {
			m_TradeSummary.Show(hasSelection && !m_ShowStats);
			if (r) m_TradeSummary.SetText(string.Format("Stock: %1    |    Eligible: %2", r.Stock, r.Sellable));
		}
		if (m_Favorite) m_Favorite.Show(hasSelection && m_Snapshot && m_Snapshot.Favorites);
		if (m_CartQuantity) m_CartQuantity.Show(hasSelection);
		if (m_CartAdd) m_CartAdd.Show(hasSelection);
		if (m_CartRemove) m_CartRemove.Show(hasSelection);
		if (m_CartStage) m_CartStage.Show(hasSelection);
		layoutRoot.FindAnyWidget("TradeReason").Show(hasSelection && !m_ShowStats);
		if (m_Buy) m_Buy.Show(hasSelection);
		if (m_Sell) m_Sell.Show(hasSelection);
		if (m_SellAll) m_SellAll.Show(hasSelection);
		if (m_SellAllHint) m_SellAllHint.Show(hasSelection);

		RenderSellAll(r);
		if (m_DetailCategory) {
			string categoryCaption = "";
			if (r) categoryCaption = r.Category;
			m_DetailCategory.SetText(categoryCaption);
		}
		if (!r) { m_MetricRow = null; if (m_AttachmentSlotsPanel) m_AttachmentSlotsPanel.Show(false); if (m_TryOn) m_TryOn.Show(false); m_CanBuyFocus = false; m_Icons.Begin(); m_Icons.End(); if (m_BuyLabel) m_BuyLabel.SetText("Buy"); if (m_SellLabel) m_SellLabel.SetText("Sell"); if (m_History) m_History.SetText(""); if (m_Favorite) m_Favorite.Enable(false); if (m_AttachmentsToggle) m_AttachmentsToggle.Show(false); ClearPreview(); m_Detail.SetText("Select an item"); m_Buy.Enable(false); m_Sell.Enable(false); return; }
		if (HasConfirmedQuote()) m_SelectedClass = r.ClassName;
		if (m_AttachmentClass != r.ClassName) {
			m_SelectedAttachments.Clear();
			m_AttachmentClass = r.ClassName;
		}
		FitTitle(m_Detail, r.Label);
		bool attachmentShelf = !m_ShowStats && m_ShowAttachments && GetGame().IsKindOf(r.ClassName, "Weapon_Base");
		if (m_Preview) {
			float previewHeight = 0.38;
			if (m_ShowStats) previewHeight = 0.16;
			if (attachmentShelf) previewHeight = 0.203;
			FitPreview(previewHeight);
		}
		m_Icons.Tip(m_Detail, r.Label + " / " + r.Category);
		if (m_History) {
			m_History.Show(m_ShowStats);
			string historyText = "";
			if (r.History.Count() >= 2) {
				historyText = "Recent prices: ";
				for (int i = Math.Max(0, r.History.Count() - 4); i < r.History.Count(); i++) {
					if (i > Math.Max(0, r.History.Count() - 4)) historyText += " / ";
					historyText += r.History[i].ToString();
				}
				historyText += " CR";
			}
			m_History.SetText(historyText);
		}
		if (m_Favorite) {
			m_Favorite.Enable(!m_Waiting && m_Snapshot.Favorites);
			bool favorite = m_Favorites.Classes.Find(r.ClassName) != -1;
			Mark(m_Favorite, favorite);
			m_Favorite.FindAnyWidget("FavoriteCheck").Show(favorite);
			if (!favorite) m_Icons.Tip(m_Favorite, "Add favorite");
			else m_Icons.Tip(m_Favorite, "Remove favorite");
		}
		if (m_AttachmentsToggle) {
			m_AttachmentsToggle.Show(GetGame().IsKindOf(r.ClassName, "Weapon_Base"));
			if (GetGame().IsKindOf(r.ClassName, "Weapon_Base")) {
				m_AttachmentsToggle.Enable(!m_Waiting);
				Mark(m_AttachmentsToggle, !m_ShowStats && m_ShowAttachments);
				string attTip = "Show weapon attachments";
				if (attachmentShelf) attTip = "Hide weapon attachments";
				m_Icons.Tip(m_AttachmentsToggle, attTip);
			}
		}
		if (m_AttachmentSlotsPanel) {
			m_AttachmentSlotsPanel.Show(attachmentShelf);
			if (attachmentShelf) {
				PopulateAttachmentSlots(r.ClassName);
			}
		}
		if (m_TryOn) {
			bool isClothing = IsClothing(r.ClassName);
			m_TryOn.Show(isClothing);
			if (isClothing) {
				m_TryOn.Enable(!m_Waiting);
				Mark(m_TryOn, m_TryOnMode && m_TryOnClass == r.ClassName);
				string tryTip = "Try on clothing/armor";
				if (m_TryOnMode) tryTip = "Return to item preview";
				m_Icons.Tip(m_TryOn, tryTip);
			}
		}
		bool active = HasConfirmedQuote();
		int amount = PurchaseTotal(r);
		string buyReason = "";
		if (!active) buyReason = "Waiting for quote";
		else if (!m_Snapshot.AllowBuy || !r.CanBuy) buyReason = "Buy unavailable";
		else if (r.Stock < 1) buyReason = "Out of stock";
		else if (amount < 1) buyReason = "Invalid selection";
		else if (amount > m_Snapshot.Balance) buyReason = "Need " + (amount - m_Snapshot.Balance).ToString() + " CR";
		m_CanBuyFocus = buyReason == "";
		m_Buy.Enable(m_CanBuyFocus);
		ActionIcon(m_Buy, m_CanBuyFocus);
		m_BuyLabel.SetText("Buy ×" + PurchaseQty(r).ToString());
		if (HasBundleParts(r)) m_BuyLabel.SetText("Buy bundle");
		TextWidget cost = TextWidget.Cast(m_Buy.FindAnyWidget("BuyEstimate"));
		cost.SetText("—");
		if (active && amount > 0 && r.CanBuy) cost.SetText(amount.ToString() + " CR");
		if (m_CanBuyFocus) m_Icons.Tip(m_Buy, "Buy at the displayed price");
		else m_Icons.Tip(m_Buy, buyReason);
		PlayerBase player = PlayerBase.Cast(GetGame().GetPlayer());
		ItemBase held = null;
		if (player) held = ItemBase.Cast(player.GetItemInHands());
		string sellReason = HandBlock(r, held);
		m_Sell.Enable(sellReason == "");
		ActionIcon(m_Sell, sellReason == "");
		m_SellLabel.SetText("Sell 1");
		TextWidget proceeds = TextWidget.Cast(m_Sell.FindAnyWidget("SellEstimate"));
		proceeds.SetText("—");
		if (active && r.CanSell && r.Sell > 0) proceeds.SetText(r.Sell.ToString() + " CR");
		if (sellReason == "") m_Icons.Tip(m_Sell, "Sell one item from hands");
		else m_Icons.Tip(m_Sell, sellReason);
		string reason = buyReason;
		if (active && sellReason != "") {
			if (reason != "") reason += "   /   ";
			reason += sellReason;
		}
		TextWidget.Cast(layoutRoot.FindAnyWidget("TradeReason")).SetText(reason);
		RenderMetrics(r, held);
	}
	protected void Mark(Widget button, bool selected) {
		if (!button) return;
		Widget marker = button.FindAnyWidget(button.GetName() + "Active");
		if (marker) marker.Show(selected);
		Widget tint = button.FindAnyWidget(button.GetName() + "ActiveTint");
		if (tint) tint.Show(selected);
	}
	protected void PaintCards() {
		for (int i = 0; i < m_Cards.Count(); i++) Mark(m_Cards[i], i == m_SelectedIndex);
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
		if (!row) { m_Icons.End(); return; }
		ReadMetricConfig(row);
		if (row.CanBuy) m_Icons.Number("buy", row.Buy.ToString() + " CR", "Current purchase price");
		if (row.CanSell) m_Icons.Number("sell", row.Sell.ToString() + " CR", "Proceeds from one eligible sale");
		m_Icons.Number("stock", string.Format("%1/%2", row.Stock, row.TradeCapacity), "Local trader stock / capacity");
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
	protected DDMRow Selected() {
		if (m_Tab == 0 || m_Tab == 3 || m_SelectedIndex < 0 || m_SelectedIndex >= m_Visible.Count()) return null;
		ref array<ref DDMRow> sourceRows;
		if (m_LocalFilterActive) sourceRows = m_LocalFilteredRows;
		else if (m_Snapshot) sourceRows = m_Snapshot.Rows;
		else sourceRows = new array<ref DDMRow>();
		int sourceIndex = m_Visible[m_SelectedIndex];
		if (sourceIndex < 0 || sourceIndex >= sourceRows.Count()) return null;
		return sourceRows[sourceIndex];
	}
	override bool OnClick(Widget w, int x, int y, int button) {
		if (!w) return false;
		string name = w.GetName();
		if (name == "Close") { CloseMarketMenus(); Close(); return true; }
		if (name == "Sort") { OpenMarketMenu(m_SortMenu); return true; }
		if (name == "MarketFilter") { OpenMarketMenu(m_FilterMenu); return true; }
		CloseMarketMenus();
		if (name == "FilterAll") name = "MarketTab";
		if (name == "FilterOwned") name = "InventoryView";
		if (name == "FilterFavorites") name = "FavoritesView";
		if (w == m_ClearSearch && m_Search) { m_Search.SetText(""); return true; }
		if (name == "RetryCatalog" && !m_Waiting) { Send(DDMProtocol.REFRESH, ""); return true; }
		if (name == "ResetCatalog") { ResetFilters(); return true; }
		int card = m_Cards.Find(w);
		if (card >= 0 && card < m_Visible.Count()) {
			m_SelectedIndex = card;
			DDMRow pickedRow = Selected();
			if (!pickedRow) return true;
			if (HasConfirmedQuote()) m_SelectedClass = pickedRow.ClassName;
			PaintCards();
			m_LootConfirmUntil = 0;
			MarkCartDirty();
			MarkDetailDirty();
			MarkPreviewDirty();
			return true;
		}
		if (name == "CategoryPrev" || name == "CategoryNext") {
			if (name == "CategoryPrev") m_CategoryPage--;
			else m_CategoryPage++;
			MarkCategoriesDirty();
			return true;
		}
		if (name == "CartClear" && !m_Waiting) { m_Cart.Clear(); m_CartRows.Clear(); MarkCartDirty(); return true; }
		if (name == "CartRemove") { StepPurchase(-1); return true; }
		if (name == "CartMax") {
			int maximum = AffordableQuantity(Selected());
			if (maximum > 0) {
				m_PurchaseQty = maximum;
				MarkCartDirty();
				MarkDetailDirty();
			}
			return true;
		}
		if (name == "StatsToggle") {
			m_ShowStats = !m_ShowStats;
			MarkDetailDirty();
			return true;
		}
		if (name == "CartAdd") { StepPurchase(1); return true; }
		ButtonWidget hitLine = ButtonWidget.Cast(w);
		int basketLine = -1;
		if (hitLine) basketLine = m_BasketButtons.Find(hitLine);
		if (!m_Waiting && basketLine >= 0 && basketLine < m_BasketClasses.Count()) {
			int removeIndex = m_Cart.Find(m_BasketClasses[basketLine]);
			if (removeIndex >= 0) { m_Cart.RemoveOrdered(removeIndex); PruneCartRows(); UpdateCart(); }
			return true;
		}
		// Navigation may coalesce reads even during the RPC cooldown.
		// Currency operations are never queued or dispatched from a prior click.
		bool moneyAction = name == "Buy" || name == "Sell" || name == "SellAll" || name == "SellBulk" || name == "CartCheckout";
		if (moneyAction && (!HasConfirmedQuote() || GetGame().GetTime() - m_LastRequest < 500)) return true;
		int category = m_Categories.Find(w);
		if (category >= 0 && (!m_Waiting || m_Reading) && m_Snapshot) {
			string chosen = "";
			int categoryIndex = m_CategoryPage * (m_Categories.Count() - 1) + category - 1;
			if (category > 0 && categoryIndex < m_Snapshot.Categories.Count()) chosen = m_Snapshot.Categories[categoryIndex];
			if (m_Category != chosen) {
				m_Category = chosen;
				m_Page = 0;
				Send(DDMProtocol.REFRESH, "");
				MarkCategoriesDirty();
			}
			return true;
		}
		if (name == "Prev" && HasConfirmedQuote() && m_Page > 0) { m_Page--; Send(DDMProtocol.REFRESH, ""); return true; }
		if (name == "Next" && HasConfirmedQuote() && (m_Page + 1) * DDMProtocol.MAX_ROWS < m_Snapshot.Total) { m_Page++; Send(DDMProtocol.REFRESH, ""); return true; }
		if (name == "Refresh" && !m_Waiting) { Send(DDMProtocol.REFRESH, ""); return true; }
		if (name == "SortPrice" || name == "SortDemand" || name == "SortValue") {
			if ((!m_Waiting || m_Reading) && m_Snapshot) {
				int chosenSort = 0;
				if (name == "SortDemand") chosenSort = 1;
				if (name == "SortValue") chosenSort = 2;
				if (m_SortMode != chosenSort) {
					m_SortMode = chosenSort;
					TextWidget sortCaption = TextWidget.Cast(layoutRoot.FindAnyWidget("SortCaption"));
					if (sortCaption) {
						if (chosenSort == 1) sortCaption.SetText("Demand");
						else if (chosenSort == 2) sortCaption.SetText("Value / slot");
						else sortCaption.SetText("Price");
					}
					if (chosenSort == 0) m_Icons.Tip(m_Sort, "Sort: lowest price first");
					if (chosenSort == 1) m_Icons.Tip(m_Sort, "Sort: highest demand first");
					if (chosenSort == 2) m_Icons.Tip(m_Sort, "Sort: best sale value per cell");
					m_Page = 0;
					Send(DDMProtocol.REFRESH, "");
				}
			}
			return true;
		}
		if ((!m_Waiting || m_Reading) && m_Snapshot) {
			int newTab = -1;
			if (name == "OverviewTab") newTab = 0;
			if (name == "MarketTab") newTab = 1;
			if (name == "InventoryView" && m_Snapshot.SmartInventory) newTab = 2;
			if (name == "OrdersTab") newTab = 3;
			if (name == "FavoritesView" && m_Snapshot.Favorites) newTab = 4;
			if (newTab >= 0 && newTab != m_Tab) {
				m_Tab = newTab;
				m_LootConfirmUntil = 0;
				m_Category = "";
				m_CategoryPage = 0;
				m_FavoritesOnly = m_Tab == 4;
				m_InventoryOnly = false;
				if (m_Tab == 2) m_InventoryOnly = true;
				m_Page = 0;
				MarkAllDirty();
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
			MarkAllDirty();
			return true;
		}
		if (name == "AttachmentsToggle" && !m_Waiting && m_Snapshot) {
			if (m_ShowStats) m_ShowAttachments = true;
			else m_ShowAttachments = !m_ShowAttachments;
			m_ShowStats = false;
			Mark(m_AttachmentsToggle, !m_ShowStats && m_ShowAttachments);
			string attTipClick = "Show weapon attachments";
			if (m_ShowAttachments) attTipClick = "Hide weapon attachments";
			m_Icons.Tip(m_AttachmentsToggle, attTipClick);
			m_PreviewClass = "";
			MarkPreviewDirty();
			MarkDetailDirty();
			return true;
		}
		if (name == "TryOn" && !m_Waiting && m_Snapshot) {
			DDMRow tryOnRow = Selected();
			if (!tryOnRow) return true;
			if (!IsClothing(tryOnRow.ClassName)) return true;
			ToggleTryOn(tryOnRow.ClassName);
			return true;
		}
		for (int slot = 0; slot < 6; slot++) {
			ButtonWidget slotToggle = ButtonWidget.Cast(layoutRoot.FindAnyWidget("AttachSlot" + slot.ToString() + "Toggle"));
			if (slotToggle && name == "AttachSlot" + slot.ToString() + "Toggle" && !m_Waiting && m_Snapshot) {
				OnAttachmentSlotClick(slot);
				return true;
			}
		}
		if (name == "SelectLoot" && m_Tab == 2 && HasConfirmedQuote() && m_Snapshot.AllowSell) {
			DDMRow lootRow = Selected();
			if (!lootRow) return true;
			m_LootConfirmUntil = 0;
			int index = m_Loot.Find(lootRow.ClassName);
			if (index != -1) { m_Loot.RemoveOrdered(index); MarkAllDirty(); return true; }
			if (lootRow.Sellable < 1) m_Status.SetText("Select pristine empty loot from cargo.");
			else if (m_Loot.Count() >= DDMProtocol.MAX_CART) m_Status.SetText("Sale list is full.");
			else { m_Loot.Insert(lootRow.ClassName); MarkAllDirty(); }
			return true;
		}
		if (name == "SellBulk" && CanSellBulk()) {
			int now = GetGame().GetTime();
			if (now < m_ConfirmAfter) return true;
			if (m_LootConfirmUntil <= now) {
				m_ConfirmAfter = now + 550;
				m_LootConfirmUntil = now + 4500;
				m_Status.SetText("Review your selections and click Confirm sale.");
				MarkCartDirty();
				return true;
			}
			m_LootConfirmUntil = 0;
			Send(DDMProtocol.SELL_BULK, "", m_Loot);
			MarkAllDirty(); return true;
		}
		DDMRow r = Selected();
		if (name == "CartCheckout" && HasConfirmedQuote() && m_Snapshot.AllowBuy && m_Cart.Count() > 0 && CartOnCurrentQuote() && CartTotal() <= m_Snapshot.Balance) { Send(DDMProtocol.CART, ""); return true; }
		if (name == "SellAll") {
			if (CanSellSelectedBatch(r)) Send(DDMProtocol.SELL_ALL, r.ClassName);
			return true;
		}
		if (r && HasConfirmedQuote()) {
			int purchaseQty = PurchaseQty(r);
			if (name == "CartStage" && m_Snapshot.AllowBuy && r.CanBuy && !HasBundleParts(r) && m_Cart.Count() + purchaseQty <= DDMProtocol.MAX_CART && CartCount(r.ClassName) + purchaseQty <= r.Stock) {
				for (int add = 0; add < purchaseQty; add++) m_Cart.Insert(r.ClassName);
				m_CartRows.Set(r.ClassName, r); MarkCartDirty(); return true;
			}
			if (name == "Buy" && m_CanBuyFocus && m_Snapshot.AllowBuy && r.CanBuy && purchaseQty <= r.Stock && PurchaseTotal(r) > 0 && PurchaseTotal(r) <= m_Snapshot.Balance) {
				if (purchaseQty > 1) {
					array<string> immediate = new array<string>();
					for (int unit = 0; unit < purchaseQty; unit++) immediate.Insert(r.ClassName);
					int cost = LineTotal(r, purchaseQty);
					Send(DDMProtocol.CART, cost.ToString(), immediate); return true;
				}
				// Check if weapon has selected attachments for bundle purchase
				if (m_AttachmentClass == r.ClassName && GetGame().IsKindOf(r.ClassName, "Weapon_Base") && m_SelectedAttachments.Count() > 0) {
					map<string, string> bundleAtts = new map<string, string>();
					foreach (string slotName, string attClass: m_SelectedAttachments) {
						if (attClass != "") bundleAtts.Set(slotName, attClass);
					}
					if (bundleAtts.Count() > 0) {
						Send(DDMProtocol.BUY_BUNDLE, r.ClassName, null, bundleAtts);
						return true;
					}
				}
				Send(DDMProtocol.BUY, r.ClassName); return true;
			}
			if (name == "Sell") {
				PlayerBase seller = PlayerBase.Cast(GetGame().GetPlayer());
				if (seller && HandBlock(r, ItemBase.Cast(seller.GetItemInHands())) == "") Send(DDMProtocol.SELL, r.ClassName);
				return true;
			}
		}
		return super.OnClick(w, x, y, button);
	}
	protected void PopulateAttachmentSlots(string weaponClass) {
		if (!m_AttachmentSlotsPanel) return;
		array<string> slots = new array<string>();
		GetWeaponAttachmentSlots(weaponClass, slots);
		string slotNames[6] = {"weaponOptics", "weaponMuzzle", "weaponHandguard", "weaponButtstock", "weaponFlashlight", "weaponWrap"};
		string displayNames[6] = {"Optics", "Muzzle", "Handguard", "Buttstock", "Flashlight", "Wrap"};
		for (int i = 0; i < 6; i++) {
			Widget slotWidget = m_AttachmentSlotWidgets.Get(i);
			if (!slotWidget) continue;
			ButtonWidget toggle = ButtonWidget.Cast(slotWidget.FindAnyWidget("AttachSlot" + i.ToString() + "Toggle"));
			if (!toggle) continue;
			string slotName = slotNames[i];
			string displayName = displayNames[i];
			bool hasSlot = false;
			foreach (string s: slots) { if (s == slotName) { hasSlot = true; break; } }
			slotWidget.Show(hasSlot);
			if (!hasSlot) continue;
			array<string> attachments = new array<string>();
			string path = "CfgWeapons " + weaponClass + " " + slotName;
			if (GetGame().ConfigIsExisting(path)) {
				GetGame().ConfigGetTextArray(path, attachments);
			}
			string currentSelection = m_SelectedAttachments.Get(slotName);
			if (attachments.Count() > 0) {
				toggle.Enable(true);
				string label = "None";
				if (currentSelection != "") {
					string attPath = "CfgVehicles " + currentSelection;
					if (GetGame().ConfigIsExisting(attPath)) {
						GetGame().ConfigGetText(attPath + " displayName", label);
						if (label == "") label = currentSelection;
					} else {
						label = currentSelection;
					}
				}
				toggle.SetText(label);
			} else {
				toggle.Enable(false);
				toggle.SetText("N/A");
			}
		}
	}
	protected void OnAttachmentSlotClick(int slotIndex) {
		if (!m_AttachmentSlotsPanel) return;
		string slotNames[6] = {"weaponOptics", "weaponMuzzle", "weaponHandguard", "weaponButtstock", "weaponFlashlight", "weaponWrap"};
		if (slotIndex < 0 || slotIndex >= 6) return;
		string slotName = slotNames[slotIndex];
		DDMRow r = Selected();
		if (!r) return;
		array<string> attachments = new array<string>();
		string path = "CfgWeapons " + r.ClassName + " " + slotName;
		if (GetGame().ConfigIsExisting(path)) {
			GetGame().ConfigGetTextArray(path, attachments);
		}
		if (attachments.Count() == 0) return;
		string current = m_SelectedAttachments.Get(slotName);
		int currentIndex = -1;
		for (int i = 0; i < attachments.Count(); i++) {
			if (attachments[i] == current) { currentIndex = i; break; }
		}
		int nextIndex = (currentIndex + 1) % (attachments.Count() + 1);
		if (nextIndex == attachments.Count()) {
			m_SelectedAttachments.Remove(slotName);
		} else {
			m_SelectedAttachments.Set(slotName, attachments[nextIndex]);
		}
		PopulateAttachmentSlots(r.ClassName);
		m_PreviewClass = "";
		MarkPreviewDirty();
		MarkDetailDirty();
	}
	protected void ToggleTryOn(string className) {
		if (!m_Preview || !GetGame() || !GetGame().IsClient()) return;
		bool wasTrying = m_TryOnMode && m_TryOnClass == className;
		ClearPreview();
		if (wasTrying) { ShowPreview(className); MarkDetailDirty(); return; }
		m_TryOnEntity = CreateLocalPreview("SurvivorM_Mirek");
		if (!m_TryOnEntity) { ShowPreview(className); return; }
		if (!m_TryOnEntity.GetInventory() || !m_TryOnEntity.GetInventory().CreateAttachment(className)) { ShowPreview(className); return; }
		m_TryOnMode = true;
		m_TryOnClass = className;
		m_Preview.SetItem(m_TryOnEntity);
		m_Preview.SetView(m_TryOnEntity.GetViewIndex());
		m_Preview.SetModelPosition("0 0 1");
		m_Preview.Show(true);
		MarkDetailDirty();
	}
	protected bool IsClothing(string className) {
		string path = "CfgVehicles " + className;
		if (!GetGame().ConfigIsExisting(path)) return false;
		int itemType = GetGame().ConfigGetInt(path + " itemType");
		return itemType == 2 || itemType == 3 || itemType == 4;
	}
	protected string GetClothingSlot(string className) {
		string path = "CfgVehicles " + className;
		if (!GetGame().ConfigIsExisting(path)) return "";
		string slot;
		GetGame().ConfigGetText(path + " inventorySlot", slot);
		if (slot != "") return slot;
		string itemType;
		GetGame().ConfigGetText(path + " itemType", itemType);
		if (itemType == "2") return "Body";
		if (itemType == "3") return "Headgear";
		if (itemType == "4") return "Eyewear";
		return "Body";
	}
	protected bool CanSellBulk() {
		return m_Tab == 2 && HasConfirmedQuote() && m_Snapshot.AllowSell && m_Loot.Count() > 0;
	}
};
