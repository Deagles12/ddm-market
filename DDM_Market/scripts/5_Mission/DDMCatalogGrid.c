// Twelve server rows, reflowed locally. All positions are relative to TradePanel.
class DDMCatalogGrid {
	static const float GRID_LEFT = 0.148;
	static const float GRID_TOP = 0.209;
	static const float GRID_WIDTH = 0.535;
	static const float COLUMN_GAP = 0.006;
	static const float ROW_GAP = 0.009;
	static const float CARD_HEIGHT = 0.172;
	static const float WIDE_CARD_HEIGHT = 0.202;
	static const float FIVE_COLUMNS_AT = 900.0;
	static const float SIX_COLUMNS_AT = 1210.0;

	protected Widget m_Surface;
	protected Widget m_Prev;
	protected Widget m_Next;
	protected Widget m_Page;
	protected int m_Columns;
	protected float m_CheckIn;

	void DDMCatalogGrid(Widget root) {
		m_Surface = root.FindAnyWidget("CatalogSurface");
		m_Prev = root.FindAnyWidget("Prev");
		m_Next = root.FindAnyWidget("Next");
		m_Page = root.FindAnyWidget("PageLabel");
	}

	void Reflow(array<Widget> cards, float elapsed) {
		m_CheckIn -= elapsed;
		if (m_CheckIn > 0 || !m_Surface || !m_Surface.IsVisibleHierarchy()) return;
		m_CheckIn = 0.35;
		float width, height;
		m_Surface.GetScreenSize(width, height);
		if (width <= 0 || height <= 0) return;
		int columns = 4;
		if (width >= SIX_COLUMNS_AT) columns = 6;
		else if (width >= FIVE_COLUMNS_AT) columns = 5;
		if (columns == m_Columns) return;
		m_Columns = columns;
		float cardWidth = (GRID_WIDTH - COLUMN_GAP * (columns - 1)) / columns;
		float cardHeight = CARD_HEIGHT;
		if (columns == 6) cardHeight = WIDE_CARD_HEIGHT;
		for (int index = 0; index < cards.Count(); index++) {
			Widget card = cards[index];
			if (!card) continue;
			int column = index % columns;
			int row = index / columns;
			card.SetPos(GRID_LEFT + column * (cardWidth + COLUMN_GAP), GRID_TOP + row * (cardHeight + ROW_GAP), false);
			card.SetSize(cardWidth, cardHeight, true);
		}
		int rowCount = (cards.Count() + columns - 1) / columns;
		float pageTop = GRID_TOP + rowCount * (cardHeight + ROW_GAP) + 0.006;
		if (m_Prev) m_Prev.SetPos(GRID_LEFT, pageTop);
		if (m_Page) m_Page.SetPos(0.202, pageTop);
		if (m_Next) m_Next.SetPos(0.637, pageTop);
	}

	static void PaintStock(TextWidget stock, DDMRow product, bool inventory) {
		if (!stock || !product) return;
		string description;
		int color = 0xFFB5B8A8;
		if (inventory) {
			description = product.Owned.ToString() + " owned";
			if (product.Sellable < 1) color = 0xFFCFAD94;
		} else if (product.Stock <= 0) {
			description = "Sold out";
			color = 0xFFD59D85;
		} else if (!product.CanBuy) {
			description = "No offer";
			if (product.CanSell) description = "Sell only";
			color = 0xFFCFAD94;
		} else {
			description = "Stock " + product.Stock.ToString();
		}
		stock.SetText(description);
		stock.SetColor(color);
	}
};
