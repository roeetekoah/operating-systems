#ifndef STAGE_STATE_H
#define STAGE_STATE_H

#include "MapReduceFramework.h"
#include <atomic>
#include <cstddef>
#include <cstdint>

class StageState {
public:
    void set_stage(stage_t stage, std::size_t total);
    void inc_processed(std::size_t count = 1);
    JobState get_state() const;

private:
    static constexpr unsigned TOTAL_SHIFT = 31;
    static constexpr unsigned STAGE_SHIFT = 62;
    static constexpr std::uint64_t COUNT_MASK = (std::uint64_t{1} << TOTAL_SHIFT) - 1;
    std::atomic<std::uint64_t> state{0};
};

#endif
