#pragma once

#include <string>

/* Doubly linked list node for a bol or rest inside a phrase */
struct BolNode {
    std::string symbol;
    bool is_rest;
    int duration_slots;
    BolNode *prev;
    BolNode *next;
};

class BolList {
public:
    BolList() = default;
    ~BolList();

    BolList(const BolList &) = delete;
    BolList &operator=(const BolList &) = delete;

    void clear();
    void push_back(const std::string &symbol, int duration_slots = 1);
    bool insert_at(int index, const std::string &symbol, int duration_slots = 1);
    bool insert_before_cursor(const std::string &symbol, int duration_slots = 1);
    bool insert_after_cursor(const std::string &symbol, int duration_slots = 1);
    bool delete_at(int index, std::string *removed_symbol = nullptr, int *removed_dur = nullptr);
    bool delete_at_cursor(std::string *removed_symbol = nullptr, int *removed_dur = nullptr);
    bool edit_at(int index, const std::string &symbol, int duration_slots = -1,
                 std::string *old_symbol = nullptr, int *old_dur = nullptr);
    bool edit_at_cursor(const std::string &symbol, int duration_slots = -1);

    bool move_left();
    bool move_right();
    bool set_cursor(int index);
    int cursor_index() const;

    BolNode *get_at(int index) const;
    int sum_durations() const;
    int last_duration() const;
    int count() const { return count_; }
    BolNode *head() const { return head_; }
    BolNode *tail() const { return tail_; }
    BolNode *cursor() const { return cursor_; }

    void copy_from(const BolList &other);
    void load_csv(const std::string &csv);
    std::string to_csv() const;
    void print(bool show_cursor = false) const;

private:
    static bool is_rest_symbol(const std::string &sym);
    void unlink_and_delete(BolNode *node, std::string *removed_symbol, int *removed_dur);

    BolNode *head_ = nullptr;
    BolNode *tail_ = nullptr;
    BolNode *cursor_ = nullptr;
    int count_ = 0;
};
