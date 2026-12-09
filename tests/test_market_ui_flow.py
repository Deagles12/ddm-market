"""Source contracts for market presentation and client-side safety."""
from pathlib import Path
import unittest


SOURCE = (Path(__file__).resolve().parents[1] / "DDM_Market/scripts/5_Mission/DDMMenu.c").read_text(encoding="utf-8")


class MarketUiFlow(unittest.TestCase):
    def test_market_modal_captures_input_and_restores_hud(self):
        menu = (Path(__file__).resolve().parents[1] / "DDM_Market/scripts/5_Mission/DDMMenu.c").read_text(encoding="utf-8")
        show = menu.split("override void OnShow()", 1)[1].split("override void OnHide()", 1)[0]
        hide = menu.split("override void OnHide()", 1)[1].split("void ~DDMMenu()", 1)[0]
        self.assertIn("SuppressGameplay()", show)
        self.assertIn("RestoreGameplay()", hide)
        for method in ("ActiveInputExcludes", "ActiveInputRestriction"):
            self.assertIn("Add" + method, menu)
            self.assertIn("Remove" + method, menu)
        for method in ("ShowHudUI", "ShowQuickbarUI"):
            self.assertIn(method + "(false)", menu)
            self.assertIn(method + "(true)", menu)

    def test_cart_has_visible_contents_and_selected_item_removal(self):
        self.assertIn('FindAnyWidget("CartContents")', SOURCE)
        self.assertIn('name == "CartRemove"', SOURCE)
        self.assertIn('m_Cart.RemoveOrdered(removeIndex)', SOURCE)

    def test_preview_has_single_owner_and_no_temporary_attachment_spawn(self):
        clear = SOURCE.split("protected void ClearPreview()", 1)[1].split("protected void ClearAllPreviews()", 1)[0]
        self.assertLess(clear.index("SetItem(null)"), clear.index("ObjectDelete(m_PreviewEntity)"))
        self.assertNotIn("m_PreviewCache", SOURCE)
        self.assertNotIn("CreateObjectEx(attachmentClass", SOURCE)
        self.assertNotIn("CreateObjectEx(className", SOURCE.split("protected void ToggleTryOn", 1)[1])
        self.assertIn("m_PreviewRefreshAt", SOURCE)

    def test_card_models_are_bounded_and_released_before_menu_exit(self):
        setup = SOURCE.split("override Widget Init()", 1)[1].split("override void OnShow()", 1)[0]
        self.assertIn("i < DDMProtocol.MAX_ROWS", setup)
        teardown = SOURCE.split("protected void ReleaseCardPreview", 1)[1].split("protected void QueueCardPreview", 1)[0]
        self.assertLess(teardown.index("SetItem(null)"), teardown.index("ObjectDelete("))
        self.assertIn('QueueCardPreview(k, "")', SOURCE)
        self.assertIn('foreach (DDMCardPreview thumbnail: m_CardPreviews) ReleaseCardPreview(thumbnail);', SOURCE)
        self.assertIn('if (m_Tab == 2 && row.Owned <= 0) continue;', SOURCE)

    def test_explicit_sort_and_filter_options_reuse_catalog_requests(self):
        layout = (Path(__file__).resolve().parents[1] / "DDM_Market/gui/market.layout").read_text(encoding="utf-8")
        for name in ("FilterAll", "FilterOwned", "FilterFavorites", "SortPrice", "SortDemand", "SortValue"):
            self.assertIn(f"ButtonWidgetClass {name} ", layout)
            self.assertIn(f'name == "{name}"', SOURCE)
        for option, tab in (("FilterAll", "MarketTab"), ("FilterOwned", "InventoryView"), ("FilterFavorites", "FavoritesView")):
            self.assertIn(f'if (name == "{option}") name = "{tab}";', SOURCE)
        self.assertIn('if (name == "SortDemand") chosenSort = 1;', SOURCE)
        self.assertIn('if (name == "SortValue") chosenSort = 2;', SOURCE)
        self.assertNotIn("m_SortMode = (m_SortMode + 1)", SOURCE)
        self.assertIn('m_Page = 0;\n\t\t\t\t\tSend(DDMProtocol.REFRESH, "");', SOURCE)

    def test_live_rpc_actions_require_confirmed_page(self):
        self.assertIn("m_Page == m_Snapshot.Page", SOURCE)
        self.assertIn("m_Filter == m_SentFilter && !m_LocalFilterActive", SOURCE)

    def test_metrics_render_on_dirty_detail(self):
        self.assertIn("RenderMetrics(r, held);", SOURCE)
        self.assertNotIn("\n\t\tDetail();", SOURCE)


if __name__ == "__main__":
    unittest.main()
