#ifndef THREAD_CONTEXT_H
#define THREAD_CONTEXT_H

#include "MapReduceClient.h"
class JobContext;

class ThreadContext {
public:
    ThreadContext(int tid, JobContext* job);
    static constexpr int main_tid = 0;

    int tid;
    JobContext* job;
    IntermediateVec inter_vec;
};

#endif
