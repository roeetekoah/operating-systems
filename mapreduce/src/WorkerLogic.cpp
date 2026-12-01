#include "WorkerLogic.h"
#include "JobContext.h"
#include <algorithm>
#include <utility>

namespace {
void map_phase(ThreadContext* th_ctx)
{
    JobContext* job = th_ctx->job;
    for (;;) {
        const auto index = job->acquired_tasks.fetch_add(1);
        if (index >= job->input_vec.size()) {
            return;
        }
        const auto& input = job->input_vec[index];
        job->client.map(input.first, input.second, th_ctx);
        job->state.inc_processed();
    }
}

bool equal_keys(const K2* a, const K2* b)
{
    return !(*a < *b) && !(*b < *a);
}

K2* find_max_key(const JobContext& job)
{
    K2* max_key = nullptr;
    for (const auto& worker : job.workers) {
        const auto& vec = worker.ctx.inter_vec;
        if (!vec.empty()) {
            K2* candidate = vec.back().first;
            if (!max_key || *max_key < *candidate) {
                max_key = candidate;
            }
        }
    }
    return max_key;
}

IntermediateVec extract_current_group(JobContext& job, const K2* key)
{
    IntermediateVec group;
    for (auto& worker : job.workers) {
        auto& vec = worker.ctx.inter_vec;
        while (!vec.empty() && equal_keys(key, vec.back().first)) {
            group.push_back(vec.back());
            vec.pop_back();
            job.state.inc_processed();
        }
    }
    return group;
}

void shuffle(JobContext& job)
{
    std::size_t total = 0;
    for (const auto& worker : job.workers) {
        total += worker.ctx.inter_vec.size();
    }

    job.state.set_stage(SHUFFLE_STAGE, total);
    while (K2* key = find_max_key(job)) {
        job.intermediate_vec.push_back(extract_current_group(job, key));
    }

    // The phase barrier publishes the immutable groups and new counter together.
    job.acquired_tasks.store(0);
    job.state.set_stage(REDUCE_STAGE, total);
}

void reduce_phase(ThreadContext* th_ctx)
{
    JobContext* job = th_ctx->job;
    for (;;) {
        const auto index = job->acquired_tasks.fetch_add(1);
        if (index >= job->intermediate_vec.size()) {
            return;
        }
        const auto& group = job->intermediate_vec[index];
        job->client.reduce(&group, th_ctx);
        job->state.inc_processed(group.size());
    }
}

bool sort_k2(const IntermediatePair& a, const IntermediatePair& b)
{
    return *a.first < *b.first;
}
} // namespace

void work(ThreadContext* th_ctx)
{
    map_phase(th_ctx);
    std::sort(th_ctx->inter_vec.begin(), th_ctx->inter_vec.end(), sort_k2);
    th_ctx->job->phase_barrier.barrier();

    if (th_ctx->tid == ThreadContext::main_tid) {
        shuffle(*th_ctx->job);
    }
    th_ctx->job->phase_barrier.barrier();
    reduce_phase(th_ctx);
}
