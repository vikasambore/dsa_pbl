#include "app/manager.hpp"
#include "core/normalize.hpp"
#include "ds/seg_tree.hpp"
#include "ds/timeline.hpp"
#include "io/storage.hpp"

#include <sstream>

AppManager::AppManager() = default;

AppManager::~AppManager() {
    history_.clear(tree_);
    clear_taals();
}

void AppManager::clear_taals() {
    for (int i = 0; i < taal_count_; i++) {
        delete taals_[i];
        taals_[i] = nullptr;
    }
    taal_count_ = 0;
}

bool AppManager::load_all() {
    history_.clear(tree_);
    clear_taals();

    taal_count_ = load_taals_file("data/taals.txt", taals_, MAX_TAALS);
    if (taal_count_ <= 0) return false;

    load_compositions_file("data/compositions.txt", tree_);
    rebuild_indexes();
    load_practice_file("data/practice.txt", heap_, tree_, current_day_);
    return true;
}

bool AppManager::save_all() const {
    bool ok0 = save_taals_file("data/taals.txt", taals_, taal_count_);
    bool ok1 = save_compositions_file("data/compositions.txt", tree_);
    bool ok2 = save_practice_file("data/practice.txt", heap_);
    return ok0 && ok1 && ok2;
}

TaalCycle *AppManager::find_taal(const std::string &name) const {
    std::string target = str_to_lower(str_trim(name));
    for (int i = 0; i < taal_count_; i++) {
        if (str_to_lower(taals_[i]->name()) == target) return taals_[i];
    }
    return nullptr;
}

TaalCycle *AppManager::add_taal(const std::string &name,
                                int total_matras,
                                const std::string &vibhags_csv,
                                const std::string &markers_csv,
                                const std::string &theka_csv,
                                const std::string &vilambit_csv) {
    std::string clean_name = str_trim(name);
    if (clean_name.empty() || taal_count_ >= MAX_TAALS || find_taal(clean_name)) {
        return nullptr;
    }

    std::ostringstream line;
    line << clean_name << "|" << total_matras << "|"
         << str_trim(vibhags_csv) << "|"
         << str_trim(markers_csv) << "|"
         << str_trim(theka_csv);
    if (!str_trim(vilambit_csv).empty()) {
        line << "|" << str_trim(vilambit_csv);
    }

    auto *taal = new TaalCycle();
    if (!taal->parse_line(line.str())) {
        delete taal;
        return nullptr;
    }
    taals_[taal_count_++] = taal;
    return taal;
}

bool AppManager::update_taal_vilambit(const std::string &taal_name, const std::string &vilambit_csv) {
    TaalCycle *taal = find_taal(taal_name);
    if (!taal) return false;
    return taal->set_vilambit_csv(vilambit_csv);
}

void AppManager::index_subtree(CompNode *node) {
    if (!node) return;
    hash_.insert(node->title, node);
    if (node->bols.head()) {
        trie_.insert_comp_prefix(node->bols.head()->symbol, node->id);
    }
    for (CompNode *c = node->first_child; c; c = c->next_sibling) {
        index_subtree(c);
    }
}

void AppManager::rebuild_indexes() {
    hash_.clear();
    trie_.clear();
    trie_.load_bols_file("data/bols.txt");
    for (int i = 0; i < tree_.root_count(); i++) {
        index_subtree(tree_.root_at(i));
    }
}

CompNode *AppManager::create_composition(const std::string &title, CompKind kind,
                                         const std::string &taal_name, const std::string &bols_csv,
                                         int start_matra, int layakari,
                                         int repeat_count, int gap_slots,
                                         int difficulty, int parent_id) {
    std::string clean_title = str_trim(title);
    if (clean_title.empty() || hash_.find(clean_title)) return nullptr;

    TaalCycle *taal = find_taal(taal_name);
    if (!taal) return nullptr;
    if (start_matra < 1 || start_matra > taal->total_matras()) return nullptr;

    CompNode *node = tree_.create_node(clean_title, kind, taal->name(),
                                       start_matra, layakari, repeat_count, gap_slots);
    node->bols.load_csv(bols_csv);

    if (parent_id > 0) {
        CompNode *parent = tree_.find_by_id(parent_id);
        if (!parent) {
            delete node;
            return nullptr;
        }
        history_.record_add_variation(tree_, parent, node);
    } else {
        tree_.add_root(node);
    }

    hash_.insert(node->title, node);
    if (node->bols.head()) {
        trie_.insert_comp_prefix(node->bols.head()->symbol, node->id);
    }

    PracticeItem p;
    p.comp_id = node->id;
    p.name = node->title;
    p.last_practiced_day = current_day_ - 1;
    p.practice_count = 0;
    p.difficulty = difficulty;
    heap_.upsert(p, current_day_);
    return node;
}

