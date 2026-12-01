# Virtual memory

This C++17 simulator translates word addresses through a tree of page tables for one virtual address space. Both the tables and the resident data pages occupy frames in simulated RAM. The translation code uses the physical-memory interface to access them. Its only temporary storage is the traversal stack and a fixed-size record of candidate frames.

## Run

From this directory on Linux with CMake 3.16 or later and a C++17 compiler, run

```sh
cmake -S . -B build
cmake --build build --parallel
(cd build && ctest --output-on-failure)
./build/vm_demo
```

The demo has two frames. Frame 0 holds the root table, leaving frame 1 for data. Writing 41 to address 2 maps page 0. Writing 73 to address 10 maps page 1 into the same frame and sends page 0 to swap. Reading address 2 brings back 41. The demo prints the two root entries before and after that read.

## Translation and replacement

`VMinitialize` clears the root table in frame 0. `VMread` and `VMwrite` return 1 for a successful access and 0 for an out-of-range address. Reads also reject a null destination. Initialize once at the start of a simulator run. The value of a word before its first write is unspecified.

Each address consists of a virtual page number and a word offset. Starting at the root, the translator uses successive groups of page-number bits to select table rows. When the page-number width is uneven, the first group contains the remaining high bits. The final entry identifies a data frame. Multiplying the frame number by the page size and adding the original offset gives the physical word address.

On a missing entry, a depth-first traversal chooses a frame in this order.

1. Reuse an empty table outside the current translation path, removing its old parent entry. The current table is protected, and every higher ancestor already has a child on the path.
2. Use the next frame above the highest reachable frame number if RAM still has space.
3. Evict the resident data page farthest from the requested page on the ring of page numbers. The traversal visits table rows in ascending order and retains the first page in a tie.

A replacement table is cleared before linking it into the tree. For a data page, the simulator restores any saved contents first. A hit reads one entry per level. A miss may scan all reachable table rows for each missing level.

## Configurations and checks

The default library uses 4 offset bits, 10 physical address bits and 20 virtual address bits. The test build compiles each alternative geometry into both the translation code and its simulator. All addresses and cyclic distances use unsigned 64-bit arithmetic. The represented address spaces must have widths below 64, every frame number must fit in a signed table word, and RAM must fit a root-to-data path. The physical simulator allocates RAM on the host, so large physical address spaces also require sufficient host memory.

| Test geometry | Offset bits | Physical bits | Virtual bits | Behavior exercised |
| --- | ---: | ---: | ---: | --- |
| Course default | 4 | 10 | 20 | Four-level tree, multiple resident branches |
| Binary | 1 | 4 | 5 | Two entries per table |
| Deep | 2 | 5 | 12 | Five table levels in eight frames |
| Partial root | 2 | 5 | 7 | One-bit root followed by two two-bit levels |
| Minimum frames | 2 | 4 | 8 | Exactly one full path fits |
| Single level | 3 | 4 | 6 | One data frame, repeated evictions |
| Surplus frames | 3 | 9 | 6 | All virtual pages fit in RAM |
| Wide addresses | 4 | 9 | 63 | High page numbers, 59-bit page-number arithmetic |
| Frame policy | 2 | 5 | 6 | Empty-table priority, active path, free frames, cyclic ties |

The tests write distinct signed values, revisit addresses in a fixed shuffled order, and compare restored values with an independent record. They also traverse physical memory to check unique frame ownership, physical bounds, contiguous allocation, and the mapping of the word just accessed. Two small hand-built trees pin down replacement decisions that value checks alone could miss.

## Source and attribution

`VirtualMemory.cpp`, `VirtualMemoryHelpers.h`, and `BitCalculations.h` derive from the submitted implementation for *Operating Systems 67808*. This edition keeps its page-table walk, depth-first scan and replacement policy, and revises the integer widths and active-table check. The configuration header, CMake build, tests and demo were prepared for this edition. The original assignment supplied an API and physical-memory emulator. The public edition declares the same page-access operations and provides a small [RAM and swap simulator](simulator/PhysicalMemory.cpp) for its build. The `virtual_memory` library links separately from `vm_simulator`.
