cmake_minimum_required(VERSION 3.10)
project(LRUCacheEngine)

set(CMAKE_CXX_STANDARD 17)
include_directories(include)

add_executable(CacheEngine src/main.cpp src/LRUCache.cpp)