bool AppManager::update_composition_meta(int comp_id, int start_matra, int layakari,
                                         int repeat_count, int gap_slots) {
    CompNode *node = tree_.find_by_id(comp_id);
    if (!node) return false;
    TaalCycle *taal = find_taal(node->taal_name);
    if (!taal) return false;

    if (start_matra < 1 || start_matra > taal->total_matras()) return false;
    if (layakari < 1 || layakari > 4) return false;
    if (repeat_count < 1 || repeat_count > 5) return false;
    if (gap_slots < 0 || gap_slots > 32) return false;

    node->start_matra = start_matra;
    node->layakari = layakari;
    node->repeat_count = repeat_count;
    node->gap_slots = gap_slots;
    return true;
}

bool AppManager::delete_composition(int comp_id) {
    CompNode *node = tree_.find_by_id(comp_id);
    if (!node) return false;
    history_.clear(tree_);
    tree_.delete_subtree(node);
    rebuild_indexes();
    for (const auto &item : heap_.all_items()) {
        if (!tree_.find_by_id(item.comp_id)) heap_.remove_by_id(item.comp_id);
    }
    return true;
}

bool AppManager::insert_bol(int comp_id, int pos, const std::string &symbol, int dur) {
    if (!history_.record_insert_bol(tree_, comp_id, pos, symbol, dur)) return false;
    if (pos == 0) rebuild_indexes();
    return true;
}

bool AppManager::edit_bol(int comp_id, int pos, const std::string &symbol, int dur) {
    if (!history_.record_edit_bol(tree_, comp_id, pos, symbol, dur)) return false;
    if (pos == 0) rebuild_indexes();
    return true;
}

bool AppManager::delete_bol(int comp_id, int pos) {
    if (!history_.record_delete_bol(tree_, comp_id, pos)) return false;
    if (pos == 0) rebuild_indexes();
    return true;
}

bool AppManager::undo() {
    if (!history_.undo(tree_)) return false;
    rebuild_indexes();
    return true;
}

bool AppManager::redo() {
    if (!history_.redo(tree_)) return false;
    rebuild_indexes();
    return true;
}

bool AppManager::mark_practiced(int comp_id) {
    return heap_.mark_practiced(comp_id, current_day_);
}

RangeQueryResult AppManager::query_range_strokes(int comp_id, int l_matra, int r_matra) const {
    RangeQueryResult res;
    CompNode *node = tree_.find_by_id(comp_id);
    if (!node) return res;
    TaalCycle *taal = find_taal(node->taal_name);
    if (!taal) return res;

    Timeline tl;
    if (!tl.map_composition(*taal, *node)) return res;

    int total_m = tl.total_matras() * tl.avartans();
    int k = tl.slots_per_matra();
    if (total_m <= 0) return res;

    std::vector<int> counts(total_m, 0);
    for (int m = 0; m < total_m; m++) {
        for (int s = 0; s < k; s++) {
            const SubBeatSlot *sl = tl.slot_at(m * k + s);
            if (sl && !sl->is_rest) counts[m]++;
        }
    }

    SegTree st;
    st.build(counts.data(), total_m);

    if (l_matra < 1) l_matra = 1;
    if (r_matra > total_m) r_matra = total_m;
    if (l_matra > r_matra) return res;

    res.ok = true;
    res.total_matras = total_m;
    res.l = l_matra;
    res.r = r_matra;
    res.sum = st.range_sum(l_matra - 1, r_matra - 1);
    res.per_matra = counts;
    return res;
}
