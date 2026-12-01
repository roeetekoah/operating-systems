#pragma once
#include "MapReduceClient.h"

using JobHandle = void*;
enum stage_t { UNDEFINED_STAGE, MAP_STAGE, SHUFFLE_STAGE, REDUCE_STAGE };
struct JobState {
    stage_t stage;
    float percentage;
};

JobHandle startMapReduceJob(const MapReduceClient& client, const InputVec& input,
                            OutputVec& output, int workers);
void getJobState(JobHandle job, JobState* result);
void waitForJob(JobHandle job);
void closeJobHandle(JobHandle job);
void emit2(K2* key, V2* value, void* context);
void emit3(K3* key, V3* value, void* context);
