#pragma once

/* Array-backed Segment Tree for O(log M) range queries over matras */
class SegTree {
public:
    SegTree() = default;
    ~SegTree();

    SegTree(const SegTree &) = delete;
    SegTree &operator=(const SegTree &) = delete;

    void clear();
    void build(const int values[], int n);
    void update(int index, int new_val);
    int range_sum(int l, int r) const;

    int size() const { return n_; }
    int tree_capacity() const { return cap_; }

private:
    void build_rec(const int values[], int node, int start, int end);
    void update_rec(int node, int start, int end, int idx, int val);
    int query_rec(int node, int start, int end, int l, int r) const;

    int *tree_ = nullptr;
    int n_ = 0;
    int cap_ = 0;
};
