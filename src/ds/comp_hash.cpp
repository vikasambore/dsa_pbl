#include "ds/comp_hash.hpp"
#include "core/normalize.hpp"

CompHashTable::CompHashTable(int bucket_count)
    : bucket_count_(bucket_count > 0 ? bucket_count : 101) {
    buckets_ = new HashEntry *[bucket_count_]();
}

CompHashTable::~CompHashTable() {
    clear();
    delete[] buckets_;
}

unsigned long CompHashTable::hash_key(const std::string &key) const {
    unsigned long h = 5381;
    for (unsigned char c : key) {
        h = ((h << 5) + h) + c; /* djb2: h * 33 + c */
    }
    return h % static_cast<unsigned long>(bucket_count_);
}

bool CompHashTable::insert(const std::string &name, CompNode *node) {
    if (!node) return false;
    std::string key = str_to_lower(str_trim(name));
    if (key.empty()) return false;

    unsigned long idx = hash_key(key);
    for (HashEntry *cur = buckets_[idx]; cur; cur = cur->next) {
        if (cur->key == key) return false;
    }

    auto *entry = new HashEntry{key, node->id, node, buckets_[idx]};
    buckets_[idx] = entry;
    count_++;
    return true;
}

CompNode *CompHashTable::find(const std::string &name, int *out_bucket) const {
    std::string key = str_to_lower(str_trim(name));
    if (key.empty()) return nullptr;

    unsigned long idx = hash_key(key);
    if (out_bucket) *out_bucket = static_cast<int>(idx);

    for (HashEntry *cur = buckets_[idx]; cur; cur = cur->next) {
        if (cur->key == key) return cur->node;
    }
    return nullptr;
}

bool CompHashTable::remove(const std::string &name) {
    std::string key = str_to_lower(str_trim(name));
    if (key.empty()) return false;

    unsigned long idx = hash_key(key);
    HashEntry *prev = nullptr;
    HashEntry *cur = buckets_[idx];

    while (cur) {
        if (cur->key == key) {
            if (prev) {
                prev->next = cur->next;
            } else {
                buckets_[idx] = cur->next;
            }
            delete cur;
            count_--;
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}

void CompHashTable::clear() {
    for (int i = 0; i < bucket_count_; i++) {
        HashEntry *cur = buckets_[i];
        while (cur) {
            HashEntry *next = cur->next;
            delete cur;
            cur = next;
        }
        buckets_[i] = nullptr;
    }
    count_ = 0;
}

int CompHashTable::max_chain_len() const {
    int max_len = 0;
    for (int i = 0; i < bucket_count_; i++) {
        int len = 0;
        for (HashEntry *cur = buckets_[i]; cur; cur = cur->next) len++;
        if (len > max_len) max_len = len;
    }
    return max_len;
}
