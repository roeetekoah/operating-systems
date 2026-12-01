#include "MapReduceFramework.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cstdlib>
#include <future>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>

namespace {
void require(bool condition, const char* message)
{
    if (!condition) {
        std::cerr << message << '\n';
        std::exit(1);
    }
}

class Checkpoint {
public:
    void pause(std::size_t weight) {
        std::unique_lock<std::mutex> lock(mutex);
        weights.push_back(weight);
        const auto ticket = weights.size();
        cv.notify_all();
        cv.wait(lock, [&] { return permits >= ticket; });
    }

    std::size_t await(std::size_t count) {
        std::unique_lock<std::mutex> lock(mutex);
        cv.wait(lock, [&] { return weights.size() >= count; });
        return weights[count - 1];
    }

    void release(std::size_t count) {
        std::lock_guard<std::mutex> lock(mutex);
        permits = count;
        cv.notify_all();
    }

private:
    std::mutex mutex;
    std::condition_variable cv;
    std::vector<std::size_t> weights;
    std::size_t permits = 0;
};

struct Record : K1, K2, K3 {
    Record(unsigned id, unsigned group) : id(id), group(group) {}
    unsigned id, group;
    bool operator<(const K1& other) const override {
        return id < static_cast<const Record&>(other).id;
    }
    bool operator<(const K2& other) const override {
        return group < static_cast<const Record&>(other).group;
    }
    bool operator<(const K3& other) const override {
        return group < static_cast<const Record&>(other).group;
    }
};

// Each record has a separate object; equivalent intermediate keys can have different addresses.
class Probe : public MapReduceClient {
public:
    Probe(const std::vector<unsigned>& groups, unsigned group_count, bool emit_intermediate = true)
        : emitting(emit_intermediate), mapped(groups.size()), reduced(groups.size()),
          calls(group_count), expected_groups(group_count)
    {
        for (auto& n : mapped) n.store(0);
        for (auto& n : reduced) n.store(0);
        for (auto& n : calls) n.store(0);
        for (unsigned i = 0; i < groups.size(); ++i) {
            require(groups[i] < group_count, "invalid test data");
            records.emplace_back(i, groups[i]);
            if (emitting) expected_groups[groups[i]]++;
        }
        for (auto& record : records) input.emplace_back(&record, nullptr);
    }

    void map(const K1* key, const V1*, void* context) const override {
        const auto id = static_cast<const Record*>(key)->id;
        mapped[id]++;
        if (emitting) emit2(static_cast<Record*>(input[id].first), nullptr, context);
        if (map_point) map_point->pause(1);
    }

    void reduce(const IntermediateVec* group, void* context) const override {
        require(!group->empty(), "empty group passed to reduce");
        auto* first = static_cast<Record*>(group->front().first);
        calls[first->group]++;
        for (const auto& pair : *group) {
            const auto& record = *static_cast<Record*>(pair.first);
            require(record.group == first->group, "inequivalent keys grouped together");
            reduced[record.id]++;
        }
        if (first->group % 2) {
            emit3(first, nullptr, context);
            emit3(first, nullptr, context);
        }
        if (reduce_point) reduce_point->pause(group->size());
    }

    JobHandle launch(int workers) { return startMapReduceJob(*this, input, output, workers); }

    void verify() const {
        for (const auto& n : mapped) require(n.load() == 1, "input mapped other than once");
        for (const auto& n : reduced) require(n.load() == unsigned(emitting), "wrong reduced multiplicity");
        std::vector<unsigned> outputs(calls.size());
        for (const auto& pair : output) outputs[static_cast<const Record*>(pair.first)->group]++;
        for (std::size_t i = 0; i < calls.size(); ++i) {
            const bool present = expected_groups[i] != 0;
            require(calls[i].load() == unsigned(present), "group split or lost");
            require(outputs[i] == (present && i % 2 ? 2u : 0u), "wrong output multiplicity");
        }
    }

