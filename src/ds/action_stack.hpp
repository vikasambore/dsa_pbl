#pragma once

#include "ds/comp_tree.hpp"

#include <string>

enum class ActionType {
    InsertBol,
    DeleteBol,
    EditBol,
    AddVariation
};

struct EditAction {
    ActionType type = ActionType::InsertBol;
    int node_id = 0;
    int parent_id = 0;
    int position = 0;
    std::string old_symbol;
    std::string new_symbol;
    int old_duration = 1;
    int new_duration = 1;
    CompNode *detached_node = nullptr; /* owns subtree while on redo stack */
};

class ActionStack {
public:
    static constexpr int MAX_DEPTH = 256;

    bool is_empty() const { return top_ < 0; }
    int size() const { return top_ + 1; }
    bool push(const EditAction &action);
    bool pop(EditAction &out);
    void clear(CompTree *tree_for_free = nullptr);

private:
    EditAction items_[MAX_DEPTH];
    int top_ = -1;
};

/* Two LIFO stacks: any new edit clears the redo stack */
class UndoRedoStacks {
public:
    void clear(CompTree &tree);
    bool record_insert_bol(CompTree &tree, int node_id, int pos, const std::string &symbol, int dur = 1);
    bool record_delete_bol(CompTree &tree, int node_id, int pos);
    bool record_edit_bol(CompTree &tree, int node_id, int pos, const std::string &new_symbol, int new_dur = -1);
    bool record_add_variation(CompTree &tree, CompNode *parent, CompNode *child);

    bool undo(CompTree &tree);
    bool redo(CompTree &tree);

    int undo_depth() const { return undo_.size(); }
    int redo_depth() const { return redo_.size(); }

private:
    ActionStack undo_;
    ActionStack redo_;
};
