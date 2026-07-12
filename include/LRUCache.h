#pragma once
#include <mutex>

#include <unordered_map>
#include "CacheNode.h"

class LRUCache {

private:
std::mutex mtx;

    int capacity;

    std::unordered_map<int, CacheNode*> cacheMap;

    CacheNode* head;
    CacheNode* tail;

    void addNode(CacheNode* node);

    void deleteNode(CacheNode* node);

public:

    LRUCache(int cap);

    int get(int key);

    void put(int key, int value);
};