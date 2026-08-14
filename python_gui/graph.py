# graph.py — Port of Graph.h / Graph.cpp
# UNIT 6 — Weighted undirected graph, adjacency-list representation.
# Includes hand-written Dijkstra (with MinHeap) and Kruskal (with DSU + merge sort).

import sys
from doubly_linked_list import DoublyLinkedList
from min_heap import MinHeap
from dsu import DSU


class AdjNode:
    """One entry in an adjacency list — same fields as C++."""

    def __init__(self, dest, weight):
        self.dest = dest
        self.weight = weight           # live travel time
        self.base_weight = weight      # free-flow, for reset_traffic()
        self.next = None


class Edge:
    """Flat edge struct for Kruskal."""

    def __init__(self, src=0, dest=0, weight=0):
        self.src = src
        self.dest = dest
        self.weight = weight


class Graph:
    """Adjacency-list graph — mirrors every method of the C++ Graph class."""

    def __init__(self, vertices):
        self.V = vertices
        self.adj = [None] * vertices          # array of linked-list heads
        self.names = [""] * vertices           # hub names, parallel array

    # ---- basic ops ---------------------------------------------------

    def set_hub_name(self, v, name):
        self.names[v] = name

    def hub_name(self, v):
        return self.names[v]

    def vertex_count(self):
        return self.V

    def find_hub_by_name(self, name):
        for i in range(self.V):
            if self.names[i] == name:
                return i
        return -1

    def edge_weight(self, u, v):
        """Return the live weight of edge u-v, or -1 if no such road."""
        p = self.adj[u]
        while p is not None:
            if p.dest == v:
                return p.weight
            p = p.next
        return -1

    def add_edge(self, u, v, w):
        """Insert into BOTH adjacency lists (undirected)."""
        node_u = AdjNode(v, w)
        node_u.next = self.adj[u]
        self.adj[u] = node_u

        node_v = AdjNode(u, w)
        node_v.next = self.adj[v]
        self.adj[v] = node_v

    def update_weight(self, u, v, new_w):
        """Traffic jam — update both directions.  base_weight left intact."""
        found_u = False
        p = self.adj[u]
        while p is not None:
            if p.dest == v:
                p.weight = new_w
                found_u = True
                break
            p = p.next

        found_v = False
        p = self.adj[v]
        while p is not None:
            if p.dest == u:
                p.weight = new_w
                found_v = True
                break
            p = p.next

        return found_u and found_v

    def remove_edge(self, u, v):
        """Roadblock — remove from both lists."""
        found_u = False
        prev = None
        p = self.adj[u]
        while p is not None:
            if p.dest == v:
                if prev is None:
                    self.adj[u] = p.next
                else:
                    prev.next = p.next
                found_u = True
                break
            prev = p
            p = p.next

        found_v = False
        prev = None
        p = self.adj[v]
        while p is not None:
            if p.dest == u:
                if prev is None:
                    self.adj[v] = p.next
                else:
                    prev.next = p.next
                found_v = True
                break
            prev = p
            p = p.next

        return found_u and found_v

    def reset_traffic(self):
        """Restore every edge's weight to its base (free-flow) value."""
        for i in range(self.V):
            p = self.adj[i]
            while p is not None:
                p.weight = p.base_weight
                p = p.next

    def get_all_edges(self):
        """Return list of (u, v, weight) with u < v (for display)."""
        edges = []
        for u in range(self.V):
            p = self.adj[u]
            while p is not None:
                if u < p.dest:
                    edges.append((u, p.dest, p.weight))
                p = p.next
        return edges

    # ---- Dijkstra ----------------------------------------------------

    def dijkstra(self, src, dest):
        """
        Shortest path from src to dest using the hand-built MinHeap.
        Returns (DoublyLinkedList path, total_time).
        Returns (None, 0) if unreachable.
        """
        INF = sys.maxsize
        dist = [INF] * self.V
        parent = [-1] * self.V
        done = [False] * self.V
        dist[src] = 0

        heap = MinHeap(self.V)
        for i in range(self.V):
            heap.insert(i, dist[i])

        while not heap.is_empty():
            top = heap.extract_min()
            u = top.vertex

            if dist[u] == INF:
                break                         # remaining are unreachable
            if u == dest:
                break                         # shortest path finalised

            done[u] = True

            # Relax every neighbour of u
            p = self.adj[u]
            while p is not None:
                if (not done[p.dest] and dist[u] != INF
                        and dist[u] + p.weight < dist[p.dest]):
                    dist[p.dest] = dist[u] + p.weight
                    parent[p.dest] = u
                    heap.decrease_key(p.dest, dist[p.dest])
                p = p.next

        if dist[dest] == INF:
            return None, 0

        total_time = dist[dest]

        # Walk parent[] backwards, inserting at FRONT so the list
        # emerges in src -> dest order.
        path = DoublyLinkedList()
        v = dest
        while v != -1:
            path.insert_at_front(v)
            v = parent[v]

        return path, total_time

    # ---- Kruskal -----------------------------------------------------

    def _collect_edges(self):
        """Each undirected edge once (u < dest)."""
        edges = []
        for u in range(self.V):
            p = self.adj[u]
            while p is not None:
                if u < p.dest:
                    edges.append(Edge(u, p.dest, p.weight))
                p = p.next
        return edges

    def _merge(self, edges, left, mid, right):
        temp = []
        i, j = left, mid + 1
        while i <= mid and j <= right:
            if edges[i].weight <= edges[j].weight:
                temp.append(edges[i])
                i += 1
            else:
                temp.append(edges[j])
                j += 1
        while i <= mid:
            temp.append(edges[i])
            i += 1
        while j <= right:
            temp.append(edges[j])
            j += 1
        for k in range(len(temp)):
            edges[left + k] = temp[k]

    def _merge_sort(self, edges, left, right):
        if left >= right:
            return
        mid = left + (right - left) // 2
        self._merge_sort(edges, left, mid)
        self._merge_sort(edges, mid + 1, right)
        self._merge(edges, left, mid, right)

    def kruskal_mst(self):
        """
        Returns (list-of-Edge, total_cost).
        Uses hand-written merge sort + DSU — no stdlib sort.
        """
        all_edges = self._collect_edges()
        m = len(all_edges)
        if m > 0:
            self._merge_sort(all_edges, 0, m - 1)

        dsu = DSU(self.V)
        total_cost = 0
        mst = []
        for i in range(m):
            if len(mst) >= self.V - 1:
                break
            if dsu.union_set(all_edges[i].src, all_edges[i].dest):
                mst.append(all_edges[i])
                total_cost += all_edges[i].weight

        return mst, total_cost
