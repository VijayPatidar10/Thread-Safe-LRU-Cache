// Demo: capacity-2 cache showing LRU eviction order.

#include "lru/LRUCache.h"

#include <iostream>
#include <string>

static std::string show(const std::optional<int>& v) {
    return v ? std::to_string(*v) : "miss";
}

int main() {
    lru::LRUCache<int, int> cache(2);

    cache.put(1, 100);
    cache.put(2, 200);
    std::cout << "get(1) = " << show(cache.get(1)) << "   (1 is now most recent)\n";

    cache.put(3, 300);  // full: evicts 2, the least recently used
    std::cout << "put(3)   -> evicted 2\n";
    std::cout << "get(2) = " << show(cache.get(2)) << "\n";

    cache.put(4, 400);  // evicts 1
    std::cout << "put(4)   -> evicted 1\n";
    std::cout << "get(1) = " << show(cache.get(1)) << "\n";
    std::cout << "get(3) = " << show(cache.get(3)) << "\n";
    std::cout << "get(4) = " << show(cache.get(4)) << "\n";
}
