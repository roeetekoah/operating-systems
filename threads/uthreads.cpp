#include "uthreads.h"
#include "scheduler.h"
#include "errors.h"
#include "timer_signal.h"

namespace {
// Every public operation, including a query, sees a complete scheduler state.
// Self-termination abandons its frame, so no guard here requires destruction.
template <typename Method, typename... Args>
int call_scheduler(Method method, Args... args)
{
    const sigset_t signals = timer_signal_set();
    sigset_t previous;
    if (sigprocmask(SIG_BLOCK, &signals, &previous) < 0)
        system_error("could not block the timer signal\n");
    const int result = (ThreadScheduler::instance().*method)(args...);
    if (sigprocmask(SIG_SETMASK, &previous, nullptr) < 0)
        system_error("could not restore the signal mask\n");
    return result;
}
}

int uthread_init(int quantum_usecs)
{
    return call_scheduler(&ThreadScheduler::init, quantum_usecs);
}

int uthread_spawn(thread_entry_point entry_point)
{
    return call_scheduler(&ThreadScheduler::spawn, entry_point);
}

int uthread_terminate(int tid)
{
    return call_scheduler(&ThreadScheduler::terminate, tid);
}

int uthread_block(int tid)
{
    return call_scheduler(&ThreadScheduler::block, tid);
}

int uthread_resume(int tid)
{
    return call_scheduler(&ThreadScheduler::resume, tid);
}

int uthread_sleep(int num_quantums)
{
    return call_scheduler(&ThreadScheduler::sleep, num_quantums);
}

int uthread_get_tid()
{
    return call_scheduler(&ThreadScheduler::get_tid);
}

int uthread_get_total_quantums()
{
    return call_scheduler(&ThreadScheduler::get_total_quantums);
}

int uthread_get_quantums(int tid)
{
    return call_scheduler(&ThreadScheduler::get_quantums, tid);
}
