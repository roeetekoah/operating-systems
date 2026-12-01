#include "uthread.h"
#include "errors.h"
#include <climits>

void uThread::initialize(int tid, thread_entry_point entry_point, char* stack,
                         thread_entry_point bootstrap)
{
    _tid = tid;
    _entry_point = entry_point;
    _state = READY;
    _explicitly_blocked = false;
    _run_quantums = 0;
    _sleeping_quantums = 0;
    saved_errno = 0;
    _awaiting_start = stack != nullptr;
    if (!_awaiting_start) return;

    if (getcontext(&_initial) == -1)
        system_error("could not create a worker context\n");
    _initial.uc_stack.ss_sp = stack;
    _initial.uc_stack.ss_size = PRIVATE_STACK_BYTES;
    _initial.uc_stack.ss_flags = 0;
    _initial.uc_link = nullptr;
    makecontext(&_initial, bootstrap, 0);
}

[[noreturn]] void uThread::activate()
{
    if (_awaiting_start) {
        _awaiting_start = false;
        setcontext(&_initial);
        system_error("could not enter the worker context\n");
    }
    siglongjmp(_env, 1);
}

int uThread::get_tid() const
{
    return _tid;
}

ThreadState uThread::get_state() const
{
    return _state;
}

void uThread::set_state(ThreadState new_state)
{
    _state = new_state;
}

int uThread::get_run_quantums() const
{
    return _run_quantums;
}

void uThread::increment_run_quantums()
{
    if (_run_quantums < INT_MAX) ++_run_quantums;
}

void uThread::explicit_block()
{
    _explicitly_blocked = true;
}

bool uThread::explicitly_blocked() const
{
    return _explicitly_blocked;
}

void uThread::resume()
{
    _explicitly_blocked = false;
}

bool uThread::is_sleeping() const
{
    return _sleeping_quantums > 0;
}

void uThread::set_sleeping(int quantums)
{
    _sleeping_quantums = quantums;
}

void uThread::decrease_sleep()
{
    if (_sleeping_quantums > 0)
    {
        _sleeping_quantums--;
    }
}

sigjmp_buf& uThread::get_env()
{
    return _env;
}
