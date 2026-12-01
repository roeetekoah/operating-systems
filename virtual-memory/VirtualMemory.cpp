#include "VirtualMemory.h"
#include "VirtualMemoryHelpers.h"

void VMinitialize() {
    zeroPageTable(0);
}

int VMread(uint64_t virtualAddress, word_t* value) {
    if (virtualAddress >= VIRTUAL_MEMORY_SIZE || value == nullptr) {
        return 0;
    }
    PMread(walkToLeaf(virtualAddress), value);
    return 1;
}

int VMwrite(uint64_t virtualAddress, word_t value) {
    if (virtualAddress >= VIRTUAL_MEMORY_SIZE) {
        return 0;
    }
    PMwrite(walkToLeaf(virtualAddress), value);
    return 1;
}
