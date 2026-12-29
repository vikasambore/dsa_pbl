#include "io/storage.hpp"
#include "core/normalize.hpp"
#include "core/validator.hpp"
#include "ds/timeline.hpp"

#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <vector>

struct PendingNode {
    CompNode *node;
    int parent_id;
};

int load_compositions_file(const std::string &path, CompTree &tree) {
    std::ifstream in(path);
    if (!in) return -1;

    tree.clear();
    std::vector<PendingNode> pending;
    std::string line;
    int line_no = 0;

    while (std::getline(in, line)) {
        line_no++;
        std::string trimmed = str_trim(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;

        auto fields = str_split(trimmed, '|');
        if (fields.size() != 10) {
            std::cerr << "Warning: skipped invalid line " << line_no << " in " << path << "\n";
            continue;
        }

        int id = std::atoi(str_trim(fields[0]).c_str());
        int parent_id = std::atoi(str_trim(fields[1]).c_str());
        CompKind kind = CompTree::str_to_kind(fields[2]);
        std::string title = str_trim(fields[3]);
        std::string taal_name = str_trim(fields[4]);
        int layakari = std::atoi(str_trim(fields[5]).c_str());
        int start_matra = std::atoi(str_trim(fields[6]).c_str());
        int repeat = std::atoi(str_trim(fields[7]).c_str());
        int gap_slots = std::atoi(str_trim(fields[8]).c_str());
        std::string bols_csv = str_trim(fields[9]);

        CompNode *node = tree.create_node(title, kind, taal_name, start_matra,
                                          layakari, repeat, gap_slots, id);
        node->bols.load_csv(bols_csv);
        pending.push_back({node, parent_id});
    }

    auto find_pending = [&](int id) -> CompNode * {
        for (const auto &p : pending) {
            if (p.node->id == id) return p.node;
        }
        return nullptr;
    };

    for (const auto &p : pending) {
        if (p.parent_id < 0) {
            tree.add_root(p.node);
        } else {
            CompNode *parent = find_pending(p.parent_id);
            if (parent) {
                tree.add_child(parent, p.node);
            } else {
                tree.add_root(p.node);
            }
        }
    }
    return static_cast<int>(pending.size());
}

static void write_subtree(std::ofstream &out, const CompNode *node, int parent_id) {
    if (!node) return;
    out << node->id << "|"
        << parent_id << "|"
        << CompTree::kind_to_str(node->kind) << "|"
        << node->title << "|"
        << node->taal_name << "|"
        << node->layakari << "|"
        << node->start_matra << "|"
        << node->repeat_count << "|"
        << node->gap_slots << "|"
        << node->bols.to_csv() << "\n";

    for (const CompNode *c = node->first_child; c; c = c->next_sibling) {
        write_subtree(out, c, node->id);
    }
}

bool save_compositions_file(const std::string &path, const CompTree &tree) {
    std::ofstream out(path);
    if (!out) return false;

    out << "# schema_version=1\n";
    out << "# node_id|parent_id|kind|title|taal|layakari|start_matra|repeat|gap_slots|bols_csv\n";
    for (int i = 0; i < tree.root_count(); i++) {
        write_subtree(out, tree.root_at(i), -1);
    }
    return true;
}

int load_practice_file(const std::string &path, PracticeHeap &heap,
                       const CompTree &tree, long current_day) {
    std::ifstream in(path);
    if (!in) return -1;

    heap.clear();
    std::string line;
    int loaded = 0;

    while (std::getline(in, line)) {
        std::string trimmed = str_trim(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;

        auto fields = str_split(trimmed, '|');
        if (fields.size() != 4) continue;

        int comp_id = std::atoi(str_trim(fields[0]).c_str());
        CompNode *node = tree.find_by_id(comp_id);
        if (!node) continue;

        PracticeItem item;
        item.comp_id = comp_id;
        item.name = node->title;
        item.last_practiced_day = std::atol(str_trim(fields[1]).c_str());
        item.practice_count = std::atoi(str_trim(fields[2]).c_str());
        item.difficulty = std::atoi(str_trim(fields[3]).c_str());
        heap.upsert(item, current_day);
        loaded++;
    }
    return loaded;
}

bool save_practice_file(const std::string &path, const PracticeHeap &heap) {
    std::ofstream out(path);
    if (!out) return false;

    out << "# comp_id|last_practiced_day|practice_count|difficulty\n";
    for (const auto &item : heap.all_items()) {
        out << item.comp_id << "|"
            << item.last_practiced_day << "|"
            << item.practice_count << "|"
            << item.difficulty << "\n";
    }
    return true;
}

bool export_composition_txt(const std::string &path, const TaalCycle &taal, const CompNode &node) {
    std::ofstream out(path);
    if (!out) return false;

    ValidationResult v = validate_node(taal, node);
    out << "Title: " << node.title << "\n";
    out << "Kind:  " << CompTree::kind_to_str(node.kind) << "\n";
    out << "Taal:  " << taal.name() << " (" << taal.total_matras() << " matras)\n";
    out << "Start: " << node.start_matra << " | Layakari: " << node.layakari << "x\n";
    out << "Check: " << v.message << "\n\n";

    Timeline tl;
    tl.map_composition(taal, node);
    int cycle_slots = tl.total_matras() * tl.slots_per_matra();
    for (int a = 0; a < tl.avartans(); a++) {
        out << "Avartan " << (a + 1) << ":\n";
        int base = a * cycle_slots;
        out << "  Marker: ";
        for (int i = 0; i < cycle_slots; i++) {
            const SubBeatSlot *sl = tl.slot_at(base + i);
            if (sl->marker != BeatMarker::None && i > 0) out << "| ";
            out << std::left << std::setw(9) << sl->marker_label;
        }
        out << "|\n  Bol:    ";
        for (int i = 0; i < cycle_slots; i++) {
            const SubBeatSlot *sl = tl.slot_at(base + i);
            if (sl->marker != BeatMarker::None && i > 0) out << "| ";
            out << std::left << std::setw(9) << sl->symbol;
        }
        out << "|\n";
    }
    return true;
}
