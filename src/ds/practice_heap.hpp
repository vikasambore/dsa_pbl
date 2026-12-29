#pragma once

#include <string>
#include <vector>

struct PracticeItem {
    int comp_id = 0;
    std::string name;
    long last_practiced_day = 0;
    int practice_count = 0;
    int difficulty = 2;
    double priority_score = 0.0;
};

/* Array-backed Binary Max-Heap: most neglected composition stays at index 0 */
class PracticeHeap {
public:
    explicit PracticeHeap(int capacity = 64);
    ~PracticeHeap();

    PracticeHeap(const PracticeHeap &) = delete;
    PracticeHeap &operator=(const PracticeHeap &) = delete;

    static double compute_score(long last_day, int count, int difficulty, long current_day);

    void clear();
    void push(const PracticeItem &item);
    bool pop_max(PracticeItem &out);
    const PracticeItem *peek_max() const { return size_ > 0 ? &data_[0] : nullptr; }

    void upsert(const PracticeItem &item, long current_day);
    bool mark_practiced(int comp_id, long current_day);
    bool remove_by_id(int comp_id);
    void recompute_all(long current_day);

    std::vector<PracticeItem> top_n(int n) const;
    std::vector<PracticeItem> all_items() const;
    int size() const { return size_; }
    bool is_empty() const { return size_ == 0; }

private:
    void grow();
    void sift_up(int idx);
    void sift_down(int idx);
    void swap_items(int i, int j);
    int find_index(int comp_id) const;

    PracticeItem *data_ = nullptr;
    int size_ = 0;
    int capacity_ = 0;
};
