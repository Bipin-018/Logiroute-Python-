# verify.py — Automated check of the five exact values from the C++ run.
# This script uses only the data-structure modules (no GUI).

import sys
import os

# Ensure we can import sibling modules
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from graph import Graph
from order import Order
from order_tree import OrderTree

MAX_HUBS = 15


def load_map(graph, path):
    with open(path, "r") as f:
        lines = f.readlines()
    tokens = []
    for line in lines:
        stripped = line.strip()
        if not stripped or stripped.startswith("#"):
            continue
        parts = stripped.split()
        i = 0
        while i < len(parts):
            if parts[i] == "#":
                break
            tokens.append(parts[i])
            i += 1
    pos = 0
    assert tokens[pos] == "HUBS"; pos += 1
    hub_count = int(tokens[pos]); pos += 1
    for _ in range(hub_count):
        hub_id = int(tokens[pos]); pos += 1
        name = tokens[pos]; pos += 1
        graph.set_hub_name(hub_id, name)
    assert tokens[pos] == "EDGES"; pos += 1
    edge_count = int(tokens[pos]); pos += 1
    for _ in range(edge_count):
        u = int(tokens[pos]); pos += 1
        v = int(tokens[pos]); pos += 1
        w = int(tokens[pos]); pos += 1
        graph.add_edge(u, v, w)


def main():
    graph = Graph(MAX_HUBS)
    script_dir = os.path.dirname(os.path.abspath(__file__))
    map_path = os.path.join(script_dir, "..", "data", "kathmandu_map.txt")
    load_map(graph, map_path)

    passed = 0
    failed = 0

    # --- Test 1: Kalanki(1) -> Koteshwor(2), no traffic = 26 ---
    path, total = graph.dijkstra(1, 2)
    expect = 26
    status = "PASS" if total == expect else "FAIL"
    if total != expect:
        failed += 1
    else:
        passed += 1
    print(f"[{status}] Kalanki -> Koteshwor, no traffic: got {total}, expected {expect}")
    if path:
        hubs = path.get_all_hubs()
        print(f"       Path: {' -> '.join(graph.hub_name(h) for h in hubs)}")

    # --- Test 2: Same route, Kalanki-Balkhu jammed to 50 -> 35 ---
    graph.update_weight(1, 13, 50)  # jam Kalanki <-> Balkhu
    path2, total2 = graph.dijkstra(1, 2)
    expect2 = 35
    status2 = "PASS" if total2 == expect2 else "FAIL"
    if total2 != expect2:
        failed += 1
    else:
        passed += 1
    print(f"[{status2}] Kalanki -> Koteshwor, Kalanki-Balkhu jammed: got {total2}, expected {expect2}")
    if path2:
        hubs2 = path2.get_all_hubs()
        print(f"       Path: {' -> '.join(graph.hub_name(h) for h in hubs2)}")

    # Reset traffic for clean state
    graph.reset_traffic()

    # --- Test 3: Kruskal MST total = 107 ---
    mst, mst_total = graph.kruskal_mst()
    expect3 = 107
    status3 = "PASS" if mst_total == expect3 else "FAIL"
    if mst_total != expect3:
        failed += 1
    else:
        passed += 1
    print(f"[{status3}] Kruskal MST total: got {mst_total}, expected {expect3}")
    print(f"       MST edges ({len(mst)}):")
    for e in mst:
        print(f"         {graph.hub_name(e.src)} -- {graph.hub_name(e.dest)} ({e.weight})")

    # --- Test 4: Plain BST height, orders 1001-1015 = 15 ---
    bst = OrderTree(avl_enabled=False)
    for i in range(15):
        bst.insert(Order(1001 + i, f"Customer{i+1}", 0, 1))
    h_bst = bst.height()
    expect4 = 15
    status4 = "PASS" if h_bst == expect4 else "FAIL"
    if h_bst != expect4:
        failed += 1
    else:
        passed += 1
    print(f"[{status4}] Plain BST height (1001-1015): got {h_bst}, expected {expect4}")

    # --- Test 5: AVL height, orders 1001-1015 = 4 ---
    avl = OrderTree(avl_enabled=True)
    for i in range(15):
        avl.insert(Order(1001 + i, f"Customer{i+1}", 0, 1))
    h_avl = avl.height()
    expect5 = 4
    status5 = "PASS" if h_avl == expect5 else "FAIL"
    if h_avl != expect5:
        failed += 1
    else:
        passed += 1
    print(f"[{status5}] AVL height (1001-1015): got {h_avl}, expected {expect5}")

    print(f"\n{'='*50}")
    print(f"Results: {passed} passed, {failed} failed out of 5")
    if failed > 0:
        print("VERIFICATION FAILED")
        return 1
    else:
        print("ALL TESTS PASSED")
        return 0


if __name__ == "__main__":
    sys.exit(main())
