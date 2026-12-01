#ifndef JOB_CONTEXT_H
#define JOB_CONTEXT_H

#include "Barrier.h"
#include "StageState.h"
#include "ThreadContext.h"
#include <atomic>
#include <mutex>
#include <thread>
#include <vector>

struct Worker {
    Worker(int tid, JobContext* job) : ctx(tid, job) {}
    ThreadContext ctx;
    std::thread th;
};

class JobContext {
public:
    JobContext(const MapReduceClient& client, const InputVec& input_vec,
               OutputVec& output_vec, int num_threads);
    void start();

    const int num_threads;
    Barrier phase_barrier;
    const MapReduceClient& client;
    StageState state;
    std::once_flag joined_flag;
    std::vector<Worker> workers;
    std::vector<IntermediateVec> intermediate_vec;
    const InputVec& input_vec;
    std::mutex output_mtx;
    OutputVec& output_vec;
    std::atomic<std::size_t> acquired_tasks{0};
};

#endif
