#pragma once

#include "uthreads.h"
#include <setjmp.h>
#include <ucontext.h>

enum ThreadState { RUNNING, READY, BLOCKED };

// The submission used 100,000 bytes to accommodate Linux signal frames.
constexpr unsigned PRIVATE_STACK_BYTES = 100000;

class uThread {
public:
    void initialize(int tid, thread_entry_point entry_point, char* stack,
                    thread_entry_point bootstrap);
    void release() { _tid = -1; }
    bool in_use() const { return _tid >= 0; }
    thread_entry_point entry_point() const { return _entry_point; }
    int get_tid() const;
    void set_state(ThreadState state);
    ThreadState get_state() const;
    sigjmp_buf& get_env();
    [[noreturn]] void activate();
    int get_run_quantums() const;
    void increment_run_quantums();
    bool is_sleeping() const;
    void set_sleeping(int quantums);
    void decrease_sleep();
    void explicit_block();
    void resume();
    bool explicitly_blocked() const;
    int saved_errno = 0;

private:
    int _tid = -1;
    ThreadState _state = READY;
    bool _explicitly_blocked = false;
    int _run_quantums = 0;
    int _sleeping_quantums = 0;
    thread_entry_point _entry_point = nullptr;
    bool _awaiting_start = false;
    ucontext_t _initial{};
    sigjmp_buf _env;
};
