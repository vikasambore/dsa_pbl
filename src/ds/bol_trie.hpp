#pragma once

#include <string>
#include <vector>

struct TrieNode {
    static constexpr int ALPHABET = 27; /* 0..25 = a..z, 26 = '-' */
    static constexpr int MAX_IDS  = 32;

    TrieNode *children[ALPHABET] = {};
    bool is_end = false;
    std::string canonical;
    int comp_ids[MAX_IDS] = {};
    int comp_count = 0;
};

/* Trie for O(L) bol autocomplete and bol-prefix composition lookup */
class BolTrie {
public:
    BolTrie();
    ~BolTrie();

    BolTrie(const BolTrie &) = delete;
    BolTrie &operator=(const BolTrie &) = delete;

    void insert_bol(const std::string &word);
    void insert_comp_prefix(const std::string &prefix, int comp_id);
    std::vector<std::string> autocomplete(const std::string &prefix, int max_results = 20) const;
    std::vector<int> search_comps_by_prefix(const std::string &prefix, int max_results = 32) const;

    int load_bols_file(const std::string &path);
    void clear();
    int node_count() const { return node_count_; }

private:
    static int char_index(char ch);
    TrieNode *walk(const std::string &prefix) const;
    void collect_words(const TrieNode *node, std::vector<std::string> &out, int max_results) const;
    void collect_ids(const TrieNode *node, std::vector<int> &out, int max_results) const;
    void free_subtree(TrieNode *node);

    TrieNode *root_ = nullptr;
    int node_count_ = 0;
};
