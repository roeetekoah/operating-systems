#pragma once

#include <cstdint>
#include <limits>

using word_t = int;

// The default geometry is the one supplied with the course simulator.
#ifndef VM_OFFSET_BITS
#define VM_OFFSET_BITS 4
#endif
#ifndef VM_PHYSICAL_BITS
#define VM_PHYSICAL_BITS 10
#endif
#ifndef VM_VIRTUAL_BITS
#define VM_VIRTUAL_BITS 20
#endif

constexpr int OFFSET_WIDTH = VM_OFFSET_BITS;
constexpr int PHYSICAL_ADDRESS_WIDTH = VM_PHYSICAL_BITS;
constexpr int VIRTUAL_ADDRESS_WIDTH = VM_VIRTUAL_BITS;
static_assert(OFFSET_WIDTH > 0 && OFFSET_WIDTH < PHYSICAL_ADDRESS_WIDTH);
static_assert(OFFSET_WIDTH < VIRTUAL_ADDRESS_WIDTH);
static_assert(PHYSICAL_ADDRESS_WIDTH < 64 && VIRTUAL_ADDRESS_WIDTH < 64);

constexpr uint64_t PAGE_SIZE = uint64_t{1} << OFFSET_WIDTH;
constexpr uint64_t RAM_SIZE = uint64_t{1} << PHYSICAL_ADDRESS_WIDTH;
constexpr uint64_t VIRTUAL_MEMORY_SIZE = uint64_t{1} << VIRTUAL_ADDRESS_WIDTH;
constexpr uint64_t NUM_FRAMES = RAM_SIZE / PAGE_SIZE;
constexpr uint64_t NUM_PAGES = VIRTUAL_MEMORY_SIZE / PAGE_SIZE;
constexpr int TABLES_DEPTH = (VIRTUAL_ADDRESS_WIDTH - 1) / OFFSET_WIDTH;
static_assert(NUM_FRAMES - 1 <= std::numeric_limits<word_t>::max(),
              "Every frame index must fit in a page-table entry");
static_assert(NUM_FRAMES >= TABLES_DEPTH + 1u,
              "RAM must hold the root, a full path and its data page");
