#pragma once

#include <algorithm>
#include <chrono>
#include <cstdint>

// Both timed loops run the same index sequence. The opaque zero preserves
// the dependency on the selected operand without changing the next index.
template<bool Random, bool Read>
double iteration_time(uint64_t count, const uint64_t* words, uint64_t length, uint64_t zero)
{
    using Clock = std::chrono::steady_clock;
    uint64_t state = 12345;
    const auto start = Clock::now();
    for (uint64_t i = 0; i < count; ++i) {
        const auto index = (Random ? state : i) % length;
        state ^= zero & (Read ? words[index] : index);
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
    }
    asm volatile("" : "+r"(state) : : "memory");
    const auto elapsed = std::chrono::duration<double, std::nano>(Clock::now() - start);
    return elapsed.count() / count;
}

template<bool Random>
double access_cost(uint64_t repeats, const uint64_t* words, uint64_t length, uint64_t zero)
{
    const auto count = std::max(repeats, length);
    const auto baseline = iteration_time<Random, false>(count, words, length, zero);
    return iteration_time<Random, true>(count, words, length, zero) - baseline;
}
