# dsu.py — Port of DSU.h / DSU.cpp
# Disjoint Set Union for Kruskal's cycle check.
# Path compression + union by rank -> near O(1) amortised.


class DSU:
    """Disjoint Set Union — same parent[]/rank_[] logic as C++."""

    def __init__(self, n):
        self.parent = list(range(n))
        self.rank_ = [0] * n
        self.n = n

    def find(self, x):
        """Find with path compression."""
        if self.parent[x] != x:
            self.parent[x] = self.find(self.parent[x])
        return self.parent[x]

    def union_set(self, a, b):
        """Union by rank.  Returns False if already in the same set (= cycle)."""
        ra = self.find(a)
        rb = self.find(b)
        if ra == rb:
            return False

        if self.rank_[ra] < self.rank_[rb]:
            self.parent[ra] = rb
        elif self.rank_[ra] > self.rank_[rb]:
            self.parent[rb] = ra
        else:
            self.parent[rb] = ra
            self.rank_[ra] += 1
        return True
