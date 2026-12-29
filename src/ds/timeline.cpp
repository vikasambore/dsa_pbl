#include "ds/timeline.hpp"

#include <iomanip>
#include <iostream>

Timeline::~Timeline() {
    clear();
}

void Timeline::clear() {
    delete[] slots_;
    slots_ = nullptr;
    total_matras_ = 0;
    slots_per_matra_ = 1;
    avartans_ = 0;
    total_slots_ = 0;
}

bool Timeline::map_composition(const TaalCycle &taal, const CompNode &node) {
    if (!taal.sam() || taal.total_matras() <= 0) return false;

    clear();
    total_matras_ = taal.total_matras();
    slots_per_matra_ = node.layakari > 0 ? node.layakari : 1;

    int cycle_slots = total_matras_ * slots_per_matra_;
    int start_slot = (node.start_matra - 1) * slots_per_matra_;
    if (start_slot < 0) start_slot = 0;

    int phrase_slots = node.bols.sum_durations();
    int repeats = node.repeat_count > 0 ? node.repeat_count : 1;
    int total_span = repeats * phrase_slots + (repeats - 1) * node.gap_slots;
    int needed_slots = start_slot + total_span;

    avartans_ = (needed_slots + cycle_slots - 1) / cycle_slots;
    if (avartans_ < 1) avartans_ = 1;
    total_slots_ = avartans_ * cycle_slots;

    slots_ = new SubBeatSlot[total_slots_];

    /* Walk the taal circular list to stamp matra numbers and markers */
    TaalNode *cur_taal = taal.sam();
    int idx = 0;
    for (int a = 0; a < avartans_; a++) {
        for (int m = 0; m < total_matras_; m++, cur_taal = cur_taal->next) {
            for (int s = 0; s < slots_per_matra_; s++, idx++) {
                slots_[idx].matra_no = cur_taal->matra_no;
                slots_[idx].sub_index = s;
                slots_[idx].symbol = "-";
                slots_[idx].is_rest = true;
                slots_[idx].marker = (s == 0) ? cur_taal->marker : BeatMarker::None;
                slots_[idx].marker_label = (s == 0) ? taal.marker_label(cur_taal) : ".";
            }
        }
    }

    int pos = start_slot;
    for (int r = 0; r < repeats; r++) {
        for (BolNode *b = node.bols.head(); b; b = b->next) {
            for (int d = 0; d < b->duration_slots && pos < total_slots_; d++, pos++) {
                slots_[pos].symbol = (d == 0) ? b->symbol : "~";
                slots_[pos].is_rest = b->is_rest;
            }
        }
        if (r < repeats - 1) {
            pos += node.gap_slots;
        }
    }
    return true;
}

void Timeline::print_grid() const {
    if (!slots_ || total_slots_ == 0) return;

    int cycle_slots = total_matras_ * slots_per_matra_;
    for (int a = 0; a < avartans_; a++) {
        std::cout << "Avartan " << (a + 1) << ":\n";
        int base = a * cycle_slots;

        std::cout << "  Beat:   ";
        for (int i = 0; i < cycle_slots; i++) {
            const SubBeatSlot &sl = slots_[base + i];
            if (sl.marker != BeatMarker::None && i > 0) std::cout << "| ";
            if (sl.sub_index == 0) {
                std::cout << std::left << std::setw(9) << sl.matra_no;
            } else {
                std::cout << std::left << std::setw(9) << "";
            }
        }
        std::cout << "|\n";

        std::cout << "  Marker: ";
        for (int i = 0; i < cycle_slots; i++) {
            const SubBeatSlot &sl = slots_[base + i];
            if (sl.marker != BeatMarker::None && i > 0) std::cout << "| ";
            std::cout << std::left << std::setw(9) << sl.marker_label;
        }
        std::cout << "|\n";

        std::cout << "  Bol:    ";
        for (int i = 0; i < cycle_slots; i++) {
            const SubBeatSlot &sl = slots_[base + i];
            if (sl.marker != BeatMarker::None && i > 0) std::cout << "| ";
            std::cout << std::left << std::setw(9) << sl.symbol;
        }
        std::cout << "|\n";
    }
}
