#pragma once

#include "uthread.h"
#include <signal.h>
#include <sys/time.h>

class ThreadScheduler {
public:
    static ThreadScheduler& instance();
    int init(int quantum_usecs);
    int spawn(thread_entry_point entry_point);
    int terminate(int tid);
    int block(int tid);
    int resume(int tid);
    int sleep(int num_quantums);
    int get_tid() const;
    int get_total_quantums() const;
    int get_quantums(int tid) const;

private:
    ThreadScheduler() = default;
    static ThreadScheduler _instance;
    static void quantum_timer_handler(int);
    [[noreturn]] static void start_thread();
    void setup_quantum_timer();
    void arm_timer() const;
    void discard_old_tick() const;
    void schedule_next(bool save_current);
    void sleep_step();
    void ready_thread(int tid);
    void remove_from_queue(int tid);
    bool exists(int tid) const;

    uThread _threads[MAX_THREAD_NUM];
    alignas(16) static char _stacks[MAX_THREAD_NUM - 1][PRIVATE_STACK_BYTES];
    int _ready_queue[MAX_THREAD_NUM]{};
    int _ready_count = 0;
    int _total_quantums = 0;
    uThread* _running = nullptr;
    itimerval _timer{};
};
