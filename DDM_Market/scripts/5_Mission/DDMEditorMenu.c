class DDMEditorMenu extends UIScriptedMenu {
	protected TextListboxWidget m_Traders;
	protected ref DDMIconRack m_Icons;
	protected TextListboxWidget m_Items;
	protected TextWidget m_Status;
	protected TextWidget m_SelectedLabel;
	protected ref DDMEditorSnapshot m_Snapshot;
	protected string m_Selected;
	protected string m_CurrentItem;
	protected string m_Model = "DDM_TraderMale";
	protected int m_Seen;
	protected int m_Page;
	protected int m_SentAt;
	protected bool m_Delete;
	protected bool m_LoadAppearance;
	protected bool m_Advanced;
	protected bool m_GameplaySuppressed;

	protected bool m_DirtyTraders;
	protected bool m_DirtyItems;
	protected bool m_DirtySelected;
	protected bool m_DirtyAppearance;
	protected bool m_DirtyPageInfo;
	protected bool m_DirtyItemFields;
	protected bool m_DirtyStatus;

	override Widget Init() {
		layoutRoot = GetGame().GetWorkspace().CreateWidgets("DDM_Market/gui/editor.layout");
		if (!layoutRoot) { Print("[DDM UI] Failed to load Editor layout"); return null; }
		m_Traders = TextListboxWidget.Cast(layoutRoot.FindAnyWidget("Traders"));
		m_Items = TextListboxWidget.Cast(layoutRoot.FindAnyWidget("Items"));
		m_Status = TextWidget.Cast(layoutRoot.FindAnyWidget("Status"));
		m_SelectedLabel = TextWidget.Cast(layoutRoot.FindAnyWidget("SelectedLabel"));
		Widget body = layoutRoot.FindAnyWidget("Body");
		if (body) body.Show(false);
		m_Icons = new DDMIconRack(layoutRoot);
		m_Icons.Tip(layoutRoot.FindAnyWidget("Filter"), "Apply search and category filters");
		m_Icons.Tip(layoutRoot.FindAnyWidget("Advanced"), "Show prices and stock limits");
		m_Icons.Tip(layoutRoot.FindAnyWidget("Create"), "Create trader at your position");
		m_Icons.Tip(layoutRoot.FindAnyWidget("Delete"), "Delete selected trader");
		m_Icons.Tip(layoutRoot.FindAnyWidget("AddClass"), "Add selected classname");
		m_Icons.Tip(layoutRoot.FindAnyWidget("AddHands"), "Add item held in hands");
		m_Icons.Tip(layoutRoot.FindAnyWidget("Close"), "Close editor");
		m_Icons.Tip(layoutRoot.FindAnyWidget("Prev"), "Previous page");
		m_Icons.Tip(layoutRoot.FindAnyWidget("Next"), "Next page");
		m_Icons.Tip(layoutRoot.FindAnyWidget("Place"), "Confirm a captured spawn position after stepping clear");
		m_Icons.Tip(layoutRoot.FindAnyWidget("SaveItem"), "Save permissions, prices and stock for this trader only");
		m_Icons.Tip(layoutRoot.FindAnyWidget("EnableAll"), "Enable every product matching the current filter");
		m_Icons.Tip(layoutRoot.FindAnyWidget("DisableAll"), "Disable every product matching the current filter");
		m_Icons.Tip(layoutRoot.FindAnyWidget("Model"), "Cycle between male, female and terminal traders");
		m_Icons.Tip(layoutRoot.FindAnyWidget("OpenTrader"), "Load the highlighted trader and its catalog");
		m_Icons.Tip(layoutRoot.FindAnyWidget("LoadItem"), "Load the highlighted product into the item rule panel");
		m_Icons.Tip(layoutRoot.FindAnyWidget("ItemDynamic"), "Use the market price curve instead of a fixed price");
		m_Icons.Tip(layoutRoot.FindAnyWidget("Cancel"), "Discard the captured placement without moving the trader");
		SetAdvanced(false);
		MarkAllDirty();
		return layoutRoot;
	}

	override void OnShow() {
		super.OnShow();
		if (!m_Status || !m_Traders || !m_Items) return;
		layoutRoot.Show(true);
		SuppressGameplay();
		Print("[DDM UI] Editor opened");
		PlayerBase player = PlayerBase.Cast(GetGame().GetPlayer());
		if (!player) return;
		m_Seen = player.DDMEditorClientRevision;
		m_Status.SetText("Checking server access...");
		Send(DDMEditorProtocol.LIST);
	}

	override void OnHide() {
		RestoreGameplay();
		Print("[DDM UI] Editor closed");
		super.OnHide();
	}

	void ~DDMEditorMenu() { RestoreGameplay(); }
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

	override void Update(float timeslice) {
		super.Update(timeslice);
		if (m_Icons) m_Icons.Hover(null);
		if (!m_Status || !m_Traders || !m_Items) return;
		PlayerBase player = PlayerBase.Cast(GetGame().GetPlayer());
		if (!player || !player.IsAlive() || player.IsUnconscious() || GetUApi().GetInputByID(UAUIBack).LocalPress()) { Close(); return; }
		if (m_Seen == player.DDMEditorClientRevision) {
			if (m_Snapshot) ApplyDirty();
			return;
		}
		m_Seen = player.DDMEditorClientRevision;
		m_Snapshot = player.DDMEditorSnapshotClient;
		if (!m_Snapshot) return;
		MarkAllDirty();
		ApplyDirty();
	}

	protected EditBoxWidget Field(string key) { return EditBoxWidget.Cast(layoutRoot.FindAnyWidget(key)); }
	protected string ReadText(string key) {
		EditBoxWidget field = Field(key);
		if (field) return field.GetText();
		return "";
	}
	protected void WriteText(string key, string value) {
		EditBoxWidget field = Field(key);
		if (field) field.SetText(value);
	}
	protected bool Checked(string key) {
		CheckBoxWidget field = CheckBoxWidget.Cast(layoutRoot.FindAnyWidget(key));
		return field && field.IsChecked();
	}
	protected void Check(string key, bool value) {
		CheckBoxWidget field = CheckBoxWidget.Cast(layoutRoot.FindAnyWidget(key));
		if (field) field.SetChecked(value);
	}
	protected void SetAdvanced(bool open) {
		m_Advanced = open;
		Widget panel = layoutRoot.FindAnyWidget("AdvancedFields");
		if (panel) panel.Show(open);
		TextWidget more = TextWidget.Cast(layoutRoot.FindAnyWidget("AdvancedCaption"));
		if (more && open) more.SetText("Hide prices & stock");
		else if (more) more.SetText("Show prices & stock");
	}
	protected void ModelLabel() {
		TextWidget modelButton = TextWidget.Cast(layoutRoot.FindAnyWidget("ModelCaption"));
		if (!modelButton) return;
		string caption = "Model: male";
		if (m_Model == "DDM_TraderFemale") caption = "Model: female";
		if (m_Model == "DDM_TradeTerminal") caption = "Model: terminal";
		modelButton.SetText(caption);
	}
	protected DDMEditorTraderRow CurrentTrader() {
		if (!m_Snapshot) return null;
		foreach (DDMEditorTraderRow trader: m_Snapshot.Traders) if (trader.Id == m_Selected) return trader;
		return null;
	}

	protected void MarkAllDirty() {
		m_DirtyTraders = true;
		m_DirtyItems = true;
		m_DirtySelected = true;
		m_DirtyAppearance = true;
		m_DirtyPageInfo = true;
		m_DirtyItemFields = true;
		m_DirtyStatus = true;
	}

	protected void MarkTradersDirty() { m_DirtyTraders = true; m_DirtySelected = true; }
	protected void MarkItemsDirty() { m_DirtyItems = true; m_DirtyItemFields = true; }
	protected void MarkSelectedDirty() { m_DirtySelected = true; }
	protected void MarkAppearanceDirty() { m_DirtyAppearance = true; }
	protected void MarkPageInfoDirty() { m_DirtyPageInfo = true; }
	protected void MarkItemFieldsDirty() { m_DirtyItemFields = true; }
	protected void MarkStatusDirty() { m_DirtyStatus = true; }

	protected void ApplyDirty() {
		if (m_DirtyTraders) ApplyTraders();
		if (m_DirtyItems) ApplyItems();
		if (m_DirtySelected) ApplySelected();
		if (m_DirtyAppearance) ApplyAppearance();
		if (m_DirtyPageInfo) ApplyPageInfo();
		if (m_DirtyItemFields) ApplyItemFields();
		if (m_DirtyStatus) ApplyStatus();
		m_DirtyTraders = false;
		m_DirtyItems = false;
		m_DirtySelected = false;
		m_DirtyAppearance = false;
		m_DirtyPageInfo = false;
		m_DirtyItemFields = false;
		m_DirtyStatus = false;
	}

	protected void ApplyTraders() {
		Widget body = layoutRoot.FindAnyWidget("Body");
		if (body) body.Show(m_Snapshot.Authorized);
		Widget gate = layoutRoot.FindAnyWidget("AccessGate");
		if (gate) gate.Show(!m_Snapshot.Authorized);
		if (!m_Snapshot.Authorized) {
			TextWidget title = TextWidget.Cast(layoutRoot.FindAnyWidget("GateTitle"));
			TextWidget note = TextWidget.Cast(layoutRoot.FindAnyWidget("GateNote"));
			if (title) title.SetText("Editor unavailable");
			if (note) note.SetText("Server administrator access is required.");
		}
		if (!m_Snapshot.Authorized) return;
		if (m_Selected != m_Snapshot.Selected) ClearItemSelection();
		m_Selected = m_Snapshot.Selected;
		m_Page = m_Snapshot.Page;
		m_Traders.ClearItems();
		int selectedRow = -1;
		for (int i = 0; i < m_Snapshot.Traders.Count(); i++) {
			DDMEditorTraderRow row = m_Snapshot.Traders[i];
			string state = "ON";
			if (!row.Enabled) state = "OFF";
			m_Traders.AddItem(string.Format("%1   /   %2   /   %3 items", row.Name, state, row.Count), null, 0);
			if (row.Id == m_Selected) selectedRow = i;
		}
		if (selectedRow >= 0) m_Traders.SelectRow(selectedRow);
	}

	protected void ApplyItems() {
		m_Items.ClearItems();
		bool foundItem = false;
		for (int k = 0; k < m_Snapshot.Items.Count(); k++) {
			DDMEditorItemRow item = m_Snapshot.Items[k];
			string mark = "OFF";
			if (item.Rule.Enabled) mark = "ON";
			m_Items.AddItem(string.Format("%1   /   %2   /   %3   /   Stock %4/%5", item.Label, item.Category, mark, item.Stock, item.Capacity), null, 0);
			if (item.ClassName == m_CurrentItem) { m_Items.SelectRow(k); foundItem = true; }
		}
		if (!foundItem && m_CurrentItem != "") ClearItemSelection();
	}

	protected void ApplySelected() {
		DDMEditorTraderRow trader = CurrentTrader();
		if (trader) {
			m_SelectedLabel.SetText("TRADER  /  " + trader.Name);
			if (m_LoadAppearance) SetAppearance(trader);
		} else {
			m_Selected = "";
			ClearItemSelection();
			m_SelectedLabel.SetText("Select a trader or capture a new position");
		}
		if (m_Snapshot.Captured) m_SelectedLabel.SetText("Captured: " + m_Snapshot.Position.ToString());
		m_LoadAppearance = false;
	}

	protected void ApplyAppearance() {
		DDMEditorTraderRow trader = CurrentTrader();
		if (trader) ModelLabel();
	}

	protected void ApplyPageInfo() {
		TextWidget page = TextWidget.Cast(layoutRoot.FindAnyWidget("PageInfo"));
		if (page) page.SetText(string.Format("Page %1   /   %2 items", m_Page + 1, m_Snapshot.Total));
	}

	protected void ApplyItemFields() {
		DDMEditorTraderRow trader = CurrentTrader();
		if (trader) {
			WriteText("TraderName", trader.Name);
			WriteText("Outfit", trader.Outfit);
		}
	}

	protected void ApplyStatus() {
		m_Status.SetText(m_Snapshot.Status);
		if (!m_Snapshot.Authorized) return;
		bool trader = CurrentTrader() != null;
		AllowControl("SaveTrader", trader);
		AllowControl("Move", trader);
		AllowControl("Duplicate", trader);
		AllowControl("Toggle", trader);
		AllowControl("Delete", trader);
		AllowControl("Place", m_Snapshot.Captured && !m_Snapshot.Pending);
		AllowControl("Cancel", m_Snapshot.Captured);
		AllowControl("Prev", m_Page > 0);
		AllowControl("Next", (m_Page + 1) * DDMEditorProtocol.PAGE_SIZE < m_Snapshot.Total);
		AllowControl("SaveItem", trader && CurrentItemOnPage());
	}

	protected void AllowControl(string key, bool allowed) {
		Widget control = layoutRoot.FindAnyWidget(key);
		if (!control) return;
		control.Enable(allowed);
		TextWidget caption = TextWidget.Cast(control.FindAnyWidget(key + "Caption"));
		if (caption && allowed) caption.SetColor(0xFFE8EAED);
		else if (caption) caption.SetColor(0xFF939BA4);
	}
	protected void SetAppearance(DDMEditorTraderRow row) {
		WriteText("TraderName", row.Name);
		WriteText("Outfit", row.Outfit);
		m_Model = row.Model;
		ModelLabel();
	}
	protected void ClearItemSelection() {
		m_CurrentItem = "";
		AllowControl("SaveItem", false);
		WriteText("ItemClass", "");
		Check("ItemEnabled", false); Check("ItemBuy", false); Check("ItemSell", false); Check("ItemDynamic", false);
		WriteText("BuyValue", ""); WriteText("SellValue", "");
		WriteText("InitialValue", ""); WriteText("MaxValue", "");
	}
	protected bool Send(int op, int mode = 0, bool apply = false) {
		PlayerBase player = PlayerBase.Cast(GetGame().GetPlayer());
		int now = GetGame().GetTime();
		if (!player || (m_SentAt > 0 && now - m_SentAt < 450)) return false;
		m_SentAt = now;
		DDMEditorRequest request = new DDMEditorRequest();
		request.Op = op;
		request.Id = m_Selected;
		DDMEditorTraderRow trader = CurrentTrader();
		if (trader) request.Revision = trader.Revision;
		request.Name = ReadText("TraderName");
		request.Model = m_Model;
		request.Outfit = ReadText("Outfit");
		request.Filter = ReadText("Search");
		request.Category = ReadText("Category");
		request.Page = m_Page;
		request.ActiveOnly = Checked("ActiveOnly");
		request.Mode = mode;
		request.ClassName = m_CurrentItem;
		if (op == DDMEditorProtocol.CLASSNAME) request.ClassName = ReadText("ItemClass");
		request.Enabled = Checked("ItemEnabled");
		if (op == DDMEditorProtocol.BULK) request.Enabled = apply;
		request.Buy = Checked("ItemBuy");
		request.Sell = Checked("ItemSell");
		request.Dynamic = Checked("ItemDynamic");
		request.BuyPrice = ReadText("BuyValue").ToInt();
		request.SellPrice = ReadText("SellValue").ToInt();
		request.InitialStock = ReadText("InitialValue").ToInt();
		request.MaxStock = ReadText("MaxValue").ToInt();
		if ((op == DDMEditorProtocol.HANDS || op == DDMEditorProtocol.CLASSNAME) && !m_Advanced) {
			request.InitialStock = -1;
			request.MaxStock = 0;
		}
		request.Confirm = apply;
		player.DDMEditorSend(request);
		return true;
	}
	protected void RequestPage(int page) {
		int previousPage = m_Page;
		m_Page = page;
		if (!Send(DDMEditorProtocol.LIST)) m_Page = previousPage;
		MarkTradersDirty();
		MarkItemsDirty();
		MarkPageInfoDirty();
	}
	protected bool CurrentItemOnPage() {
		int index = m_Items.GetSelectedRow();
		return m_CurrentItem != "" && index >= 0 && index < m_Snapshot.Items.Count() && m_Snapshot.Items[index].ClassName == m_CurrentItem;
	}
	protected void LoadSelectedItem() {
		int index = m_Items.GetSelectedRow();
		if (index < 0 || index >= m_Snapshot.Items.Count()) return;
		DDMEditorItemRow row = m_Snapshot.Items[index];
		m_CurrentItem = row.ClassName;
		AllowControl("SaveItem", CurrentTrader() != null);
		WriteText("ItemClass", row.ClassName);
		Check("ItemEnabled", row.Rule.Enabled); Check("ItemBuy", row.Rule.Buy); Check("ItemSell", row.Rule.Sell); Check("ItemDynamic", row.Rule.Dynamic);
		WriteText("BuyValue", row.Rule.BuyPrice.ToString()); WriteText("SellValue", row.Rule.SellPrice.ToString());
		WriteText("InitialValue", row.Rule.InitialStock.ToString()); WriteText("MaxValue", row.Rule.MaxStock.ToString());
		m_Status.SetText(string.Format("%1 | global buy base %2 | global stock %3/%4", row.ClassName, row.BaseBuy, row.Stock, row.Capacity));
	}
	override bool OnClick(Widget w, int x, int y, int button) {
		if (!w) return false;
		string key = w.GetName();
		if (key == "Close") { Close(); return true; }
		if (!m_Snapshot || !m_Snapshot.Authorized) return false;
		if (key != "Delete") m_Delete = false;
		if (key == "Model") {
			if (m_Model == "DDM_TraderMale") m_Model = "DDM_TraderFemale";
			else if (m_Model == "DDM_TraderFemale") m_Model = "DDM_TradeTerminal";
			else m_Model = "DDM_TraderMale";
			ModelLabel();
			if (m_Model == "DDM_TradeTerminal") WriteText("Outfit", "");
		}
		else if (key == "Create") {
			if (GetGame().GetTime() - m_SentAt < 450) return true;
			ClearItemSelection();
			m_Selected = ""; m_Page = 0;
			WriteText("TraderName", "General Store");
			WriteText("Outfit", "");
			m_Model = "DDM_TraderMale"; ModelLabel();
			Send(DDMEditorProtocol.CAPTURE);
			MarkAllDirty();
		}
		else if (key == "OpenTrader") {
			int index = m_Traders.GetSelectedRow();
			if (index >= 0 && index < m_Snapshot.Traders.Count()) {
				if (GetGame().GetTime() - m_SentAt < 450) return true;
				if (m_Selected != m_Snapshot.Traders[index].Id) ClearItemSelection();
				m_Selected = m_Snapshot.Traders[index].Id; m_Page = 0; m_LoadAppearance = true;
				Send(DDMEditorProtocol.LIST);
				MarkTradersDirty();
				MarkItemsDirty();
				MarkSelectedDirty();
				MarkAppearanceDirty();
				MarkPageInfoDirty();
			}
		}
		else if (key == "Move" && CurrentTrader()) { SetAppearance(CurrentTrader()); Send(DDMEditorProtocol.CAPTURE, 1); }
		else if (key == "Duplicate" && CurrentTrader()) {
			SetAppearance(CurrentTrader());
			WriteText("TraderName", CurrentTrader().Name + " Copy");
			Send(DDMEditorProtocol.CAPTURE, 2);
		}
		else if (key == "Place" && m_Snapshot.Captured && !m_Snapshot.Pending) {
			Send(DDMEditorProtocol.PLACE);
		}
		else if (key == "Cancel") Send(DDMEditorProtocol.CANCEL);
		else if (key == "SaveTrader") Send(DDMEditorProtocol.SAVE);
		else if (key == "Toggle") Send(DDMEditorProtocol.TOGGLE);
		else if (key == "Delete") {
			if (m_Delete) { Send(DDMEditorProtocol.DELETE, 0, true); m_Delete = false; }
			else { m_Delete = true; m_Status.SetText("Press Delete again to confirm."); }
		}
		else if (key == "Filter" || key == "ActiveOnly") RequestPage(0);
		else if (key == "Prev" && m_Page > 0) RequestPage(m_Page - 1);
		else if (key == "Next" && (m_Page + 1) * DDMEditorProtocol.PAGE_SIZE < m_Snapshot.Total) RequestPage(m_Page + 1);
		else if (key == "LoadItem") LoadSelectedItem();
		else if (key == "SaveItem") {
			if (CurrentItemOnPage()) Send(DDMEditorProtocol.RULE);
			else m_Status.SetText("Load the selected item before saving its rule.");
		}
		else if (key == "AddHands") Send(DDMEditorProtocol.HANDS);
		else if (key == "AddClass") Send(DDMEditorProtocol.CLASSNAME);
		else if (key == "EnableAll") Send(DDMEditorProtocol.BULK, 0, true);
		else if (key == "DisableAll") Send(DDMEditorProtocol.BULK);
		else if (key == "Advanced") SetAdvanced(!m_Advanced);
		else return super.OnClick(w, x, y, button);
		return true;
	}
};