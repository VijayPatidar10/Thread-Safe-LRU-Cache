# 🚀 High-Concurrency Thread-Safe LRU Cache Engine

A production-ready, highly concurrent Least Recently Used (LRU) Cache built from scratch in **Modern C++**. Designed for High-Frequency Systems where performance and thread safety are critical.

## 🧠 Architecture & Tech Stack

- **Language:** C++17
- **Build System:** CMake
- **Time Complexity:** strictly `O(1)` for both `get()` and `put()` operations.
- **Core Data Structures:**
  - `std::unordered_map` (Hash Map for O(1) lookups)
  - Custom `Doubly Linked List` (For O(1) node evictions and insertions)
- **Concurrency:** Thread-Safe architecture utilizing C++ `std::mutex` and `std::lock_guard` to prevent data races during simultaneous read/write operations.

## ⚙️ How It Works (The SDE Logic)

To achieve O(1) operations without the overhead of shifting arrays, this engine uses a combination of a Hash Map and a Doubly Linked List (DLL).

- **Dummy Nodes:** Utilizes dummy `head` and `tail` nodes in the DLL to eliminate null-pointer exceptions and edge-case branching.
- **Thread-Safety:** Wraps the core `get` and `put` methods in mutex locks to ensure atomic operations in a multi-threaded environment.

## 🛠️ Build & Run Instructions

### Prerequisites

- A C++17 compatible compiler (GCC/MinGW, Clang, or MSVC)
- CMake (Version 3.10 or higher)

### Steps to Execute

1. Clone the repository:
   ```bash
   git clone [https://github.com/VijayPatidar10/Thread-Safe-LRU-Cache.git](https://github.com/VijayPatidar10/Thread-Safe-LRU-Cache.git)
   cd Thread-Safe-LRU-Cache
   ```
