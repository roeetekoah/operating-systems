#include "ThreadContext.h"
#include "JobContext.h"

ThreadContext::ThreadContext(int tid, JobContext* job): tid(tid), job(job) {};