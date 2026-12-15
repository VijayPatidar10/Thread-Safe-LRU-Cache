#include "lru/LRUCache.h"
#include "lru/ShardedLRUCache.h"

#include <atomic>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <random>
#include <string>
#include <thread>
#include <vector>

static int failures = 0;

#define CHECK(cond)                                                            \
    do {                                                                       \
        if (!(cond)) {                                                         \
            std::cerr << __FILE__ << ":" << __LINE__ << "  CHECK failed: " #cond \
                      << "\n";                                                 \
            ++failures;                                                        \
        }                                                                      \
    } while (0)

static void evictsLeastRecentlyUsed() {
    lru::LRUCache<int, int> c(2);
    c.put(1, 10); c.put(2, 20);
    CHECK(c.get(1) == 10);       // 1 becomes MRU
    c.put(3, 30);                // evicts 2
    CHECK(!c.get(2));
    CHECK(c.get(1) == 10);
    CHECK(c.get(3) == 30);
    CHECK(c.size() == 2);
}

static void updateRefreshesRecency() {
    lru::LRUCache<int, int> c(2);
    c.put(1, 10); c.put(2, 20);
    c.put(1, 11);                // update, 1 becomes MRU
    c.put(3, 30);                // evicts 2
    CHECK(c.get(1) == 11);
    CHECK(!c.get(2));
}

static void eraseAndClear() {
    lru::LRUCache<std::string, int> c(3);
    c.put("a", 1); c.put("b", 2);
    CHECK(c.erase("a"));
    CHECK(!c.erase("a"));
    CHECK(c.size() == 1);
    c.clear();
    CHECK(c.size() == 0 && !c.get("b"));
    c.put("c", 3);               // still usable after clear
    CHECK(c.get("c") == 3);
}

static void capacityOne() {
    lru::LRUCache<int, int> c(1);
    c.put(1, 1); c.put(2, 2);
    CHECK(!c.get(1) && c.get(2) == 2);
}

static void rejectsZeroCapacity() {
    bool threw = false;
    try { lru::LRUCache<int, int> c(0); } catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);
}

// Values with no default constructor must work (sentinels hold no value).
struct NoDefault { explicit NoDefault(int v) : v(v) {} int v; };
static void nonDefaultConstructibleValues() {
    lru::LRUCache<int, NoDefault> c(2);
    c.put(1, NoDefault(5));
    CHECK(c.get(1)->v == 5);
}

// Destructor must free every node: run under ASan/LSan to verify.
static void noLeaks() {
    auto c = std::make_unique<lru::LRUCache<int, std::string>>(100);
    for (int i = 0; i < 1000; ++i) c->put(i, std::string(64, 'x'));
}

static void shardedBasics() {
    lru::ShardedLRUCache<int, int> c(64, 8);
    for (int i = 0; i < 64; ++i) c.put(i, i * 2);
    CHECK(c.size() <= 64);
    for (int i = 0; i < 1000; ++i) c.put(i, i);
    CHECK(c.size() <= 64);
    c.put(5000, 1);
    CHECK(c.get(5000) == 1);
    CHECK(c.erase(5000) && !c.get(5000));
}

template <class Cache>
static void concurrentStress(Cache& cache, std::size_t capacity) {
    std::atomic<bool> bad{false};
    std::vector<std::thread> threads;
    for (int t = 0; t < 8; ++t) {
        threads.emplace_back([&, t] {
            std::mt19937 rng(t);
            std::uniform_int_distribution<int> key(0, 999);
            for (int i = 0; i < 50'000; ++i) {
                int k = key(rng);
                if (i % 4 == 0) cache.put(k, k * 7);
                else if (auto v = cache.get(k); v && *v != k * 7) bad = true;
            }
        });
    }
    for (auto& th : threads) th.join();
    CHECK(!bad);
    CHECK(cache.size() <= capacity);
}

int main() {
    evictsLeastRecentlyUsed();
    updateRefreshesRecency();
    eraseAndClear();
    capacityOne();
    rejectsZeroCapacity();
    nonDefaultConstructibleValues();
    noLeaks();
    shardedBasics();
    { lru::LRUCache<int, int> c(256);           concurrentStress(c, 256); }
    { lru::ShardedLRUCache<int, int> c(256, 8); concurrentStress(c, 256); }

    if (failures) { std::cerr << failures << " check(s) failed\n"; return EXIT_FAILURE; }
    std::cout << "All LRU cache tests passed\n";
}
