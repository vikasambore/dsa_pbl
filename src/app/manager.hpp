#pragma once

#include "ds/action_stack.hpp"
#include "ds/bol_trie.hpp"
#include "ds/comp_hash.hpp"
#include "ds/comp_tree.hpp"
#include "ds/practice_heap.hpp"
#include "ds/taal_cll.hpp"

#include <string>
#include <vector>

struct RangeQueryResult {
    bool ok = false;
    int total_matras = 0;
    int l = 1;
    int r = 1;
    int sum = 0;
    std::vector<int> per_matra;
};

class AppManager {
public:
    static constexpr int MAX_TAALS = 16;

    AppManager();
    ~AppManager();

    AppManager(const AppManager &) = delete;
    AppManager &operator=(const AppManager &) = delete;

    bool load_all();
    bool save_all() const;

    TaalCycle *find_taal(const std::string &name) const;
    TaalCycle *taal_at(int idx) const {
        return (idx >= 0 && idx < taal_count_) ? taals_[idx] : nullptr;
    }
    int taal_count() const { return taal_count_; }

    TaalCycle *add_taal(const std::string &name,
                        int total_matras,
                        const std::string &vibhags_csv,
                        const std::string &markers_csv,
                        const std::string &theka_csv,
                        const std::string &vilambit_csv = "");
    bool update_taal_vilambit(const std::string &taal_name, const std::string &vilambit_csv);

    CompNode *create_composition(const std::string &title, CompKind kind,
                                 const std::string &taal_name, const std::string &bols_csv,
                                 int start_matra = 1, int layakari = 1,
                                 int repeat_count = 1, int gap_slots = 0,
                                 int difficulty = 2, int parent_id = -1);
    bool update_composition_meta(int comp_id, int start_matra, int layakari,
                                 int repeat_count, int gap_slots);
    bool delete_composition(int comp_id);
    bool insert_bol(int comp_id, int pos, const std::string &symbol, int dur = 1);
    bool edit_bol(int comp_id, int pos, const std::string &symbol, int dur = -1);
    bool delete_bol(int comp_id, int pos);
    bool undo();
    bool redo();
    bool mark_practiced(int comp_id);
    RangeQueryResult query_range_strokes(int comp_id, int l_matra, int r_matra) const;

    void rebuild_indexes();

    CompTree &tree() { return tree_; }
    const CompTree &tree() const { return tree_; }
    CompHashTable &hash_table() { return hash_; }
    const CompHashTable &hash_table() const { return hash_; }
    BolTrie &trie() { return trie_; }
    const BolTrie &trie() const { return trie_; }
    UndoRedoStacks &history() { return history_; }
    const UndoRedoStacks &history() const { return history_; }
    PracticeHeap &practice_heap() { return heap_; }
    const PracticeHeap &practice_heap() const { return heap_; }
    long current_day() const { return current_day_; }

private:
    void clear_taals();
    void index_subtree(CompNode *node);

    TaalCycle *taals_[MAX_TAALS] = {};
    int taal_count_ = 0;
    CompTree tree_;
    CompHashTable hash_;
    BolTrie trie_;
    UndoRedoStacks history_;
    PracticeHeap heap_;
    long current_day_ = 15;
};
