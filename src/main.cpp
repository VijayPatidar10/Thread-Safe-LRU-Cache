#include "../include/LRUCache.h"
#include <iostream>

using namespace std;

int main() {
    cout << "--- Starting LRU Cache Engine (Capacity: 2) ---\n";
    
    LRUCache cache(2); // Dabba jisme sirf 2 items aa sakte hain

    cache.put(1, 100); 
    cout << "Put (1, 100)\n";
    
    cache.put(2, 200); 
    cout << "Put (2, 200)\n";
    
    cout << "Get 1: " << cache.get(1) << " (Expected: 100)\n"; 
    // Key 1 ab sabse TAAZA (MRU) ban gayi hai!
    
    cache.put(3, 300); 
    cout << "Put (3, 300) -> WARNING: Cache Full! Evicting LRU...\n";
    // Yahan capacity full hai. Key 2 sabse purani hai (LRU), toh wo ukhad jayegi.
    
    cout << "Get 2: " << cache.get(2) << " (Expected: -1, because it was evicted)\n";
    
    cache.put(4, 400); 
    cout << "Put (4, 400) -> WARNING: Cache Full! Evicting LRU...\n";
    // Ab Key 1 ukhad jayegi.
    
    cout << "Get 1: " << cache.get(1) << " (Expected: -1)\n";
    cout << "Get 3: " << cache.get(3) << " (Expected: 300)\n";
    cout << "Get 4: " << cache.get(4) << " (Expected: 400)\n";
    
    cout << "--- Engine Execution Completed! ---\n";

    return 0;
}