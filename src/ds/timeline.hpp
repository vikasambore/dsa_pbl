#pragma once

#include "ds/comp_tree.hpp"
#include "ds/taal_cll.hpp"

#include <string>

struct SubBeatSlot {
    int matra_no = 0;
    int sub_index = 0;
    std::string symbol = "-";
    bool is_rest = true;
    BeatMarker marker = BeatMarker::None;
    std::string marker_label = ".";
};

/* Maps a composition onto the taal cycle's matra + sub-beat grid */
class Timeline {
public:
    Timeline() = default;
    ~Timeline();

    Timeline(const Timeline &) = delete;
    Timeline &operator=(const Timeline &) = delete;

    void clear();
    bool map_composition(const TaalCycle &taal, const CompNode &node);
    void print_grid() const;

    int total_matras() const { return total_matras_; }
    int slots_per_matra() const { return slots_per_matra_; }
    int avartans() const { return avartans_; }
    int total_slots() const { return total_slots_; }
    const SubBeatSlot *slot_at(int idx) const {
        return (idx >= 0 && idx < total_slots_) ? &slots_[idx] : nullptr;
    }

private:
    SubBeatSlot *slots_ = nullptr;
    int total_matras_ = 0;
    int slots_per_matra_ = 1;
    int avartans_ = 0;
    int total_slots_ = 0;
};
