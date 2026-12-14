// Text tints used for runtime content, aligned with the native graphite atlas.
class DDMTheme {
	static const int PRIMARY_TEXT = 0xFFF0F1F2;
	static const int SECONDARY_TEXT = 0xFFA3ABB4;
	static const int PRICE_ACCENT = 0xFFD5A15D;
};

class DDMMetricCell {
	Widget Root;
	ImageWidget Glyph;
	TextWidget Number;
	TextWidget Label;
	string GlyphName;
};

class DDMIconRack {
	protected ref array<ref DDMMetricCell> m_Cells = new array<ref DDMMetricCell>();
	protected ref map<Widget, string> m_Tips = new map<Widget, string>();
	protected int m_Next;
	protected TextWidget m_Hint;
	protected string m_LastHint;
	protected bool m_HintDirty = true;
	protected Widget m_HoverWidget;
	protected Widget m_HoverButton;
	protected bool m_HoverMatches;

	void DDMIconRack(Widget root) {
		m_Hint = TextWidget.Cast(root.FindAnyWidget("HoverHint"));
		for (int i = 0; i < 14; i++) {
			Widget cell = root.FindAnyWidget("Metric" + i.ToString());
			if (!cell) continue;
			DDMMetricCell entry = new DDMMetricCell();
			entry.Root = cell;
			entry.Glyph = ImageWidget.Cast(cell.FindAnyWidget("MetricGlyph"));
			entry.Number = TextWidget.Cast(cell.FindAnyWidget("MetricNumber"));
			entry.Label = TextWidget.Cast(cell.FindAnyWidget("MetricLabel"));
			if (entry.Glyph && entry.Number) m_Cells.Insert(entry);
			cell.Show(false);
		}
	}

	void Tip(Widget target, string text) {
		if (target && (!m_Tips.Contains(target) || m_Tips.Get(target) != text)) { m_Tips.Set(target, text); m_HintDirty = true; }
	}

	void Begin() { m_Next = 0; }

	void Number(string icon, string value, string tip) {
		if (value == "" || m_Next >= m_Cells.Count()) return;
		DDMMetricCell cell = m_Cells[m_Next++];
		if (cell.GlyphName != icon) {
			string art = icon;
			if (icon == "buy" || icon == "sell") art = "coins";
			cell.Glyph.LoadImageFile(0, "set:ddm_icons image:" + art);
			cell.Glyph.SetImage(0);
			cell.Glyph.SetColor(GlyphColor(icon));
			cell.GlyphName = icon;
		}
		cell.Number.SetText(value);
		if (cell.Label) cell.Label.SetText(MetricLabel(icon));
		cell.Root.Show(true);
		Tip(cell.Root, tip);
	}

	static string MetricLabel(string icon) {
		if (icon == "buy") return "Buy price";
		if (icon == "sell") return "Sell price";
		if (icon == "stock") return "In stock";
		if (icon == "grid") return "Size";
		if (icon == "yield") return "CR / cell";
		if (icon == "demand") return "Demand";
		if (icon == "up" || icon == "down") return "Price trend";
		if (icon == "shield") return "Condition";
		if (icon == "weight") return "Weight";
		if (icon == "ammo") return "Capacity";
		if (icon == "liquid") return "Volume";
		if (icon == "stack") return "Quantity";
		if (icon == "cargo") return "Cargo cells";
		if (icon == "caliber") return "Caliber";
		return "Value";
	}
	static int GlyphColor(string icon) {
		if (icon == "coins" || icon == "buy" || icon == "demand") return DDMTheme.PRICE_ACCENT;
		return DDMTheme.SECONDARY_TEXT;
	}

	void End() {
		for (int i = m_Next; i < m_Cells.Count(); i++) m_Cells[i].Root.Show(false);
	}

	bool Hover(Widget button) {
		Widget w = GetWidgetUnderCursor();
		if (!m_HintDirty && m_HoverWidget == w && m_HoverButton == button) return m_HoverMatches;
		m_HintDirty = false;
		m_HoverWidget = w;
		m_HoverButton = button;
		bool matches = false;
		string hint = "";
		while (w) {
			if (w == button) matches = true;
			if (hint == "" && m_Tips.Contains(w)) hint = m_Tips.Get(w);
			w = w.GetParent();
		}
		if (m_Hint && hint != m_LastHint) {
			m_Hint.SetText(hint);
			m_LastHint = hint;
		}
		m_HoverMatches = matches;
		return matches;
	}

	static string NumberText(float amount) {
		float rounded = Math.Round(amount * 100) / 100.0;
		return rounded.ToString();
	}

	static string ConditionName(int state) {
		if (state == GameConstants.STATE_PRISTINE) return "Pristine";
		if (state == GameConstants.STATE_WORN) return "Worn";
		if (state == GameConstants.STATE_DAMAGED) return "Damaged";
		if (state == GameConstants.STATE_BADLY_DAMAGED) return "Badly damaged";
		if (state == GameConstants.STATE_RUINED) return "Ruined";
		return "";
	}

	static string ReadCaliber(string path) {
		string ammo;
		GetGame().ConfigGetText(path + " ammo", ammo);
		array<string> parts = new array<string>();
		ammo.Split("_", parts);
		foreach (string part: parts) {
			if (part.Length() < 2 || part.Length() > 12) continue;
			if ("0123456789".IndexOf(part.Substring(0,1)) < 0) continue;
			if (part.Contains("x") || part.Contains("Gauge") || part.Contains("Win")) return part;
		}
		return "";
	}
};