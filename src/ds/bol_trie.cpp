#include "ds/bol_trie.hpp"
#include "core/normalize.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>

BolTrie::BolTrie() {
    root_ = new TrieNode();
    node_count_ = 1;
}

BolTrie::~BolTrie() {
    free_subtree(root_);
}

void BolTrie::free_subtree(TrieNode *node) {
    if (!node) return;
    for (int i = 0; i < TrieNode::ALPHABET; i++) {
        if (node->children[i]) free_subtree(node->children[i]);
    }
    delete node;
}

void BolTrie::clear() {
    free_subtree(root_);
    root_ = new TrieNode();
    node_count_ = 1;
}

int BolTrie::char_index(char ch) {
    unsigned char uc = static_cast<unsigned char>(std::tolower(static_cast<unsigned char>(ch)));
    if (uc >= 'a' && uc <= 'z') return uc - 'a';
    if (uc == '-') return 26;
    return -1;
}

void BolTrie::insert_bol(const std::string &word) {
    std::string trimmed = str_trim(word);
    if (trimmed.empty()) return;

    TrieNode *cur = root_;
    for (char ch : trimmed) {
        int idx = char_index(ch);
        if (idx < 0) continue;
        if (!cur->children[idx]) {
            cur->children[idx] = new TrieNode();
            node_count_++;
        }
        cur = cur->children[idx];
    }
    cur->is_end = true;
    cur->canonical = trimmed;
}

void BolTrie::insert_comp_prefix(const std::string &prefix, int comp_id) {
    std::string trimmed = str_trim(prefix);
    if (trimmed.empty()) return;

    TrieNode *cur = root_;
    for (char ch : trimmed) {
        int idx = char_index(ch);
        if (idx < 0) continue;
        if (!cur->children[idx]) {
            cur->children[idx] = new TrieNode();
            node_count_++;
        }
        cur = cur->children[idx];
    }

    for (int i = 0; i < cur->comp_count; i++) {
        if (cur->comp_ids[i] == comp_id) return;
    }
    if (cur->comp_count < TrieNode::MAX_IDS) {
        cur->comp_ids[cur->comp_count++] = comp_id;
    }
}

TrieNode *BolTrie::walk(const std::string &prefix) const {
    TrieNode *cur = root_;
    for (char ch : prefix) {
        int idx = char_index(ch);
        if (idx < 0) continue;
        if (!cur->children[idx]) return nullptr;
        cur = cur->children[idx];
    }
    return cur;
}

void BolTrie::collect_words(const TrieNode *node, std::vector<std::string> &out, int max_results) const {
    if (!node || static_cast<int>(out.size()) >= max_results) return;
    if (node->is_end && !node->canonical.empty()) {
        out.push_back(node->canonical);
    }
    for (int i = 0; i < TrieNode::ALPHABET; i++) {
        if (node->children[i]) collect_words(node->children[i], out, max_results);
    }
}

void BolTrie::collect_ids(const TrieNode *node, std::vector<int> &out, int max_results) const {
    if (!node || static_cast<int>(out.size()) >= max_results) return;
    for (int i = 0; i < node->comp_count && static_cast<int>(out.size()) < max_results; i++) {
        int id = node->comp_ids[i];
        if (std::find(out.begin(), out.end(), id) == out.end()) {
            out.push_back(id);
        }
    }
    for (int i = 0; i < TrieNode::ALPHABET; i++) {
        if (node->children[i]) collect_ids(node->children[i], out, max_results);
    }
}

std::vector<std::string> BolTrie::autocomplete(const std::string &prefix, int max_results) const {
    std::vector<std::string> out;
    std::string trimmed = str_trim(prefix);
    const TrieNode *node = walk(trimmed);
    if (!node) return out;
    collect_words(node, out, max_results);
    return out;
}

std::vector<int> BolTrie::search_comps_by_prefix(const std::string &prefix, int max_results) const {
    std::vector<int> out;
    std::string trimmed = str_trim(prefix);
    if (trimmed.empty()) return out;
    const TrieNode *node = walk(trimmed);
    if (!node) return out;
    collect_ids(node, out, max_results);
    return out;
}

int BolTrie::load_bols_file(const std::string &path) {
    std::ifstream in(path);
    if (!in) return -1;

    std::string line;
    int loaded = 0;
    while (std::getline(in, line)) {
        std::string trimmed = str_trim(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;
        insert_bol(trimmed);
        loaded++;
    }
    return loaded;
}
