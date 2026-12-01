#pragma once

#include "BitCalculations.h"
#include "PhysicalMemory.h"

namespace {

// Frame zero is the root and can never be selected for reuse or eviction.
struct DfsWalk {
    uint64_t maxFrame = 0;
    word_t emptyFrame = 0;
    uint64_t emptyParentAddr = 0;
    word_t evictionFrame = 0;
    uint64_t evictPage = 0;
    uint64_t evictParentAddr = 0;
    uint64_t bestDist = 0;
};

void zeroPageTable(uint64_t frame) {
    for (uint64_t i = 0; i < PAGE_SIZE; ++i) {
        PMwrite(frame * PAGE_SIZE + i, 0);
    }
}

void dfScan(uint64_t frame, int depth, uint64_t parentAddr, uint64_t targetPage,
            uint64_t activeTable, DfsWalk& walk, uint64_t currentPagePrefix) {
    bool empty = true;
    for (uint64_t i = 0; i < PAGE_SIZE; ++i) {
        const uint64_t entryAddr = frame * PAGE_SIZE + i;
        word_t child;
        PMread(entryAddr, &child);
        if (child == 0) {
            continue;
        }
        empty = false;
        if (static_cast<uint64_t>(child) > walk.maxFrame) {
            walk.maxFrame = child;
        }

        const uint64_t prefix = (currentPagePrefix << OFFSET_WIDTH) | i;
        if (depth + 1 < TABLES_DEPTH) {
            dfScan(child, depth + 1, entryAddr, targetPage, activeTable, walk, prefix);
        } else {
            const uint64_t distance = cyclicDistance(prefix, targetPage);
            if (walk.evictionFrame == 0 || distance > walk.bestDist) {
                walk.evictPage = prefix;
                walk.evictionFrame = child;
                walk.evictParentAddr = entryAddr;
                walk.bestDist = distance;
            }
        }
    }

    // Higher ancestors already contain a pointer along the active path.
    if (empty && frame != 0 && frame != activeTable && walk.emptyFrame == 0) {
        walk.emptyFrame = static_cast<word_t>(frame);
        walk.emptyParentAddr = parentAddr;
    }
}

word_t allocateFrame(uint64_t parentEntryAddr, uint64_t pageNum, bool isLeaf) {
    DfsWalk walk;
    dfScan(0, 0, 0, pageNum, parentEntryAddr / PAGE_SIZE, walk, 0);

    word_t chosenFrame;
    if (walk.emptyFrame != 0) {
        chosenFrame = walk.emptyFrame;
        PMwrite(walk.emptyParentAddr, 0);
    } else if (walk.maxFrame + 1 < NUM_FRAMES) {
        chosenFrame = static_cast<word_t>(walk.maxFrame + 1);
    } else {
        chosenFrame = walk.evictionFrame;
        PMwrite(walk.evictParentAddr, 0);
        PMevict(chosenFrame, walk.evictPage);
    }

    if (isLeaf) {
        PMrestore(chosenFrame, pageNum);
    } else {
        zeroPageTable(chosenFrame);
    }
    PMwrite(parentEntryAddr, chosenFrame);
    return chosenFrame;
}

uint64_t walkToLeaf(uint64_t virtualAddress) {
    const uint64_t pageNum = getPageNumber(virtualAddress);
    word_t frame = 0;
    for (int level = 0; level < TABLES_DEPTH; ++level) {
        const uint64_t entryAddr = static_cast<uint64_t>(frame) * PAGE_SIZE
                                   + extractBits(virtualAddress, level);
        word_t child;
        PMread(entryAddr, &child);
        if (child == 0) {
            child = allocateFrame(entryAddr, pageNum, level + 1 == TABLES_DEPTH);
        }
        frame = child;
    }
    return static_cast<uint64_t>(frame) * PAGE_SIZE + extractOffset(virtualAddress);
}

} // namespace
