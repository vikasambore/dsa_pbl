#pragma once

#include "ds/bol_dll.hpp"

#include <string>

enum class CompKind {
    Peshkar,
    Kayada,
    Rela,
    Tukda,
    Mukda,
    Palta,
    Tihai
};

/* N-ary tree using left-child / right-sibling links */
struct CompNode {
    int id = 0;
    std::string title;
    CompKind kind = CompKind::Kayada;
    std::string taal_name;
    int layakari = 1;
    int start_matra = 1;
    int repeat_count = 1;
    int gap_slots = 0;
    BolList bols;

    CompNode *parent = nullptr;
    CompNode *first_child = nullptr;
    CompNode *next_sibling = nullptr;
};

class CompTree {
public:
    CompTree() = default;
    ~CompTree();

    CompTree(const CompTree &) = delete;
    CompTree &operator=(const CompTree &) = delete;

    CompNode *create_node(const std::string &title,
                          CompKind kind,
                          const std::string &taal_name,
                          int start_matra = 1,
                          int layakari = 1,
                          int repeat_count = 1,
                          int gap_slots = 0,
                          int explicit_id = -1);

    bool add_root(CompNode *root);
    bool add_child(CompNode *parent, CompNode *child);
    bool detach_node(CompNode *node);
    void delete_subtree(CompNode *node);

    CompNode *find_by_id(int id) const;
    int root_count() const { return root_count_; }
    CompNode *root_at(int idx) const {
        return (idx >= 0 && idx < root_count_) ? roots_[idx] : nullptr;
    }
    int count_nodes() const;
    void print_tree() const;
    void clear();

    static std::string kind_to_str(CompKind kind);
    static CompKind str_to_kind(const std::string &s);

private:
    CompNode *find_in_subtree(CompNode *node, int id) const;
    int count_subtree(const CompNode *node) const;
    void print_subtree(const CompNode *node, const std::string &prefix, bool is_last) const;
    void free_subtree(CompNode *node);

    static constexpr int MAX_ROOTS = 128;
    CompNode *roots_[MAX_ROOTS] = {};
    int root_count_ = 0;
    int next_id_ = 1;
};
