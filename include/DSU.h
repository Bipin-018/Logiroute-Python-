#ifndef DSU_H
#define DSU_H

// Disjoint Set Union for Kruskal's cycle check.
// Path compression + union by rank -> near O(1) amortized.
class DSU {
private:
    int* parent;
    int* rank_;
    int  n;

public:
    DSU(int n);
    ~DSU();

    int  find(int x);                // with path compression
    bool unionSet(int a, int b);     // false if already same set (= cycle)
};

#endif
