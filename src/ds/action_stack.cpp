#include "ds/action_stack.hpp"

bool ActionStack::push(const EditAction &action) {
    if (top_ >= MAX_DEPTH - 1) return false;
    items_[++top_] = action;
    return true;
}

bool ActionStack::pop(EditAction &out) {
    if (top_ < 0) return false;
    out = items_[top_--];
    return true;
}

void ActionStack::clear(CompTree *tree_for_free) {
    while (top_ >= 0) {
        if (tree_for_free && items_[top_].detached_node) {
            tree_for_free->delete_subtree(items_[top_].detached_node);
        }
        items_[top_].detached_node = nullptr;
        top_--;
    }
}

void UndoRedoStacks::clear(CompTree &tree) {
    undo_.clear(nullptr);
    redo_.clear(&tree);
}

bool UndoRedoStacks::record_insert_bol(CompTree &tree, int node_id, int pos,
                                       const std::string &symbol, int dur) {
    CompNode *node = tree.find_by_id(node_id);
    if (!node || !node->bols.insert_at(pos, symbol, dur)) return false;

    EditAction act;
    act.type = ActionType::InsertBol;
    act.node_id = node_id;
    act.position = pos;
    act.new_symbol = symbol;
    act.new_duration = dur > 0 ? dur : 1;

    undo_.push(act);
    redo_.clear(&tree);
    return true;
}

bool UndoRedoStacks::record_delete_bol(CompTree &tree, int node_id, int pos) {
    CompNode *node = tree.find_by_id(node_id);
    std::string removed;
    int dur = 1;
    if (!node || !node->bols.delete_at(pos, &removed, &dur)) return false;

    EditAction act;
    act.type = ActionType::DeleteBol;
    act.node_id = node_id;
    act.position = pos;
    act.old_symbol = removed;
    act.old_duration = dur;

    undo_.push(act);
    redo_.clear(&tree);
    return true;
}

bool UndoRedoStacks::record_edit_bol(CompTree &tree, int node_id, int pos,
                                     const std::string &new_symbol, int new_dur) {
    CompNode *node = tree.find_by_id(node_id);
    std::string old_sym;
    int old_dur = 1;
    if (!node || !node->bols.edit_at(pos, new_symbol, new_dur, &old_sym, &old_dur)) return false;

    EditAction act;
    act.type = ActionType::EditBol;
    act.node_id = node_id;
    act.position = pos;
    act.old_symbol = old_sym;
    act.old_duration = old_dur;
    act.new_symbol = new_symbol;
    act.new_duration = new_dur > 0 ? new_dur : old_dur;

    undo_.push(act);
    redo_.clear(&tree);
    return true;
}

bool UndoRedoStacks::record_add_variation(CompTree &tree, CompNode *parent, CompNode *child) {
    if (!parent || !child || !tree.add_child(parent, child)) return false;

    EditAction act;
    act.type = ActionType::AddVariation;
    act.parent_id = parent->id;
    act.node_id = child->id;
    act.detached_node = nullptr;

    undo_.push(act);
    redo_.clear(&tree);
    return true;
}

bool UndoRedoStacks::undo(CompTree &tree) {
    EditAction act;
    if (!undo_.pop(act)) return false;

    switch (act.type) {
        case ActionType::InsertBol: {
            CompNode *n = tree.find_by_id(act.node_id);
            if (!n) return false;
            n->bols.delete_at(act.position);
            break;
        }
        case ActionType::DeleteBol: {
            CompNode *n = tree.find_by_id(act.node_id);
            if (!n) return false;
            n->bols.insert_at(act.position, act.old_symbol, act.old_duration);
            break;
        }
        case ActionType::EditBol: {
            CompNode *n = tree.find_by_id(act.node_id);
            if (!n) return false;
            n->bols.edit_at(act.position, act.old_symbol, act.old_duration);
            break;
        }
        case ActionType::AddVariation: {
            CompNode *child = tree.find_by_id(act.node_id);
            if (!child || !tree.detach_node(child)) return false;
            act.detached_node = child;
            break;
        }
    }

    redo_.push(act);
    return true;
}

bool UndoRedoStacks::redo(CompTree &tree) {
    EditAction act;
    if (!redo_.pop(act)) return false;

    switch (act.type) {
        case ActionType::InsertBol: {
            CompNode *n = tree.find_by_id(act.node_id);
            if (!n) return false;
            n->bols.insert_at(act.position, act.new_symbol, act.new_duration);
            break;
        }
        case ActionType::DeleteBol: {
            CompNode *n = tree.find_by_id(act.node_id);
            if (!n) return false;
            n->bols.delete_at(act.position);
            break;
        }
        case ActionType::EditBol: {
            CompNode *n = tree.find_by_id(act.node_id);
            if (!n) return false;
            n->bols.edit_at(act.position, act.new_symbol, act.new_duration);
            break;
        }
        case ActionType::AddVariation: {
            CompNode *parent = tree.find_by_id(act.parent_id);
            if (!parent || !act.detached_node) return false;
            tree.add_child(parent, act.detached_node);
            act.detached_node = nullptr;
            break;
        }
    }

    undo_.push(act);
    return true;
}
