#include "JobContext.h"
#include "Utils.h"
#include "WorkerLogic.h"

JobContext::JobContext(const MapReduceClient& client, const InputVec& input_vec,
                       OutputVec& output_vec, int num_threads)
    : num_threads(num_threads), phase_barrier(num_threads), client(client),
      input_vec(input_vec), output_vec(output_vec)
{
    if (num_threads < 1) {
        SYSTEM_ERROR_EXIT("at least one worker is required");
    }
}

void JobContext::start()
{
    state.set_stage(MAP_STAGE, input_vec.size());
    workers.reserve(num_threads);
    for (int tid = 0; tid < num_threads; ++tid) {
        workers.emplace_back(tid, this);
    }

    // Every context and intermediate buffer has a stable address before launch.
    for (auto& worker : workers) {
        try {
            worker.th = std::thread(work, &worker.ctx);
        } catch (const std::system_error&) {
            SYSTEM_ERROR_EXIT("failed to create worker thread");
        }
    }
}
