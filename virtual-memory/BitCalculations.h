#pragma once

#include "MemoryConstants.h"

inline uint64_t getPageNumber(uint64_t virtualAddress) {
    return virtualAddress >> OFFSET_WIDTH;
}

inline uint64_t extractBits(uint64_t virtualAddress, int level) {
    const int shift = OFFSET_WIDTH * (TABLES_DEPTH - 1 - level);
    return (getPageNumber(virtualAddress) >> shift) & (PAGE_SIZE - 1);
}

inline uint64_t extractOffset(uint64_t virtualAddress) {
    return virtualAddress & (PAGE_SIZE - 1);
}

inline uint64_t cyclicDistance(uint64_t a, uint64_t b) {
    const uint64_t diff = (a > b) ? a - b : b - a;
    return (NUM_PAGES - diff < diff) ? NUM_PAGES - diff : diff;
}
