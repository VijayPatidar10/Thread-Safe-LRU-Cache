#pragma once

#include <cstddef>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <unordered_map>
#include <utility>

namespace lru {

// Thread-safe LRU cache: hash map + intrusive doubly linked list.
// get() and put() are O(1). One mutex guards the whole cache.
//
//   head <-> [MRU] <-> ... <-> [LRU] <-> tail      (head/tail are sentinels)
template <class Key, class Value, class Hash = std::hash<Key>>
class LRUCache {
public:
    explicit LRUCache(std::size_t capacity) : capacity_(capacity) {
        if (capacity_ == 0) throw std::invalid_argument("LRUCache capacity must be > 0");
        map_.reserve(capacity_);
        head_.next = &tail_;
        tail_.prev = &head_;
    }

    ~LRUCache() { clear(); }

    LRUCache(const LRUCache&)            = delete;
    LRUCache& operator=(const LRUCache&) = delete;

    // Returns the value and marks the key most-recently used.
    std::optional<Value> get(const Key& key) {
        std::lock_guard<std::mutex> lock(mtx_);
        auto it = map_.find(key);
        if (it == map_.end()) return std::nullopt;
        Node* node = it->second;
        moveToFront(node);
        return node->value;
    }

    // Inserts or updates. Evicts the least-recently used entry when full.
    void put(const Key& key, Value value) {
        std::lock_guard<std::mutex> lock(mtx_);
        auto it = map_.find(key);
        if (it != map_.end()) {
            it->second->value = std::move(value);
            moveToFront(it->second);
            return;
        }
        if (map_.size() == capacity_) evictLRU();
        Node* node = new Node(key, std::move(value));
        pushFront(node);
        map_.emplace(key, node);
    }

    bool erase(const Key& key) {
        std::lock_guard<std::mutex> lock(mtx_);
        auto it = map_.find(key);
        if (it == map_.end()) return false;
        Node* node = it->second;
        unlink(node);
        map_.erase(it);
        delete node;
        return true;
    }

    void clear() {
        std::lock_guard<std::mutex> lock(mtx_);
        for (Link* l = head_.next; l != &tail_;) {
            Link* next = l->next;
            delete static_cast<Node*>(l);
            l = next;
        }
        head_.next = &tail_;
        tail_.prev = &head_;
        map_.clear();
    }

    std::size_t size() const {
        std::lock_guard<std::mutex> lock(mtx_);
        return map_.size();
    }

    std::size_t capacity() const { return capacity_; }

private:
    // Sentinels are plain Links, so no dummy Key/Value is ever constructed
    // (works for types that are not default-constructible).
    struct Link {
        Link* prev = nullptr;
        Link* next = nullptr;
    };

    struct Node : Link {
        Node(const Key& k, Value v) : key(k), value(std::move(v)) {}
        Key   key;
        Value value;
    };

    static void unlink(Link* n) {
        n->prev->next = n->next;
        n->next->prev = n->prev;
    }

    void pushFront(Link* n) {
        n->prev = &head_;
        n->next = head_.next;
        head_.next->prev = n;
        head_.next = n;
    }

    void moveToFront(Link* n) {
        if (head_.next == n) return;
        unlink(n);
        pushFront(n);
    }

    void evictLRU() {
        Node* lru = static_cast<Node*>(tail_.prev);
        unlink(lru);
        map_.erase(lru->key);
        delete lru;
    }

    const std::size_t capacity_;
    mutable std::mutex mtx_;
    std::unordered_map<Key, Node*, Hash> map_;
    Link head_;
    Link tail_;
};

} // namespace lru
