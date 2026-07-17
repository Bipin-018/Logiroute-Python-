#include "../include/DSU.h"

DSU::DSU(int n_) : parent(new int[n_]), rank_(new int[n_]), n(n_) {
    for (int i = 0; i < n; ++i) { parent[i] = i; rank_[i] = 0; }
}

DSU::~DSU() { delete[] parent; delete[] rank_; }

int DSU::find(int x) {
    if (parent[x] != x) parent[x] = find(parent[x]);
    return parent[x];
}

bool DSU::unionSet(int a, int b) {
    int ra = find(a);
    int rb = find(b);
    if (ra == rb) return false;   // already connected -> would form a cycle

    if (rank_[ra] < rank_[rb]) {
        parent[ra] = rb;
    } else if (rank_[ra] > rank_[rb]) {
        parent[rb] = ra;
    } else {
        parent[rb] = ra;
        ++rank_[ra];
    }
    return true;
}
