#include "ds/taal_cll.hpp"
#include "core/normalize.hpp"

#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <vector>

TaalCycle::~TaalCycle() {
    clear();
}

void TaalCycle::clear() {
    if (sam_) {
        TaalNode *cur = sam_;
        for (int i = 0; i < total_matras_; i++) {
            TaalNode *next = cur->next;
            delete cur;
            cur = next;
        }
    }
    sam_ = nullptr;
    total_matras_ = 0;
    num_vibhags_ = 0;
}

bool TaalCycle::build(const std::string &name,
                      int total_matras,
                      const int vibhag_sizes[],
                      int num_vibhags,
                      const BeatMarker vibhag_markers[],
                      const int vibhag_tali_nos[],
                      const std::string theka_bols[],
                      const std::string vilambit_bols[]) {
    if (name.empty() || total_matras <= 0 || num_vibhags <= 0 || num_vibhags > MAX_VIBHAGS) {
        return false;
    }

    int sum = 0;
    for (int i = 0; i < num_vibhags; i++) {
        if (vibhag_sizes[i] <= 0) return false;
        sum += vibhag_sizes[i];
    }
    if (sum != total_matras) return false;

    clear();
    name_ = name;
    total_matras_ = total_matras;
    num_vibhags_ = num_vibhags;
    sam_is_khali_ = (name == "Rupak");
    for (int i = 0; i < num_vibhags; i++) {
        vibhag_sizes_[i] = vibhag_sizes[i];
    }

    TaalNode *head = nullptr;
    TaalNode *tail = nullptr;
    int matra = 1;

    for (int v = 0; v < num_vibhags; v++) {
        for (int b = 0; b < vibhag_sizes[v]; b++, matra++) {
            std::string theka = theka_bols ? theka_bols[matra - 1] : "-";
            std::string vil = vilambit_bols ? vilambit_bols[matra - 1] : theka;
            auto *node = new TaalNode{
                matra,
                v + 1,
                (b == 0) ? vibhag_markers[v] : BeatMarker::None,
                (b == 0) ? vibhag_tali_nos[v] : 0,
                theka,
                vil,
                nullptr
            };

            if (!head) {
                head = tail = node;
            } else {
                tail->next = node;
                tail = node;
            }
        }
    }

    /* Close the cycle: last matra links back to sam */
    tail->next = head;
    sam_ = head;
    return true;
}

bool TaalCycle::parse_line(const std::string &line) {
    std::string trimmed = str_trim(line);
    if (trimmed.empty() || trimmed[0] == '#') return false;

    std::vector<std::string> fields = str_split(trimmed, '|');
    if (fields.size() != 5 && fields.size() != 6) return false;

    std::string name = str_trim(fields[0]);
    int total = std::atoi(str_trim(fields[1]).c_str());

    std::vector<std::string> vib_toks = str_split(fields[2], ',');
    std::vector<std::string> mark_toks = str_split(fields[3], ',');
    std::vector<std::string> bol_toks = str_split(fields[4], ',');

    int n_vib = static_cast<int>(vib_toks.size());
    if (n_vib <= 0 || n_vib > MAX_VIBHAGS) return false;
    if (mark_toks.size() != vib_toks.size()) return false;
    if (static_cast<int>(bol_toks.size()) != total) return false;

    int vib_sizes[MAX_VIBHAGS];
    BeatMarker markers[MAX_VIBHAGS];
    int tali_nos[MAX_VIBHAGS];

    for (int i = 0; i < n_vib; i++) {
        vib_sizes[i] = std::atoi(str_trim(vib_toks[i]).c_str());
        std::string m = str_trim(mark_toks[i]);
        tali_nos[i] = 0;
        if (!m.empty() && m[0] == 'S') {
            markers[i] = BeatMarker::Sam;
            tali_nos[i] = 1;
        } else if (!m.empty() && m[0] == 'K') {
            markers[i] = BeatMarker::Khali;
        } else if (!m.empty() && m[0] == 'T') {
            markers[i] = BeatMarker::Tali;
            tali_nos[i] = std::atoi(m.c_str() + 1);
            if (tali_nos[i] <= 0) tali_nos[i] = 2;
        } else {
            markers[i] = BeatMarker::None;
        }
    }

    for (std::string &b : bol_toks) b = str_trim(b);

    std::vector<std::string> vil_toks;
    const std::string *vil_ptr = nullptr;
    if (fields.size() == 6) {
        vil_toks = str_split(fields[5], ',');
        if (static_cast<int>(vil_toks.size()) == total) {
            for (std::string &v : vil_toks) v = str_trim(v);
            vil_ptr = vil_toks.data();
        }
    }

    return build(name, total, vib_sizes, n_vib, markers, tali_nos, bol_toks.data(), vil_ptr);
}