    Checkpoint* map_point = nullptr;
    Checkpoint* reduce_point = nullptr;
private:
    bool emitting;
    std::vector<Record> records;
    InputVec input;
    OutputVec output;
    mutable std::vector<std::atomic<unsigned>> mapped, reduced, calls;
    std::vector<unsigned> expected_groups;
};

void expect_state(JobHandle job, stage_t stage, float percentage)
{
    JobState state;
    getJobState(job, &state);
    require(state.stage == stage, "unexpected stage");
    require(std::abs(state.percentage - percentage) < 0.001f, "incorrect progress");
}

void check_workload()
{
    std::vector<unsigned> keys;
    for (unsigned i = 0; i < 997; ++i) keys.push_back((i * 7) % 23);
    for (int workers : {1, 2, 8, 16}) {
        for (int repeat = 0; repeat < 6; ++repeat) {
            Probe probe(keys, 23);
            auto job = probe.launch(workers);
            JobState previous{UNDEFINED_STAGE, 0};
            for (;;) {
                JobState state;
                getJobState(job, &state);
                require(state.stage >= MAP_STAGE && state.stage <= REDUCE_STAGE, "invalid stage");
                require(state.percentage >= 0 && state.percentage <= 100, "progress out of range");
                require(state.stage >= previous.stage, "stage went backwards");
                if (previous.stage == state.stage)
                    require(state.percentage >= previous.percentage, "progress went backwards");
                if (state.stage == REDUCE_STAGE && state.percentage == 100) break;
                previous = state;
                std::this_thread::yield();
            }
            closeJobHandle(job);
            probe.verify();
        }
    }
    for (int repeat = 0; repeat < 12; ++repeat) {
        Probe empty({}, 0);
        auto job = empty.launch(12);
        waitForJob(job);
        expect_state(job, REDUCE_STAGE, 100);
        closeJobHandle(job);
        empty.verify();
    }
    Probe filtered(keys, 23, false);
    auto job = filtered.launch(8);
    waitForJob(job);
    expect_state(job, REDUCE_STAGE, 100);
    closeJobHandle(job);
    filtered.verify();
}

void check_progress()
{
    Checkpoint map_point, reduce_point;
    Probe probe({1, 1, 1, 0}, 2);
    probe.map_point = &map_point;
    probe.reduce_point = &reduce_point;
    auto job = probe.launch(1);
    for (unsigned n = 1; n <= 4; ++n) {
        map_point.await(n);
        expect_state(job, MAP_STAGE, 25.0f * (n - 1));
        map_point.release(n);
    }

    const auto first_weight = reduce_point.await(1);
    expect_state(job, REDUCE_STAGE, 0);
    reduce_point.release(1);
    reduce_point.await(2);
    expect_state(job, REDUCE_STAGE, 25.0f * first_weight);
    reduce_point.release(2);
    waitForJob(job);
    expect_state(job, REDUCE_STAGE, 100);
    closeJobHandle(job);
    probe.verify();

    Checkpoint overlap;
    Probe parallel({0, 1, 2, 3}, 4);
    parallel.reduce_point = &overlap;
    job = parallel.launch(4);
    overlap.await(4); // all four reducers have entered before any can return
    expect_state(job, REDUCE_STAGE, 0);
    overlap.release(4);
    closeJobHandle(job);
    parallel.verify();
}

void check_lifecycle()
{
    Probe a({0, 1}, 2), b({2, 3, 4}, 5);
    Checkpoint hold_a, hold_b;
    a.map_point = &hold_a;
    b.map_point = &hold_b;
    auto launch_a = std::async(std::launch::async, [&] { return a.launch(2); });
    auto launch_b = std::async(std::launch::async, [&] { return b.launch(3); });
    auto first = launch_a.get();
    auto second = launch_b.get();
    hold_a.await(2);
    hold_b.await(3);
    expect_state(first, MAP_STAGE, 0);
    expect_state(second, MAP_STAGE, 0);

    auto wait_a = std::async(std::launch::async, [=] { waitForJob(first); });
    auto also_wait_a = std::async(std::launch::async, [=] { waitForJob(first); });
    auto close_b = std::async(std::launch::async, [=] { closeJobHandle(second); });
    hold_b.release(3);
    close_b.get();
    b.verify();
    expect_state(first, MAP_STAGE, 0);
    hold_a.release(2);
    wait_a.get();
    also_wait_a.get();
    waitForJob(first);
    expect_state(first, REDUCE_STAGE, 100);
    closeJobHandle(first);
    a.verify();
}
} // namespace

int main(int argc, char** argv)
{
    require(argc == 2, "expected workload, progress, or lifecycle");
    const std::string scenario = argv[1];
    if (scenario == "workload") check_workload();
    else if (scenario == "progress") check_progress();
    else if (scenario == "lifecycle") check_lifecycle();
    else require(false, "unknown scenario");
}
