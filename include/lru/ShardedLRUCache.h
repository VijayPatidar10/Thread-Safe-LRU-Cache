#pragma once

#include "lru/LRUCache.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <stdexcept>
#include <vector>

namespace lru {

// N independent LRU caches, each with its own mutex. A key always maps to
// the same shard, so threads touching different shards never contend.
//
// Trade-off: eviction is LRU *per shard*, not globally. That is the same
// approximation used by production caches such as RocksDB's sharded LRU.
template <class Key, class Value, class Hash = std::hash<Key>>
class ShardedLRUCache {
public:
    ShardedLRUCache(std::size_t capacity, std::size_t shards = 16) : hash_() {
        if (shards == 0 || capacity < shards)
            throw std::invalid_argument("need shards > 0 and capacity >= shards");
        shards_.reserve(shards);
        for (std::size_t i = 0; i < shards; ++i) {
            std::size_t cap = capacity / shards + (i < capacity % shards ? 1 : 0);
            shards_.push_back(std::make_unique<Shard>(cap));
        }
    }

    std::optional<Value> get(const Key& key)  { return shardFor(key).get(key); }
    void put(const Key& key, Value value)     { shardFor(key).put(key, std::move(value)); }
    bool erase(const Key& key)                { return shardFor(key).erase(key); }

    std::size_t size() const {
        std::size_t total = 0;
        for (const auto& s : shards_) total += s->size();
        return total;
    }

    std::size_t shardCount() const { return shards_.size(); }

private:
    using Shard = LRUCache<Key, Value, Hash>;

    Shard& shardFor(const Key& key) {
        // Mix the hash so a weak std::hash (identity for ints) still spreads keys.
        std::size_t h = hash_(key) * 0x9E3779B97F4A7C15ull;
        return *shards_[(h >> 32) % shards_.size()];
    }

    Hash hash_;
    std::vector<std::unique_ptr<Shard>> shards_;
};

} // namespace lru
