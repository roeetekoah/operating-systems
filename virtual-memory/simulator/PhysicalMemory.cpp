#include "PhysicalMemory.h"

#include <array>
#include <map>
#include <stdexcept>
#include <vector>

namespace {
using Page = std::array<word_t, PAGE_SIZE>;
std::vector<Page> frames(NUM_FRAMES);
std::map<uint64_t, Page> disk;

word_t& physical_word(uint64_t address)
{
    return frames.at(address / PAGE_SIZE)[address % PAGE_SIZE];
}
}

void PMread(uint64_t address, word_t* destination)
{
    *destination = physical_word(address);
}

void PMwrite(uint64_t address, word_t value)
{
    physical_word(address) = value;
}

void PMevict(uint64_t frame, uint64_t page)
{
    if (page >= NUM_PAGES || !disk.emplace(page, frames.at(frame)).second)
        throw std::logic_error("Invalid eviction");
}

void PMrestore(uint64_t frame, uint64_t page)
{
    auto& contents = frames.at(frame);
    const auto found = disk.find(page);
    if (found == disk.end()) {
        contents.fill(0);
    } else {
        contents = found->second;
        disk.erase(found);
    }
}
