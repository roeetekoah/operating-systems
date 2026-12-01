#include "MapReduceFramework.h"
#include "JobContext.h"
#include "Utils.h"

JobHandle startMapReduceJob(const MapReduceClient& client, const InputVec& inputVec,
                            OutputVec& outputVec, int multiThreadLevel)
{
    JobContext* job = safe_new<JobContext>(client, inputVec, outputVec, multiThreadLevel);
    job->start();
    return job;
}

void waitForJob(JobHandle job)
{
    auto* context = static_cast<JobContext*>(job);
    std::call_once(context->joined_flag, [&] {
        for (auto& worker : context->workers) {
            worker.th.join();
        }
    });
}

void getJobState(JobHandle job, JobState* state)
{
    if (state) {
        *state = static_cast<JobContext*>(job)->state.get_state();
    }
}

void closeJobHandle(JobHandle job)
{
    waitForJob(job);
    delete static_cast<JobContext*>(job);
}
