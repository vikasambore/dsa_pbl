#pragma once

#include "ds/comp_tree.hpp"
#include "ds/taal_cll.hpp"

#include <string>
#include <vector>

struct ValidationResult {
    bool valid = false;
    int total_slots = 0;
    int cycle_slots = 0;
    int avartans = 0;
    int landing_matra = 1;
    int landing_sub = 0;
    int offset_slots = 0;
    std::string message;
};

struct TihaiOption {
    int avartans;
    int palla_slots;
    int gap_slots;
};

ValidationResult validate_cycle_fit(const TaalCycle &taal, const CompNode &node);
ValidationResult validate_tihai(const TaalCycle &taal, const CompNode &node);
ValidationResult validate_node(const TaalCycle &taal, const CompNode &node);

std::vector<TihaiOption> calculate_tihai(const TaalCycle &taal,
                                         int start_matra = 1,
                                         int max_avartans = 2,
                                         int max_gap = 4,
                                         int last_bol_slots = 1,
                                         int slots_per_matra = 1);
