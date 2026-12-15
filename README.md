<div align="center">

# 🚀 Thread-Safe LRU Cache

**A header-only, thread-safe LRU cache in modern C++, plus a sharded version for multi-threaded workloads.**

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![Header only](https://img.shields.io/badge/header--only-yes-success?style=flat-square)
[![CI](https://github.com/VijayPatidar10/Thread-Safe-LRU-Cache/actions/workflows/ci.yml/badge.svg)](https://github.com/VijayPatidar10/Thread-Safe-LRU-Cache/actions/workflows/ci.yml)

**O(1) get/put · 11M ops/s single-thread · sharded cache 2.4× faster than one global lock at 4 threads**

</div>

---

## ✨ Features

- **O(1) `get` / `put` / `erase`**: hash map plus an intrusive doubly linked list
- **Generic**: `LRUCache<Key, Value, Hash>` works with any hashable key, including values that aren't default-constructible
- **Thread-safe**: every operation runs under a `std::mutex` (`lock_guard`, RAII)
- **`ShardedLRUCache`**: N independent shards with N locks, so threads on different shards don't contend
- **No leaks**: the destructor frees every node, and copying is disabled to rule out double frees
- Tests pass under **AddressSanitizer, UBSan and ThreadSanitizer**, and CI runs on Linux, macOS and Windows

## 🧠 Design

```
 unordered_map<Key, Node*>
 ┌─────┬─────┬─────┐
 │  7  │  3  │  9  │ ...
 └──┬──┴──┬──┴──┬──┘
    │     │     │
    ▼     ▼     ▼
 head ⇄ [7] ⇄ [3] ⇄ [9] ⇄ tail
        MRU             LRU  ← evicted first
```

- **Sentinel `head` / `tail`** remove every null check and edge case from insert and unlink
- The sentinels are bare `Link`s (prev/next only), and `Node : Link` adds the key and value. No dummy key or value is ever constructed
- `get` moves the node to the front. `put` on a full cache unlinks `tail.prev` and erases it from the map

### Sharding

```
key ──hash──► mix ──► shard i ──► LRUCache (own mutex, capacity / N)
```

A global LRU needs one lock, because every `get` changes the shared list. `ShardedLRUCache` splits the key space across N caches. The trade-off is that eviction becomes **LRU per shard**, not globally. Production caches like RocksDB's sharded LRU make the same trade. The hash is mixed with a Fibonacci multiplier, so `std::hash<int>` (the identity function) still spreads keys evenly.

## 🚀 Usage

```cpp
#include "lru/LRUCache.h"
#include "lru/ShardedLRUCache.h"

lru::LRUCache<int, std::string> cache(1000);
cache.put(42, "answer");
if (auto v = cache.get(42)) std::cout << *v;    // std::optional<Value>

lru::ShardedLRUCache<std::string, int> shared(1'000'000, 16);  // capacity, shards
shared.put("AAPL", 189);
```

Header-only: copy `include/lru/` into your project, or use `add_subdirectory` and link `lru`.

## 🛠️ Build & run

```bash
git clone https://github.com/VijayPatidar10/Thread-Safe-LRU-Cache.git
cd Thread-Safe-LRU-Cache
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release

./build/CacheEngine          # demo
ctest --test-dir build       # tests
./build/lru_bench            # benchmark
```

## 📊 Benchmarks

Capacity 100,000. Workload: 80% `get` and 20% `put`, with keys uniform over 2× capacity (about a 50% hit rate). Each thread runs 2M operations. Total throughput:

| Threads | Single lock | Sharded ×16 |
|:-:|:-:|:-:|
| 1 | **11.0M ops/s** | 8.9M ops/s |
| 2 | 2.0M ops/s | **3.0M ops/s** |
| 4 | 1.9M ops/s | **4.5M ops/s** (2.4×) |

*Release build, GCC 13, 4-core 2.3 GHz Intel Xeon cloud VM.*

**What the numbers show:**
- With one thread, the single cache wins because sharding adds a hash mix and an extra pointer hop
- With one global lock, adding threads makes things *slower*. The mutex and the list head cache line bounce between cores on every call
- Sharding brings back parallelism, but it doesn't reach single-thread speed. Shards still share cache lines across cores. The next step is per-core caches or a lock-free read path (see the roadmap)

## ✅ Tests

`tests/test_lru.cpp` covers eviction order, refreshing recency on update, erase and clear, capacity 1, rejecting capacity 0, non-default-constructible values, leaks (checked with LSan), sharded behaviour, and an 8-thread stress test that checks values are never torn and capacity is never exceeded.

```bash
g++ -std=c++17 -fsanitize=thread -Iinclude tests/test_lru.cpp -pthread && ./a.out
```

## 🗺️ Roadmap

- [ ] Node pool and freelist (no `new`/`delete` per insert)
- [ ] Open-addressing hash map for better cache locality
- [ ] Read-mostly path: CLOCK / second-chance eviction so `get` doesn't write the list
- [ ] TTL expiry

## 📁 Structure

```
include/lru/   LRUCache.h, ShardedLRUCache.h   (header-only)
src/           main.cpp (demo)
tests/         unit + concurrency tests
bench/         single-lock vs sharded throughput
```
