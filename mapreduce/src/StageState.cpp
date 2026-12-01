#include "StageState.h"
#include "Utils.h"
#include <cmath>

void StageState::set_stage(stage_t stage, std::size_t total)
{
    if (total > COUNT_MASK) {
        SYSTEM_ERROR_EXIT("stage exceeds the 31-bit progress counter");
    }
    state.store((std::uint64_t(stage) << STAGE_SHIFT) |
                (std::uint64_t(total) << TOTAL_SHIFT));
}

void StageState::inc_processed(std::size_t count)
{
    state.fetch_add(count);
}

JobState StageState::get_state() const
{
    const auto snapshot = state.load();
    const auto stage = static_cast<stage_t>(snapshot >> STAGE_SHIFT);
    const auto processed = snapshot & COUNT_MASK;
    const auto total = (snapshot >> TOTAL_SHIFT) & COUNT_MASK;
    if (processed == total) {
        return {stage, 100.0f};
    }

    const float percent = static_cast<float>(100.0 * processed / total);
    // The float API must distinguish the last unfinished item on large jobs.
    return {stage, percent < 100.0f ? percent : std::nextafter(100.0f, 0.0f)};
}
