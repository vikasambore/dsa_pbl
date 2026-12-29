#pragma once

#include <string>

enum class BeatMarker { None, Sam, Tali, Khali };

/* Circular singly linked list node: last matra points back to sam */
struct TaalNode {
    int matra_no;
    int vibhag_no;
    BeatMarker marker;
    int tali_no;
    std::string theka_bol;
    std::string vilambit_bol;
    TaalNode *next;
};

class TaalCycle {
public:
    TaalCycle() = default;
    ~TaalCycle();

    TaalCycle(const TaalCycle &) = delete;
    TaalCycle &operator=(const TaalCycle &) = delete;

    bool build(const std::string &name,
               int total_matras,
               const int vibhag_sizes[],
               int num_vibhags,
               const BeatMarker vibhag_markers[],
               const int vibhag_tali_nos[],
               const std::string theka_bols[],
               const std::string vilambit_bols[] = nullptr);

    bool parse_line(const std::string &line);
    bool set_vilambit_csv(const std::string &csv);
    std::string to_file_line() const;

    TaalNode *get_matra(int matra_no) const;
    std::string marker_label(const TaalNode *node) const;

    void print_cycle() const;
    void print_wrap_demo(int start_matra, int steps) const;

    const std::string &name() const { return name_; }
    int total_matras() const { return total_matras_; }
    int num_vibhags() const { return num_vibhags_; }
    int vibhag_size(int idx) const { return (idx >= 0 && idx < num_vibhags_) ? vibhag_sizes_[idx] : 0; }
    bool sam_is_khali() const { return sam_is_khali_; }
    TaalNode *sam() const { return sam_; }

private:
    void clear();

    static constexpr int MAX_VIBHAGS = 16;

    std::string name_;
    int total_matras_ = 0;
    int num_vibhags_ = 0;
    int vibhag_sizes_[MAX_VIBHAGS] = {};
    bool sam_is_khali_ = false;
    TaalNode *sam_ = nullptr;
};

int load_taals_file(const std::string &path, TaalCycle *out_taals[], int max_taals);
bool save_taals_file(const std::string &path, TaalCycle *const taals[], int count);
