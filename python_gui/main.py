# main.py — Entry point for LogiRoute Kathmandu (Python/Tkinter port)
# Loads the map data, builds the Graph, and launches the GUI.

import os
import sys
import tkinter as tk

from graph import Graph
from gui import LogiRouteGUI

MAX_HUBS = 15


def load_map(graph, path):
    """Parse kathmandu_map.txt into the Graph.  Returns True on success."""
    try:
        with open(path, "r") as f:
            lines = f.readlines()
    except FileNotFoundError:
        return False

    tokens = []
    for line in lines:
        stripped = line.strip()
        if not stripped or stripped.startswith("#"):
            continue
        parts = stripped.split()
        i = 0
        while i < len(parts):
            if parts[i] == "#":
                break                      # skip inline comments
            tokens.append(parts[i])
            i += 1

    pos = 0

    # ---- HUBS section ----
    if pos >= len(tokens) or tokens[pos] != "HUBS":
        return False
    pos += 1
    hub_count = int(tokens[pos]); pos += 1
    for _ in range(hub_count):
        hub_id = int(tokens[pos]); pos += 1
        name   = tokens[pos];     pos += 1
        graph.set_hub_name(hub_id, name)

    # ---- EDGES section ----
    if pos >= len(tokens) or tokens[pos] != "EDGES":
        return False
    pos += 1
    edge_count = int(tokens[pos]); pos += 1
    for _ in range(edge_count):
        u = int(tokens[pos]); pos += 1
        v = int(tokens[pos]); pos += 1
        w = int(tokens[pos]); pos += 1
        graph.add_edge(u, v, w)

    return True


def main():
    graph = Graph(MAX_HUBS)

    # Try several paths for the map file
    script_dir = os.path.dirname(os.path.abspath(__file__))
    candidates = [
        os.path.join(script_dir, "..", "data", "kathmandu_map.txt"),
        os.path.join(script_dir, "data", "kathmandu_map.txt"),
        "data/kathmandu_map.txt",
    ]
    loaded = False
    for path in candidates:
        if load_map(graph, path):
            loaded = True
            break
    if not loaded:
        print("[warn] map file not found — city map is empty")

    root = tk.Tk()
    app = LogiRouteGUI(root, graph)
    root.mainloop()


if __name__ == "__main__":
    main()
