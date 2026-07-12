// src/LRUCache.cpp

#include "../include/LRUCache.h"
#include <mutex>

LRUCache::LRUCache(int cap) {

    capacity = cap;

    head = new CacheNode(-1, -1);

    tail = new CacheNode(-1, -1);

    head->next = tail;

    tail->prev = head;
}

void LRUCache::addNode(CacheNode* node) {

    CacheNode* temp = head->next;

    node->next = temp;

    node->prev = head;

    head->next = node;

    temp->prev = node;
}

void LRUCache::deleteNode(CacheNode* node) {

    CacheNode* delPrev = node->prev;

    CacheNode* delNext = node->next;

    delPrev->next = delNext;

    delNext->prev = delPrev;
}

int LRUCache::get(int key) {

    std::lock_guard<std::mutex> lock(mtx);

    if (cacheMap.find(key) == cacheMap.end()) {
        return -1;
    }

    CacheNode* resNode = cacheMap[key];

    deleteNode(resNode);

    addNode(resNode);

    cacheMap[key] = head->next;

    return resNode->value;
}

void LRUCache::put(int key, int value) {

    std::lock_guard<std::mutex> lock(mtx);

    if (cacheMap.find(key) != cacheMap.end()) {

        CacheNode* existingNode = cacheMap[key];

        existingNode->value = value;

        deleteNode(existingNode);

        addNode(existingNode);

        cacheMap[key] = head->next;
    }

    else {

        if (cacheMap.size() == capacity) {

            CacheNode* lru = tail->prev;

            cacheMap.erase(lru->key);

            deleteNode(lru);

            delete lru;
        }

        CacheNode* newNode = new CacheNode(key, value);

        addNode(newNode);

        cacheMap[key] = newNode;
    }
}