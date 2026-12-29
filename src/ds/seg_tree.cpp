#include "ds/seg_tree.hpp"

SegTree::~SegTree() {
    clear();
}

void SegTree::clear() {
    delete[] tree_;
    tree_ = nullptr;
    n_ = 0;
    cap_ = 0;
}

void SegTree::build(const int values[], int n) {
    clear();
    if (!values || n <= 0) return;
    n_ = n;
    cap_ = 4 * n_;
    tree_ = new int[cap_]();
    build_rec(values, 1, 0, n_ - 1);
}

void SegTree::build_rec(const int values[], int node, int start, int end) {
    if (start == end) {
        tree_[node] = values[start];
        return;
    }
    int mid = start + (end - start) / 2;
    build_rec(values, 2 * node, start, mid);
    build_rec(values, 2 * node + 1, mid + 1, end);
    tree_[node] = tree_[2 * node] + tree_[2 * node + 1];
}

void SegTree::update(int index, int new_val) {
    if (!tree_ || index < 0 || index >= n_) return;
    update_rec(1, 0, n_ - 1, index, new_val);
}

void SegTree::update_rec(int node, int start, int end, int idx, int val) {
    if (start == end) {
        tree_[node] = val;
        return;
    }
    int mid = start + (end - start) / 2;
    if (idx <= mid) update_rec(2 * node, start, mid, idx, val);
    else update_rec(2 * node + 1, mid + 1, end, idx, val);
    tree_[node] = tree_[2 * node] + tree_[2 * node + 1];
}

int SegTree::range_sum(int l, int r) const {
    if (!tree_ || n_ == 0 || l > r) return 0;
    if (l < 0) l = 0;
    if (r >= n_) r = n_ - 1;
    return query_rec(1, 0, n_ - 1, l, r);
}

int SegTree::query_rec(int node, int start, int end, int l, int r) const {
    if (r < start || end < l) return 0;
    if (l <= start && end <= r) return tree_[node];
    int mid = start + (end - start) / 2;
    return query_rec(2 * node, start, mid, l, r) +
           query_rec(2 * node + 1, mid + 1, end, l, r);
}
