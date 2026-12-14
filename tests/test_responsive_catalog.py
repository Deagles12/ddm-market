"""Screen-space contracts for native widget slots; actual rendering needs DayZ."""
from itertools import combinations
from pathlib import Path
import re
import unittest

BASE = Path(__file__).resolve().parents[1] / "DDM_Market"
LAYOUT = (BASE / "gui/market.layout").read_text(encoding="utf-8")
GRID = (BASE / "scripts/5_Mission/DDMCatalogGrid.c").read_text(encoding="utf-8")
MENU = (BASE / "scripts/5_Mission/DDMMenu.c").read_text(encoding="utf-8")
DATA = (BASE / "scripts/3_Game/DDMData.c").read_text(encoding="utf-8")
PAGE_SIZE = int(re.search(r"MAX_ROWS\s*=\s*(\d+);", DATA)[1])
CONST = {k: float(v) for k, v in re.findall(r"const float (\w+) = ([\d.]+);", GRID)}


def box(name):
    return tuple(map(float, re.search(
        rf"WidgetClass {name} \{{ position ([\d.]+) ([\d.]+) size ([\d.]+) ([\d.]+)", LAYOUT
    ).groups()))


class ResponsiveCatalog(unittest.TestCase):
    def test_native_resolution_contract_and_pixel_bounds(self):
        root_x, root_y, root_w, root_h = box("DDMRoot")
        panel_x, panel_y, panel_w, panel_h = box("CatalogSurface")
        for screen_w, screen_h, expected in [(1280, 720, 4), (1366, 768, 4), (1600, 900, 5), (1920, 1080, 6), (2560, 1440, 6)]:
            with self.subTest(screen=(screen_w, screen_h)):
                pixels_x, pixels_y = screen_w * root_w, screen_h * root_h
                surface_pixels = panel_w * pixels_x
                columns = 6 if surface_pixels >= CONST["SIX_COLUMNS_AT"] else 5 if surface_pixels >= CONST["FIVE_COLUMNS_AT"] else 4
                self.assertEqual(columns, expected)
                w = (CONST["GRID_WIDTH"] - CONST["COLUMN_GAP"] * (columns-1)) / columns
                rows = (PAGE_SIZE + columns - 1) // columns
                h = (CONST["GRID_HEIGHT"] - (rows - 1) * CONST["ROW_GAP"]) / rows
                slots = []
                for i in range(PAGE_SIZE):
                    x = CONST["GRID_LEFT"] + (i % columns) * (w + CONST["COLUMN_GAP"])
                    y = CONST["GRID_TOP"] + (i // columns) * (h + CONST["ROW_GAP"])
                    self.assertGreaterEqual(x, panel_x)
                    self.assertGreaterEqual(y, panel_y)
                    self.assertLessEqual(x+w, panel_x + panel_w)
                    self.assertLessEqual(y+h, panel_y + panel_h)
                    slots.append(((root_x + x*root_w)*screen_w, (root_y + y*root_h)*screen_h, w*pixels_x, h*pixels_y))
                for (x, y, w_px, h_px), (xx, yy, ww, hh) in combinations(slots, 2):
                    self.assertTrue(x+w_px <= xx or xx+ww <= x or y+h_px <= yy or yy+hh <= y)
                self.assertGreater(w*pixels_x, 150)
                self.assertEqual(len(set(s[0] for s in slots)), expected)
                self.assertEqual(len(slots), 24)
                self.assertLessEqual(CONST["GRID_TOP"] + CONST["GRID_HEIGHT"] + .014 + box("Next")[3], panel_y + panel_h)
        self.assertIn("m_Surface.GetScreenSize(width, height)", GRID)
        self.assertIn("if (columns == m_Columns) return", GRID)
        self.assertIn("m_CatalogGrid.Reflow(m_Cards, timeslice)", MENU)

    def test_prices_and_stock_are_distinct_reads(self):
        self.assertEqual(LAYOUT.count("TextWidgetClass CardStock {"), PAGE_SIZE)
        self.assertIn("m_CardStockLabels.Insert(stockLabel)", MENU)
        self.assertIn("PaintStock(m_CardStockLabels[k], product, m_Tab == 2)", MENU)
        self.assertIn('description = "x" + product.Owned.ToString()', GRID)
        self.assertIn('description = "x" + product.Stock.ToString()', GRID)
        self.assertIn('description = "x0"', GRID)
        self.assertIn('description = "Sell"', GRID)
        sx, sy, sw, sh = box("CardStock")
        px, py, pw, ph = box("CardPrice0")
        self.assertLessEqual(px + pw, sx)
        self.assertLessEqual(sx + sw, 1)
        self.assertLessEqual(sy + sh, 1)
        self.assertGreater(sy, box("CardTitle0")[1])

    def test_max_uses_confirmed_dynamic_total_without_submitting(self):
        helper = MENU.split("protected int AffordableQuantity(", 1)[1].split("protected void StepPurchase", 1)[0]
        for condition in ("!HasConfirmedQuote()", "row.Stock < 1", "QtyLimit(row)", "LineTotal(row, n)", "cost <= m_Snapshot.Balance"):
            self.assertIn(condition, helper)
        click = MENU.split('if (name == "CartMax")', 1)[1].split('if (name == "StatsToggle")', 1)[0]
        self.assertIn("AffordableQuantity(Selected())", click)
        self.assertNotIn("Send(", click)

    def test_trade_sidebar_and_header(self):
        for names in (["FavoritesView", "InventoryView", "MarketTab", "CategoryHeader"] + ["Category%d" % i for i in range(8)] + ["CategoryPrev", "CategoryNext"],
                      ["TraderLabel", "SearchChrome", "OrdersTab", "OverviewTab", "Balance", "Refresh", "Close"]):
            for first, second in combinations(names, 2):
                x,y,w,h = box(first)
                a,b,c,d = box(second)
                self.assertTrue(x+w <= a or a+c <= x or y+h <= b or b+d <= y, (first,second))
