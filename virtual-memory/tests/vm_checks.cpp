#include "BitCalculations.h"
#include "PhysicalMemory.h"
#include "VirtualMemory.h"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <map>
#include <random>
#include <set>
#include <vector>

namespace {

void require(bool result, const char* description) {
    if (!result) {
        std::cerr << description << '\n';
        std::exit(EXIT_FAILURE);
    }
}

word_t physicalWord(uint64_t address) {
    word_t value;
    PMread(address, &value);
    return value;
}

// Read the actual tree through the simulator's physical-memory API.
void inspectTable(uint64_t frame, int depth, uint64_t prefix,
                  std::set<uint64_t>& frames, std::map<uint64_t, uint64_t>& pages) {
    for (uint64_t row = 0; row < PAGE_SIZE; ++row) {
        const word_t child = physicalWord(frame * PAGE_SIZE + row);
        if (child == 0) {
            continue;
        }
        require(child > 0 && static_cast<uint64_t>(child) < NUM_FRAMES,
                "Table points outside simulated RAM");
        require(frames.insert(child).second, "Frame has multiple parents or a cycle");
        const uint64_t nextPrefix = prefix * PAGE_SIZE + row;
        if (depth + 1 == TABLES_DEPTH) {
            require(nextPrefix < NUM_PAGES, "Leaf is outside the virtual address space");
            pages.emplace(nextPrefix, child);
        } else {
            inspectTable(child, depth + 1, nextPrefix, frames, pages);
        }
    }
}

void checkTranslation(uint64_t address, word_t expected) {
    std::set<uint64_t> frames{0};
    std::map<uint64_t, uint64_t> pages;
    inspectTable(0, 0, 0, frames, pages);
    require(*frames.rbegin() + 1 == frames.size(), "Allocated frames have a hole");
    const auto page = pages.find(address / PAGE_SIZE);
    require(page != pages.end(), "Accessed page is missing from the physical tree");
    require(physicalWord(page->second * PAGE_SIZE + address % PAGE_SIZE) == expected,
            "Virtual address translated to the wrong physical word");
}

} // namespace

int main() {
    VMinitialize();
    word_t untouched = 123;
    for (uint64_t invalid : {VIRTUAL_MEMORY_SIZE, std::numeric_limits<uint64_t>::max()}) {
        require(VMwrite(invalid, 0) == 0, "Write accepted an invalid address");
        require(VMread(invalid, &untouched) == 0 && untouched == 123,
                "Invalid read changed the destination or succeeded");
    }
    require(VMread(0, nullptr) == 0, "Read accepted an empty destination");
    for (uint64_t row = 0; row < PAGE_SIZE; ++row) {
        require(physicalWord(row) == 0, "Rejected access modified an empty root");
    }
    require(cyclicDistance(0, NUM_PAGES - 1) == 1, "Distance ignored wraparound");
    require(cyclicDistance(0, NUM_PAGES / 2) == NUM_PAGES / 2,
            "Maximum cyclic distance lost precision");

    const uint64_t sampleCount = std::min(NUM_PAGES, 2 * NUM_FRAMES + 1);
    std::set<uint64_t> pages{NUM_PAGES - 1, NUM_PAGES / 2};
    for (uint64_t i = 0; i < sampleCount; ++i) {
        pages.insert(i);
        pages.insert(i * (NUM_PAGES / sampleCount));
    }

    std::vector<uint64_t> addresses;
    for (uint64_t page : pages) {
        addresses.push_back(page * PAGE_SIZE);
        addresses.push_back(page * PAGE_SIZE + PAGE_SIZE - 1);
    }
    std::mt19937 random(34453);
    std::map<uint64_t, word_t> values;
    for (int pass = 0; pass < 2; ++pass) {
        std::shuffle(addresses.begin(), addresses.end(), random);
        for (size_t i = 0; i < addresses.size(); ++i) {
            const uint64_t address = addresses[i];
            if (pass == 1 && i % 2 == 0) {
                continue; // Keep half of the original values.
            }
            const word_t value = (pass == 0 ? 1 : -1) * static_cast<word_t>(i + 1);
            require(VMwrite(address, value) == 1, "Valid write failed");
            values[address] = value;
            checkTranslation(address, value);
        }
    }
    std::shuffle(addresses.begin(), addresses.end(), random);
    for (uint64_t address : addresses) {
        word_t actual;
        require(VMread(address, &actual) == 1 && actual == values.at(address),
                "Value changed across eviction, restoration or overwrite");
        checkTranslation(address, actual);
    }
    std::cout << "Verified " << addresses.size() << " addresses with "
              << TABLES_DEPTH << " levels and " << NUM_FRAMES << " frames\n";
}
