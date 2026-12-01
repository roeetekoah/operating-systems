#include "PhysicalMemory.h"
#include "VirtualMemory.h"

#include <cstdlib>
#include <iostream>
#include <string>

namespace {

static_assert(PAGE_SIZE == 4 && NUM_FRAMES == 8 && NUM_PAGES == 16);

void require(bool result, const char* description) {
    if (!result) {
        std::cerr << description << '\n';
        std::exit(EXIT_FAILURE);
    }
}

word_t entry(uint64_t frame, uint64_t row) {
    word_t value;
    PMread(frame * PAGE_SIZE + row, &value);
    return value;
}

void checkReuse() {
    // Frame 1 is the empty active table. Frame 2 is an empty sibling.
    // Table 3 points to data in frame 4; frames 5, 6 and 7 are available.
    PMwrite(0, 1);
    PMwrite(1, 2);
    PMwrite(2, 3);
    PMwrite(3 * PAGE_SIZE, 4);

    require(VMwrite(3 * PAGE_SIZE, 33) == 1, "Write failed");
    require(entry(0, 0) == 1 && entry(0, 1) == 0 && entry(1, 3) == 2,
            "Empty sibling should be detached and reused before a free frame");
    require(entry(0, 2) == 3 && entry(3, 0) == 4, "Unrelated branch changed");

    require(VMwrite(PAGE_SIZE, 11) == 1 && entry(1, 1) == 5,
            "Next allocation should use the next unallocated frame");
}

void checkEvictionTie() {
    // Resident pages 7, 9 and 12 have circular distances 7, 7 and 4 from 0.
    // The active table (frame 1) is empty. All eight frames are occupied.
    for (word_t row = 0; row < 4; ++row) {
        PMwrite(row, row + 1);
    }
    PMwrite(2 * PAGE_SIZE + 3, 5);
    PMwrite(3 * PAGE_SIZE + 1, 6);
    PMwrite(4 * PAGE_SIZE, 7);
    PMwrite(5 * PAGE_SIZE + 1, -91);
    require(VMwrite(0, 42) == 1, "Write failed");
    require(entry(2, 3) == 0 && entry(1, 0) == 5,
            "First equally distant page should give its frame to page 0");
    require(entry(3, 1) == 6 && entry(4, 0) == 7, "Wrong victim was detached");
    word_t value;
    require(VMread(7 * PAGE_SIZE + 1, &value) == 1 && value == -91,
            "Previously evicted page lost its data");
}

} // namespace

int main(int argc, char** argv) {
    require(argc == 2, "Pass reuse or tie");
    VMinitialize();
    const std::string mode = argv[1];
    if (mode == "reuse") {
        checkReuse();
    } else {
        require(mode == "tie", "Unknown scenario");
        checkEvictionTie();
    }
}
