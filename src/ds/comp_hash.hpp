#pragma once

#include "ds/comp_tree.hpp"

#include <string>

struct HashEntry {
    std::string key;
    int comp_id = 0;
    CompNode *node = nullptr;
    HashEntry *next = nullptr;
};

/* Separate-chaining hash table (djb2, case-insensitive) for O(1) name lookup */
class CompHashTable {
public:
    explicit CompHashTable(int bucket_count = 101);
    ~CompHashTable();

    CompHashTable(const CompHashTable &) = delete;
    CompHashTable &operator=(const CompHashTable &) = delete;

    bool insert(const std::string &name, CompNode *node);
    CompNode *find(const std::string &name, int *out_bucket = nullptr) const;
    bool remove(const std::string &name);
    void clear();

    int count() const { return count_; }
    int bucket_count() const { return bucket_count_; }
    int max_chain_len() const;
    double load_factor() const {
        return bucket_count_ > 0 ? static_cast<double>(count_) / bucket_count_ : 0.0;
    }

private:
    unsigned long hash_key(const std::string &key) const;

    int bucket_count_ = 101;
    HashEntry **buckets_ = nullptr;
    int count_ = 0;
};
