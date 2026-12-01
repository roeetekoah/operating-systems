#include "PhysicalMemory.h"
#include "VirtualMemory.h"

#include <iostream>

int main() {
    static_assert(TABLES_DEPTH == 1 && NUM_FRAMES == 2);
    VMinitialize();
    // Frame 0 is the root. Two addresses on different pages must share frame 1.
    const uint64_t firstAddress = 2;
    const uint64_t secondAddress = PAGE_SIZE + 2;
    if (!VMwrite(firstAddress, 41) || !VMwrite(secondAddress, 73)) {
        return 1;
    }
    word_t firstEntry, secondEntry;
    PMread(0, &firstEntry);
    PMread(1, &secondEntry);
    std::cout << "After writing 41 to address " << firstAddress << " and 73 to address "
              << secondAddress << ", root entries for pages 0 and 1 are "
              << firstEntry << " and " << secondEntry << ".\n";

    word_t value;
    if (firstEntry != 0 || secondEntry != 1 || !VMread(firstAddress, &value)) {
        return 1;
    }
    PMread(0, &firstEntry);
    PMread(1, &secondEntry);
    std::cout << "Reading address " << firstAddress << " restores " << value
              << ". Root entries are now " << firstEntry << " and " << secondEntry << ".\n";
    return value == 41 && firstEntry == 1 && secondEntry == 0 ? 0 : 1;
}
