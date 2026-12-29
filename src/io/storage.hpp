#pragma once

#include "ds/comp_tree.hpp"
#include "ds/practice_heap.hpp"
#include "ds/taal_cll.hpp"

#include <string>

int load_compositions_file(const std::string &path, CompTree &tree);
bool save_compositions_file(const std::string &path, const CompTree &tree);

int load_practice_file(const std::string &path, PracticeHeap &heap,
                       const CompTree &tree, long current_day);
bool save_practice_file(const std::string &path, const PracticeHeap &heap);

bool export_composition_txt(const std::string &path, const TaalCycle &taal, const CompNode &node);
