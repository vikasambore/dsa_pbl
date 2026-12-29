#include "ds/comp_tree.hpp"
#include "core/normalize.hpp"

#include <iostream>

CompTree::~CompTree() {
    clear();
}

void CompTree::clear() {
    for (int i = 0; i < root_count_; i++) {
        free_subtree(roots_[i]);
        roots_[i] = nullptr;
    }
    root_count_ = 0;
    next_id_ = 1;
}

void CompTree::free_subtree(CompNode *node) {
    if (!node) return;
    CompNode *child = node->first_child;
    while (child) {
        CompNode *next = child->next_sibling;
        free_subtree(child);
        child = next;
    }
    delete node;
}

CompNode *CompTree::create_node(const std::string &title,
                                CompKind kind,
                                const std::string &taal_name,
                                int start_matra,
                                int layakari,
                                int repeat_count,
                                int gap_slots,
                                int explicit_id) {
    auto *node = new CompNode();
    if (explicit_id > 0) {
        node->id = explicit_id;
        if (explicit_id >= next_id_) next_id_ = explicit_id + 1;
    } else {
        node->id = next_id_++;
    }
    node->title = title;
    node->kind = kind;
    node->taal_name = taal_name;
    node->start_matra = start_matra > 0 ? start_matra : 1;
    node->layakari = layakari > 0 ? layakari : 1;
    node->repeat_count = repeat_count > 0 ? repeat_count : 1;
    node->gap_slots = gap_slots >= 0 ? gap_slots : 0;
    return node;
}

bool CompTree::add_root(CompNode *root) {
    if (!root || root_count_ >= MAX_ROOTS) return false;
    root->parent = nullptr;
    root->next_sibling = nullptr;
    roots_[root_count_++] = root;
    return true;
}

bool CompTree::add_child(CompNode *parent, CompNode *child) {
    if (!parent || !child) return false;
    child->parent = parent;
    child->next_sibling = nullptr;

    if (!parent->first_child) {
        parent->first_child = child;
    } else {
        CompNode *cur = parent->first_child;
        while (cur->next_sibling) cur = cur->next_sibling;
        cur->next_sibling = child;
    }
    return true;
}

bool CompTree::detach_node(CompNode *node) {
    if (!node) return false;

    if (!node->parent) {
        for (int i = 0; i < root_count_; i++) {
            if (roots_[i] == node) {
                for (int j = i; j < root_count_ - 1; j++) {
                    roots_[j] = roots_[j + 1];
                }
                roots_[--root_count_] = nullptr;
                node->next_sibling = nullptr;
                return true;
            }
        }
        return false;
    }

    CompNode *parent = node->parent;
    CompNode *prev = nullptr;
    CompNode *cur = parent->first_child;
    while (cur && cur != node) {
        prev = cur;
        cur = cur->next_sibling;
    }
    if (!cur) return false;

    if (prev) {
        prev->next_sibling = cur->next_sibling;
    } else {
        parent->first_child = cur->next_sibling;
    }
    node->parent = nullptr;
    node->next_sibling = nullptr;
    return true;
}

void CompTree::delete_subtree(CompNode *node) {
    if (!node) return;
    detach_node(node);
    free_subtree(node);
}

CompNode *CompTree::find_in_subtree(CompNode *node, int id) const {
    if (!node) return nullptr;
    if (node->id == id) return node;
    for (CompNode *c = node->first_child; c; c = c->next_sibling) {
        CompNode *found = find_in_subtree(c, id);
        if (found) return found;
    }
    return nullptr;
}

CompNode *CompTree::find_by_id(int id) const {
    for (int i = 0; i < root_count_; i++) {
        CompNode *found = find_in_subtree(roots_[i], id);
        if (found) return found;
    }
    return nullptr;
}

int CompTree::count_subtree(const CompNode *node) const {
    if (!node) return 0;
    int total = 1;
    for (const CompNode *c = node->first_child; c; c = c->next_sibling) {
        total += count_subtree(c);
    }
    return total;
}

int CompTree::count_nodes() const {
    int total = 0;
    for (int i = 0; i < root_count_; i++) {
        total += count_subtree(roots_[i]);
    }
    return total;
}

void CompTree::print_subtree(const CompNode *node, const std::string &prefix, bool is_last) const {
    if (!node) return;
    std::cout << prefix;
    if (!prefix.empty()) std::cout << (is_last ? "`-- " : "|-- ");

    std::cout << "[" << node->id << "] " << node->title
              << " (" << kind_to_str(node->kind) << ", " << node->taal_name
              << ", start=" << node->start_matra
              << ", bols=" << node->bols.count();
    if (node->kind == CompKind::Tihai) {
        std::cout << ", R=" << node->repeat_count << ", D=" << node->gap_slots;
    }
    if (node->layakari > 1) {
        std::cout << ", " << node->layakari << "x";
    }
    std::cout << ")\n";

    std::string child_prefix = prefix + (prefix.empty() ? "  " : (is_last ? "    " : "|   "));
    for (const CompNode *c = node->first_child; c; c = c->next_sibling) {
        print_subtree(c, child_prefix, c->next_sibling == nullptr);
    }
}

void CompTree::print_tree() const {
    if (root_count_ == 0) {
        std::cout << "(no compositions)\n";
        return;
    }
    for (int i = 0; i < root_count_; i++) {
        print_subtree(roots_[i], "", true);
    }
}

std::string CompTree::kind_to_str(CompKind kind) {
    switch (kind) {
        case CompKind::Peshkar: return "PESHKAR";
        case CompKind::Kayada:  return "KAYADA";
        case CompKind::Rela:    return "RELA";
        case CompKind::Tukda:   return "TUKDA";
        case CompKind::Mukda:   return "MUKDA";
        case CompKind::Palta:   return "PALTA";
        case CompKind::Tihai:   return "TIHAI";
    }
    return "KAYADA";
}

CompKind CompTree::str_to_kind(const std::string &s) {
    std::string lower = str_to_lower(str_trim(s));
    if (lower == "peshkar") return CompKind::Peshkar;
    if (lower == "rela")    return CompKind::Rela;
    if (lower == "tukda")   return CompKind::Tukda;
    if (lower == "mukda")   return CompKind::Mukda;
    if (lower == "palta")   return CompKind::Palta;
    if (lower == "tihai")   return CompKind::Tihai;
    return CompKind::Kayada;
}
