#include "scheduler.h"
#include "errors.h"
#include "timer_signal.h"

#include <cerrno>
#include <climits>
#include <cstdlib>

ThreadScheduler ThreadScheduler::_instance;
alignas(16) char ThreadScheduler::_stacks[MAX_THREAD_NUM - 1][PRIVATE_STACK_BYTES];

ThreadScheduler& ThreadScheduler::instance()
{
    return _instance;
}

bool ThreadScheduler::exists(int tid) const
{
    return tid >= 0 && tid < MAX_THREAD_NUM && _threads[tid].in_use();
}

void ThreadScheduler::remove_from_queue(int tid)
{
    for (int i = 0; i < _ready_count; ++i) {
        if (_ready_queue[i] != tid) continue;
        for (int j = i + 1; j < _ready_count; ++j)
            _ready_queue[j - 1] = _ready_queue[j];
        --_ready_count;
        return;
    }
}

void ThreadScheduler::ready_thread(int tid)
{
    _threads[tid].set_state(READY);
    _ready_queue[_ready_count++] = tid;
}

int ThreadScheduler::init(int quantum_usecs)
{
    if (_running) return library_error("library already initialized\n");
    if (quantum_usecs <= 0) return library_error("quantum length must be positive\n");

    _total_quantums = 1;
    _running = &_threads[0];
    _running->initialize(0, nullptr, nullptr, nullptr);
    _running->set_state(RUNNING);
    _running->increment_run_quantums();
    _timer.it_value.tv_sec = quantum_usecs / 1000000;
    _timer.it_value.tv_usec = quantum_usecs % 1000000;
    setup_quantum_timer();
    return 0;
}

void ThreadScheduler::setup_quantum_timer()
{
    struct sigaction sa{};
    sa.sa_handler = quantum_timer_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    if (sigaction(SIGVTALRM, &sa, nullptr) < 0)
        system_error("could not install the timer handler\n");
    arm_timer();
}

void ThreadScheduler::arm_timer() const
{
    if (setitimer(ITIMER_VIRTUAL, &_timer, nullptr) < 0)
        system_error("could not start the virtual timer\n");
}

void ThreadScheduler::discard_old_tick() const
{
    // A tick can expire while a voluntary switch holds the scheduler mask.
    // Disarm first so a pending tick cannot shorten the next thread's slice.
    const itimerval stopped{};
    if (setitimer(ITIMER_VIRTUAL, &stopped, nullptr) < 0)
        system_error("could not stop the virtual timer\n");
    const timespec no_wait{};
    const sigset_t signals = timer_signal_set();
    while (sigtimedwait(&signals, nullptr, &no_wait) < 0) {
        if (errno == EAGAIN) break;
        if (errno != EINTR) system_error("could not drain a timer signal\n");
    }
}

int ThreadScheduler::spawn(thread_entry_point entry_point)
{
    if (!_running) return library_error("library has not been initialized\n");
    if (!entry_point) return library_error("null thread entry point\n");
    int tid = 1;
    while (tid < MAX_THREAD_NUM && exists(tid)) ++tid;
    if (tid == MAX_THREAD_NUM) return library_error("maximum number of threads reached\n");
    _threads[tid].initialize(tid, entry_point, _stacks[tid - 1], start_thread);
    ready_thread(tid);
    return tid;
}

[[noreturn]] void ThreadScheduler::start_thread()
{
    const sigset_t signals = timer_signal_set();
    if (sigprocmask(SIG_UNBLOCK, &signals, nullptr) < 0)
        system_error("could not enable preemption on the new stack\n");
    auto& scheduler = instance();
    scheduler._running->entry_point()();
    uthread_terminate(uthread_get_tid());
    system_error("a terminated thread returned\n");
}

int ThreadScheduler::terminate(int tid)
{
    if (!exists(tid)) return library_error("unknown thread ID in terminate\n");
    if (tid == 0) std::exit(0);

    remove_from_queue(tid);
    _threads[tid].release();
    if (&_threads[tid] == _running) {
        sleep_step();
        schedule_next(false);
        system_error("a terminated thread resumed\n");
    }
    return 0;
}

int ThreadScheduler::block(int tid)
{
    if (!exists(tid) || tid == 0) return library_error("invalid thread ID in block\n");
    uThread& thread = _threads[tid];
    thread.explicit_block();
    if (thread.get_state() == BLOCKED) return 0;

    remove_from_queue(tid);
    thread.set_state(BLOCKED);
    if (&thread == _running) {
        sleep_step();
        schedule_next(true);
    }
    return 0;
}

int ThreadScheduler::resume(int tid)
{
    if (!exists(tid)) return library_error("unknown thread ID in resume\n");
    uThread& thread = _threads[tid];
    thread.resume();
    if (thread.get_state() == BLOCKED && !thread.is_sleeping())
        ready_thread(tid);
    return 0;
}

int ThreadScheduler::sleep(int num_quantums)
{
    if (!_running || _running->get_tid() == 0)
        return library_error("only a worker may sleep\n");
    if (num_quantums <= 0) return library_error("sleep duration must be positive\n");
    sleep_step();  // Count this boundary for previous sleepers only.
    _running->set_sleeping(num_quantums);
    _running->set_state(BLOCKED);
    schedule_next(true);
    return 0;
}

int ThreadScheduler::get_tid() const
{
    return _running ? _running->get_tid() : library_error("library has not been initialized\n");
}

int ThreadScheduler::get_total_quantums() const
{
    return _total_quantums;
}

int ThreadScheduler::get_quantums(int tid) const
{
    if (!exists(tid)) return library_error("unknown thread ID in get_quantums\n");
    return _threads[tid].get_run_quantums();
}

void ThreadScheduler::quantum_timer_handler(int)
{
    const int interrupted_errno = errno;
    auto& scheduler = instance();
    scheduler.sleep_step();
    scheduler.ready_thread(scheduler._running->get_tid());
    scheduler.schedule_next(true);
    errno = interrupted_errno;
}

void ThreadScheduler::schedule_next(bool save_current)
{
    // Each saved frame resumes with the timer masked. Its caller restores the
    // application mask or returns through the kernel's interrupted signal frame.
    _running->saved_errno = errno;
    if (save_current) {
        if (sigsetjmp(_running->get_env(), 1) != 0) return;
    }

    if (_ready_count == 0) system_error("no runnable thread\n");
    const int next_tid = _ready_queue[0];
    remove_from_queue(next_tid);
    _running = &_threads[next_tid];
    _running->set_state(RUNNING);
    _running->increment_run_quantums();
    if (_total_quantums < INT_MAX) ++_total_quantums;

    discard_old_tick();
    arm_timer();
    errno = _running->saved_errno;
    _running->activate();
}

void ThreadScheduler::sleep_step()
{
    for (uThread& thread : _threads) {
        if (!thread.in_use() || !thread.is_sleeping()) continue;
        thread.decrease_sleep();
        if (!thread.is_sleeping() && !thread.explicitly_blocked())
            ready_thread(thread.get_tid());
    }
}
