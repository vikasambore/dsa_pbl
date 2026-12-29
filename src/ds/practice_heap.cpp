#include "ds/practice_heap.hpp"

#include <algorithm>

PracticeHeap::PracticeHeap(int capacity)
    : capacity_(capacity > 0 ? capacity : 64) {
    data_ = new PracticeItem[capacity_];
}

PracticeHeap::~PracticeHeap() {
    delete[] data_;
}

double PracticeHeap::compute_score(long last_day, int count, int difficulty, long current_day) {
    long days_since = current_day - last_day;
    if (days_since < 0) days_since = 0;
    if (difficulty < 1) difficulty = 1;
    if (difficulty > 5) difficulty = 5;
    if (count < 0) count = 0;
    return (static_cast<double>(days_since) + 1.0) *
           (1.0 + 0.25 * difficulty) /
           (1.0 + 0.1 * count);
}

void PracticeHeap::clear() {
    size_ = 0;
}

void PracticeHeap::grow() {
    int new_cap = capacity_ * 2;
    auto *next = new PracticeItem[new_cap];
    for (int i = 0; i < size_; i++) next[i] = data_[i];
    delete[] data_;
    data_ = next;
    capacity_ = new_cap;
}

void PracticeHeap::swap_items(int i, int j) {
    PracticeItem tmp = data_[i];
    data_[i] = data_[j];
    data_[j] = tmp;
}

void PracticeHeap::sift_up(int idx) {
    while (idx > 0) {
        int parent = (idx - 1) / 2;
        if (data_[idx].priority_score <= data_[parent].priority_score) break;
        swap_items(idx, parent);
        idx = parent;
    }
}

void PracticeHeap::sift_down(int idx) {
    while (true) {
        int left = 2 * idx + 1;
        int right = 2 * idx + 2;
        int largest = idx;

        if (left < size_ && data_[left].priority_score > data_[largest].priority_score) {
            largest = left;
        }
        if (right < size_ && data_[right].priority_score > data_[largest].priority_score) {
            largest = right;
        }
        if (largest == idx) break;
        swap_items(idx, largest);
        idx = largest;
    }
}

int PracticeHeap::find_index(int comp_id) const {
    for (int i = 0; i < size_; i++) {
        if (data_[i].comp_id == comp_id) return i;
    }
    return -1;
}

void PracticeHeap::push(const PracticeItem &item) {
    if (size_ >= capacity_) grow();
    data_[size_] = item;
    sift_up(size_);
    size_++;
}

bool PracticeHeap::pop_max(PracticeItem &out) {
    if (size_ == 0) return false;
    out = data_[0];
    data_[0] = data_[--size_];
    if (size_ > 0) sift_down(0);
    return true;
}

void PracticeHeap::upsert(const PracticeItem &item, long current_day) {
    PracticeItem copy = item;
    copy.priority_score = compute_score(copy.last_practiced_day, copy.practice_count,
                                        copy.difficulty, current_day);
    int idx = find_index(copy.comp_id);
    if (idx >= 0) {
        data_[idx] = copy;
        sift_up(idx);
        sift_down(idx);
    } else {
        push(copy);
    }
}

bool PracticeHeap::mark_practiced(int comp_id, long current_day) {
    int idx = find_index(comp_id);
    if (idx < 0) return false;

    data_[idx].last_practiced_day = current_day;
    data_[idx].practice_count++;
    data_[idx].priority_score = compute_score(data_[idx].last_practiced_day,
                                              data_[idx].practice_count,
                                              data_[idx].difficulty,
                                              current_day);
    sift_up(idx);
    sift_down(idx);
    return true;
}

bool PracticeHeap::remove_by_id(int comp_id) {
    int idx = find_index(comp_id);
    if (idx < 0) return false;

    data_[idx] = data_[--size_];
    if (idx < size_) {
        sift_up(idx);
        sift_down(idx);
    }
    return true;
}

void PracticeHeap::recompute_all(long current_day) {
    for (int i = 0; i < size_; i++) {
        data_[i].priority_score = compute_score(data_[i].last_practiced_day,
                                                data_[i].practice_count,
                                                data_[i].difficulty,
                                                current_day);
    }
    for (int i = (size_ / 2) - 1; i >= 0; i--) {
        sift_down(i);
    }
}

std::vector<PracticeItem> PracticeHeap::top_n(int n) const {
    std::vector<PracticeItem> out;
    if (n <= 0 || size_ == 0) return out;

    PracticeHeap copy(size_);
    for (int i = 0; i < size_; i++) copy.push(data_[i]);

    int limit = std::min(n, size_);
    for (int i = 0; i < limit; i++) {
        PracticeItem item;
        if (copy.pop_max(item)) out.push_back(item);
    }
    return out;
}

std::vector<PracticeItem> PracticeHeap::all_items() const {
    std::vector<PracticeItem> out;
    out.reserve(size_);
    for (int i = 0; i < size_; i++) out.push_back(data_[i]);
    return out;
}
