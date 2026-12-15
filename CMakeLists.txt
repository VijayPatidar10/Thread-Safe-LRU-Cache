cmake_minimum_required(VERSION 3.14)
project(LRUCacheEngine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

if(MSVC)
  add_compile_options(/W4)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(Threads REQUIRED)

# Header-only library
add_library(lru INTERFACE)
target_include_directories(lru INTERFACE include)
target_link_libraries(lru INTERFACE Threads::Threads)

add_executable(CacheEngine src/main.cpp)
target_link_libraries(CacheEngine PRIVATE lru)

add_executable(lru_bench bench/bench_lru.cpp)
target_link_libraries(lru_bench PRIVATE lru)

enable_testing()
add_executable(lru_tests tests/test_lru.cpp)
target_link_libraries(lru_tests PRIVATE lru)
add_test(NAME lru COMMAND lru_tests)
