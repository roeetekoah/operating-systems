#include "Emit.h"
#include "JobContext.h"

void emit2(K2* key, V2* value, void* context)
{
    auto* worker = static_cast<ThreadContext*>(context);
    worker->inter_vec.emplace_back(key, value);
}

void emit3(K3* key, V3* value, void* context)
{
    auto* job = static_cast<ThreadContext*>(context)->job;
    std::lock_guard<std::mutex> lock(job->output_mtx);
    job->output_vec.emplace_back(key, value);
}
