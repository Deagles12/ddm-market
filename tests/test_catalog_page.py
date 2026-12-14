"""Host differential model, not Enforce timings or a runtime test."""
import unittest
from statistics import median
from timeit import repeat
import tracemalloc
from pathlib import Path
from itertools import product

SERVER = (Path(__file__).resolve().parents[1] / "DDM_Market/scripts/4_World/DDMServer.c").read_text(encoding="utf-8")
SIZE = 20


def reference(rows, category, query, active, first):
    matches = [r for r in rows if (not category or category == r[1].lower())
               and query in r[0] and (not active or r[2])]
    return len(matches), matches[first:first+SIZE]


def bounded(rows, category, query, active, first):
    if not active and not category and not query and first >= 0:
        return len(rows), rows[first:first+SIZE]
    page = []
    total = 0
    for row in rows:
        if category and category != row[1].lower():
            continue
        if query and query not in row[0]:
            continue
        if active and not row[2]:
            continue
        if total >= first and len(page) < SIZE:
            page.append(row)
        total += 1
    return total, page


class CatalogPage(unittest.TestCase):
    def test_page_and_total(self):
        rows = [("item%d" % i, ("Tools", "General")[i % 2], i % 3 != 0) for i in range(10000)]
        for n, category, query, active, first in product(
                (0, 19, 20, 21, 10000), ("", "tools", "missing"), ("", "1", "missing"),
                (False, True), (0, SIZE, 9980, 10000)):
            args = rows[:n], category, query, active, first
            self.assertEqual(reference(*args), bounded(*args))

    def test_server_page_is_bounded(self):
        body = SERVER.split("protected int CollectEditorPage(", 1)[1].split("  void Init()", 1)[0]
        self.assertNotIn("m_Products.Get(", body)
        self.assertNotIn("new array", body)
        self.assertIn("pageItems.Count() < DDMEditorProtocol.PAGE_SIZE", body)
        self.assertIn("activeOnly && !EditorAllows(", body)
        self.assertLess(body.index("pageItems.Insert("), body.index("total++;"))
        self.assertIn("total = CollectEditorPage(selected.Zone,", SERVER)

    def test_no_repeated_zone_scan_for_sort(self):
        body = SERVER.split("protected int ProductSortScore(", 1)[1].split("return product.BuyPrice();", 1)[0]
        self.assertNotIn("Zones.Find(", body)
        self.assertIn("GetZoneStock(zoneIndex, product)", body)

def benchmark():
    rows = [("item%d" % i, "Tools", True) for i in range(10000)]
    catalog = {row[0]: row for row in rows}

    def previous(active):
        candidates = []
        for row in rows:
            group = row[1].lower()
            candidates.append(row[0])
        total = 0
        page = []
        for key in candidates:
            row = catalog.get(key)
            if not row or (active and not row[2]):
                continue
            group = row[1].lower()
            if total >= SIZE and len(page) < SIZE:
                page.append(row)
            total += 1
        return total, page

    for active in (False, True):
        before = lambda: previous(active)
        after = lambda: bounded(rows, "", "", active, SIZE)
        assert before() == after()
        for label, func in (("before", before), ("after", after)):
            tracemalloc.start()
            func()
            peak = tracemalloc.get_traced_memory()[1]
            tracemalloc.stop()
            us = median(repeat(func, number=100, repeat=5)) * 10000
            print(f"Python model: active={active} {label}: {us:.2f} us/query, {peak} B peak")


if __name__ == "__main__":
    benchmark()
