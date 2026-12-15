// Throughput of the single-lock cache vs the sharded cache as threads grow.
// Workload: 80% get / 20% put, keys uniform over 2x capacity (~50% hit rate).

#include "lru/LRUCache.h"
#include "lru/ShardedLRUCache.h"

#include <chrono>
#include <cstdio>
#include <random>
#include <thread>
#include <vector>

constexpr std::size_t kCapacity = 100'000;
constexpr int kOpsPerThread     = 2'000'000;

template <class Cache>
double run(Cache& cache, int threads) {
    for (int i = 0; i < static_cast<int>(kCapacity); ++i) cache.put(i, i);

    std::vector<std::vector<int>> keys(threads);
    for (int t = 0; t < threads; ++t) {
        std::mt19937 rng(t + 1);
        std::uniform_int_distribution<int> d(0, 2 * kCapacity - 1);
        keys[t].resize(kOpsPerThread);
        for (int& k : keys[t]) k = d(rng);
    }

    auto start = std::chrono::steady_clock::now();
    std::vector<std::thread> pool;
    for (int t = 0; t < threads; ++t) {
        pool.emplace_back([&, t] {
            long sink = 0;
            for (int i = 0; i < kOpsPerThread; ++i) {
                int k = keys[t][i];
                if (i % 5 == 0) cache.put(k, k);
                else if (auto v = cache.get(k)) sink += *v;
            }
            if (sink == -1) std::puts("");
        });
    }
    for (auto& th : pool) th.join();
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    return threads * static_cast<double>(kOpsPerThread) / secs / 1e6;
}

int main() {
    unsigned hw = std::max(1u, std::thread::hardware_concurrency());
    std::printf("threads | single-lock (M ops/s) | sharded x16 (M ops/s)\n");
    for (int t = 1; t <= static_cast<int>(hw); t *= 2) {
        lru::LRUCache<int, int> single(kCapacity);
        lru::ShardedLRUCache<int, int> sharded(kCapacity, 16);
        double a = run(single, t);
        double b = run(sharded, t);
        std::printf("%7d | %21.2f | %21.2f\n", t, a, b);
    }
}
