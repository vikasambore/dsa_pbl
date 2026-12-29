#include "ds/bol_dll.hpp"
#include "core/normalize.hpp"

#include <iostream>
#include <vector>

BolList::~BolList() {
    clear();
}

bool BolList::is_rest_symbol(const std::string &sym) {
    return sym == "-" || sym == "S" || sym == "s";
}

void BolList::clear() {
    BolNode *cur = head_;
    while (cur) {
        BolNode *next = cur->next;
        delete cur;
        cur = next;
    }
    head_ = nullptr;
    tail_ = nullptr;
    cursor_ = nullptr;
    count_ = 0;
}

void BolList::push_back(const std::string &symbol, int duration_slots) {
    if (duration_slots <= 0) duration_slots = 1;
    auto *node = new BolNode{symbol, is_rest_symbol(symbol), duration_slots, tail_, nullptr};

    if (!head_) {
        head_ = tail_ = cursor_ = node;
    } else {
        tail_->next = node;
        tail_ = node;
    }
    count_++;
}

BolNode *BolList::get_at(int index) const {
    if (index < 0 || index >= count_) return nullptr;
    if (index <= count_ / 2) {
        BolNode *cur = head_;
        for (int i = 0; i < index; i++) cur = cur->next;
        return cur;
    }
    BolNode *cur = tail_;
    for (int i = count_ - 1; i > index; i--) cur = cur->prev;
    return cur;
}

bool BolList::insert_at(int index, const std::string &symbol, int duration_slots) {
    if (index < 0 || index > count_) return false;
    if (duration_slots <= 0) duration_slots = 1;

    if (index == count_) {
        push_back(symbol, duration_slots);
        cursor_ = tail_;
        return true;
    }

    BolNode *target = get_at(index);
    auto *node = new BolNode{symbol, is_rest_symbol(symbol), duration_slots, target->prev, target};

    if (target->prev) {
        target->prev->next = node;
    } else {
        head_ = node;
    }
    target->prev = node;
    cursor_ = node;
    count_++;
    return true;
}

bool BolList::insert_before_cursor(const std::string &symbol, int duration_slots) {
    if (!cursor_) {
        push_back(symbol, duration_slots);
        return true;
    }
    int idx = cursor_index();
    return insert_at(idx, symbol, duration_slots);
}

bool BolList::insert_after_cursor(const std::string &symbol, int duration_slots) {
    if (!cursor_) {
        push_back(symbol, duration_slots);
        return true;
    }
    int idx = cursor_index();
    return insert_at(idx + 1, symbol, duration_slots);
}

void BolList::unlink_and_delete(BolNode *node, std::string *removed_symbol, int *removed_dur) {
    if (removed_symbol) *removed_symbol = node->symbol;
    if (removed_dur) *removed_dur = node->duration_slots;

    if (node->prev) {
        node->prev->next = node->next;
    } else {
        head_ = node->next;
    }
    if (node->next) {
        node->next->prev = node->prev;
    } else {
        tail_ = node->prev;
    }

    if (cursor_ == node) {
        cursor_ = node->next ? node->next : node->prev;
    }
    delete node;
    count_--;
}

bool BolList::delete_at(int index, std::string *removed_symbol, int *removed_dur) {
    BolNode *node = get_at(index);
    if (!node) return false;
    unlink_and_delete(node, removed_symbol, removed_dur);
    return true;
}

bool BolList::delete_at_cursor(std::string *removed_symbol, int *removed_dur) {
    if (!cursor_) return false;
    unlink_and_delete(cursor_, removed_symbol, removed_dur);
    return true;
}

bool BolList::edit_at(int index, const std::string &symbol, int duration_slots,
                      std::string *old_symbol, int *old_dur) {
    BolNode *node = get_at(index);
    if (!node) return false;
    if (old_symbol) *old_symbol = node->symbol;
    if (old_dur) *old_dur = node->duration_slots;

    node->symbol = symbol;
    node->is_rest = is_rest_symbol(symbol);
    if (duration_slots > 0) node->duration_slots = duration_slots;
    cursor_ = node;
    return true;
}

bool BolList::edit_at_cursor(const std::string &symbol, int duration_slots) {
    if (!cursor_) return false;
    cursor_->symbol = symbol;
    cursor_->is_rest = is_rest_symbol(symbol);
    if (duration_slots > 0) cursor_->duration_slots = duration_slots;
    return true;
}

bool BolList::move_left() {
    if (!cursor_ || !cursor_->prev) return false;
    cursor_ = cursor_->prev;
    return true;
}

bool BolList::move_right() {
    if (!cursor_ || !cursor_->next) return false;
    cursor_ = cursor_->next;
    return true;
}

bool BolList::set_cursor(int index) {
    BolNode *node = get_at(index);
    if (!node) return false;
    cursor_ = node;
    return true;
}

int BolList::cursor_index() const {
    if (!cursor_) return -1;
    int idx = 0;
    for (BolNode *cur = head_; cur; cur = cur->next, idx++) {
        if (cur == cursor_) return idx;
    }
    return -1;
}

int BolList::sum_durations() const {
    int sum = 0;
    for (BolNode *cur = head_; cur; cur = cur->next) {
        sum += cur->duration_slots;
    }
    return sum;
}

int BolList::last_duration() const {
    return tail_ ? tail_->duration_slots : 0;
}

void BolList::copy_from(const BolList &other) {
    clear();
    for (BolNode *cur = other.head_; cur; cur = cur->next) {
        push_back(cur->symbol, cur->duration_slots);
    }
}

void BolList::load_csv(const std::string &csv) {
    clear();
    std::string trimmed = str_trim(csv);
    if (trimmed.empty()) return;

    std::vector<std::string> toks = str_split(trimmed, ',');
    for (std::string &tok : toks) {
        tok = str_trim(tok);
        if (!tok.empty()) push_back(tok, 1);
    }
}

std::string BolList::to_csv() const {
    std::string out;
    for (BolNode *cur = head_; cur; cur = cur->next) {
        if (!out.empty()) out += ",";
        out += cur->symbol;
    }
    return out;
}

void BolList::print(bool show_cursor) const {
    for (BolNode *cur = head_; cur; cur = cur->next) {
        if (cur != head_) std::cout << " ";
        if (show_cursor && cur == cursor_) {
            std::cout << "[" << cur->symbol << "]";
        } else {
            std::cout << cur->symbol;
        }
    }
    std::cout << "\n";
}
