#include "core/validator.hpp"

#include <sstream>

static std::string format_slot_delta(int slots, int slots_per_matra) {
    if (slots_per_matra == 1) {
        return std::to_string(slots) + (slots == 1 ? " matra" : " matras");
    }
    return std::to_string(slots) + (slots == 1 ? " slot" : " slots");
}

ValidationResult validate_cycle_fit(const TaalCycle &taal, const CompNode &node) {
    ValidationResult res;
    int k = node.layakari > 0 ? node.layakari : 1;
    res.cycle_slots = taal.total_matras() * k;
    res.total_slots = node.bols.sum_durations();

    if (res.cycle_slots <= 0 || res.total_slots <= 0) {
        res.message = "INVALID: Empty composition or taal.";
        return res;
    }

    int start_slot = (node.start_matra - 1) * k;
    int end_slot = (start_slot + res.total_slots) % res.cycle_slots;
    res.avartans = (res.total_slots + res.cycle_slots - 1) / res.cycle_slots;
    res.landing_matra = (end_slot / k) + 1;
    res.landing_sub = end_slot % k;
    res.offset_slots = end_slot;
    res.valid = (end_slot == 0);

    std::ostringstream os;
    if (res.valid) {
        os << "VALID: Fits " << res.avartans
           << (res.avartans == 1 ? " avartan" : " avartans")
           << " of " << taal.name() << " (" << res.total_slots << " slots, next beat is Sam).";
    } else {
        int short_by = res.cycle_slots - end_slot;
        os << "INVALID: Ends at matra " << ((end_slot - 1 + res.cycle_slots) % res.cycle_slots) / k + 1
           << " (" << format_slot_delta(short_by, k) << " short of Sam).";
    }
    res.message = os.str();
    return res;
}

ValidationResult validate_tihai(const TaalCycle &taal, const CompNode &node) {
    ValidationResult res;
    int k = node.layakari > 0 ? node.layakari : 1;
    int r = node.repeat_count > 0 ? node.repeat_count : 3;
    int d = node.gap_slots >= 0 ? node.gap_slots : 0;
    int palla_slots = node.bols.sum_durations();
    int last_bol = node.bols.last_duration();

    res.cycle_slots = taal.total_matras() * k;
    res.total_slots = r * palla_slots + (r - 1) * d;

    if (res.cycle_slots <= 0 || palla_slots <= 0 || last_bol <= 0) {
        res.message = "INVALID: Tihai phrase is empty.";
        return res;
    }

    int start_slot = (node.start_matra - 1) * k;
    /* Final stroke starts at (total_slots - last_bol) after start_slot */
    int sam_strike_offset = res.total_slots - last_bol;
    int landing_slot = (start_slot + sam_strike_offset) % res.cycle_slots;
    if (landing_slot < 0) landing_slot += res.cycle_slots;

    res.avartans = (start_slot + res.total_slots + res.cycle_slots - 1) / res.cycle_slots;
    res.landing_matra = (landing_slot / k) + 1;
    res.landing_sub = landing_slot % k;
    res.offset_slots = landing_slot;
    res.valid = (landing_slot == 0);

    std::ostringstream os;
    if (res.valid) {
        os << "VALID: Total span " << res.total_slots
           << " slots; final " << node.bols.tail()->symbol
           << " lands on Sam (matra 1 of " << taal.name() << ").";
    } else {
        int early = res.cycle_slots - landing_slot;
        int late = landing_slot;
        os << "INVALID: Total span " << res.total_slots
           << " slots; final " << node.bols.tail()->symbol
           << " lands on matra " << res.landing_matra;
        if (late <= early) {
            os << " (+" << format_slot_delta(late, k) << " past Sam).";
        } else {
            os << " (-" << format_slot_delta(early, k) << " before Sam).";
        }
    }
    res.message = os.str();
    return res;
}

ValidationResult validate_node(const TaalCycle &taal, const CompNode &node) {
    if (node.kind == CompKind::Tihai) {
        return validate_tihai(taal, node);
    }
    return validate_cycle_fit(taal, node);
}

std::vector<TihaiOption> calculate_tihai(const TaalCycle &taal,
                                         int start_matra,
                                         int max_avartans,
                                         int max_gap,
                                         int last_bol_slots,
                                         int slots_per_matra) {
    std::vector<TihaiOption> options;
    int k = slots_per_matra > 0 ? slots_per_matra : 1;
    int cycle_slots = taal.total_matras() * k;
    int start_slot = (start_matra - 1) * k;
    if (cycle_slots <= 0 || start_slot < 0) return options;

    for (int a = 1; a <= max_avartans; a++) {
        /* Solve 3*L + 2*D = a*cycle_slots - start_slot + last_bol_slots */
        int target = a * cycle_slots - start_slot + last_bol_slots;
        for (int d = 0; d <= max_gap; d++) {
            int rem = target - 2 * d;
            if (rem > 0 && rem % 3 == 0) {
                options.push_back({a, rem / 3, d});
            }
        }
    }
    return options;
}