bool TaalCycle::set_vilambit_csv(const std::string &csv) {
    if (!sam_) return false;
    auto toks = str_split(str_trim(csv), ',');
    if (static_cast<int>(toks.size()) != total_matras_) return false;

    TaalNode *cur = sam_;
    for (int i = 0; i < total_matras_; i++, cur = cur->next) {
        std::string b = str_trim(toks[i]);
        cur->vilambit_bol = b.empty() ? "-" : b;
    }
    return true;
}

std::string TaalCycle::to_file_line() const {
    if (!sam_) return "";
    std::ostringstream os;
    os << name_ << "|" << total_matras_ << "|";

    for (int i = 0; i < num_vibhags_; i++) {
        if (i > 0) os << ",";
        os << vibhag_sizes_[i];
    }
    os << "|";

    TaalNode *cur = sam_;
    bool first_mark = true;
    for (int i = 0; i < total_matras_; i++, cur = cur->next) {
        if (cur->marker == BeatMarker::None) continue;
        if (!first_mark) os << ",";
        first_mark = false;
        if (cur->marker == BeatMarker::Sam) os << "S";
        else if (cur->marker == BeatMarker::Khali) os << "K";
        else if (cur->marker == BeatMarker::Tali) os << "T" << cur->tali_no;
    }
    os << "|";

    cur = sam_;
    for (int i = 0; i < total_matras_; i++, cur = cur->next) {
        if (i > 0) os << ",";
        os << cur->theka_bol;
    }
    os << "|";

    cur = sam_;
    for (int i = 0; i < total_matras_; i++, cur = cur->next) {
        if (i > 0) os << ",";
        os << cur->vilambit_bol;
    }
    return os.str();
}

TaalNode *TaalCycle::get_matra(int matra_no) const {
    if (!sam_ || matra_no < 1 || matra_no > total_matras_) return nullptr;
    TaalNode *cur = sam_;
    for (int i = 1; i < matra_no; i++) {
        cur = cur->next;
    }
    return cur;
}

std::string TaalCycle::marker_label(const TaalNode *node) const {
    if (!node) return ".";
    if (node->marker == BeatMarker::Sam) return sam_is_khali_ ? "X/0" : "X";
    if (node->marker == BeatMarker::Khali) return "0";
    if (node->marker == BeatMarker::Tali) return std::to_string(node->tali_no);
    return ".";
}

void TaalCycle::print_cycle() const {
    if (!sam_) return;
    std::cout << "\n" << name_ << " (" << total_matras_ << " matras, "
              << num_vibhags_ << " vibhags)\n";

    TaalNode *cur = sam_;
    std::cout << "Theka:  ";
    for (int i = 0; i < total_matras_; i++, cur = cur->next) {
        if (cur->marker != BeatMarker::None && i > 0) std::cout << "| ";
        std::cout << std::left << std::setw(9) << cur->theka_bol;
    }
    std::cout << "|\n";
}

void TaalCycle::print_wrap_demo(int start_matra, int steps) const {
    TaalNode *cur = get_matra(start_matra);
    if (!cur || steps <= 0) return;

    std::cout << "Wrap demo (" << name_ << ", start=" << start_matra
              << ", steps=" << steps << "): ";
    for (int i = 0; i < steps; i++, cur = cur->next) {
        if (i > 0) std::cout << " -> ";
        std::cout << cur->matra_no << "(" << cur->theka_bol << ")"
                  << (cur == sam_ ? "[Sam]" : "");
    }
    std::cout << "\n";
}

int load_taals_file(const std::string &path, TaalCycle *out_taals[], int max_taals) {
    std::ifstream in(path);
    if (!in) return -1;

    std::string line;
    int loaded = 0;
    int line_no = 0;

    while (std::getline(in, line) && loaded < max_taals) {
        line_no++;
        std::string trimmed = str_trim(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;

        auto *taal = new TaalCycle();
        if (!taal->parse_line(trimmed)) {
            std::cerr << "Warning: skipped invalid taal line " << line_no
                      << " in " << path << "\n";
            delete taal;
            continue;
        }
        out_taals[loaded++] = taal;
    }
    return loaded;
}

bool save_taals_file(const std::string &path, TaalCycle *const taals[], int count) {
    std::ofstream out(path);
    if (!out) return false;
    out << "# name|total_matras|vibhag_sizes_csv|markers_csv|theka_csv|vilambit_csv\n";
    for (int i = 0; i < count; i++) {
        if (taals[i]) out << taals[i]->to_file_line() << "\n";
    }
    return true;
}
