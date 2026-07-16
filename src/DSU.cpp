#include "../include/DSU.h"

DSU::DSU(int n_) : parent(new int[n_]), rank_(new int[n_]), n(n_) {
    for (int i = 0; i < n; ++i) { parent[i] = i; rank_[i] = 0; }
}

DSU::~DSU() { delete[] parent; delete[] rank_; }

int DSU::find(int x) {
    // TODO: if (parent[x] != x) parent[x] = find(parent[x]);  return parent[x];
    return x;
}

bool DSU::unionSet(int a, int b) {
    // TODO: ra = find(a), rb = find(b); if equal -> false (cycle).
    //       Attach lower rank under higher; if equal rank, bump one.
    (void)a; (void)b;
    return false;
}
