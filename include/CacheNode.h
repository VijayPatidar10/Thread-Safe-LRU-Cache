#pragma once

struct CacheNode {

    int key;
    int value;

    CacheNode* prev;
    CacheNode* next;

    CacheNode(int k, int v) {
        key = k;
        value = v;

        prev = nullptr;
        next = nullptr;
    }
};