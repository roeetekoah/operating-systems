#include "uthreads.h"

#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <sys/wait.h>
#include <unistd.h>

#define CHECK(condition) do { if (!(condition)) { \
    constexpr char message[] = "failed: " #condition "\n"; \
    (void)!write(STDERR_FILENO, message, sizeof(message) - 1); _exit(1); \
} } while (false)

namespace {
constexpr int manual_quantum = 10000000;

void tick()
{
    CHECK(raise(SIGVTALRM) == 0);
}

volatile sig_atomic_t visits = 0;
int exit_pipe = -1;
char exiting_thread = '?';

void self_terminating()
{
    const int tid = uthread_get_tid();
    CHECK(tid == 1 && uthread_get_quantums(tid) == 1);
    ++visits;
    uthread_terminate(tid);
    _exit(1);
}

void returns_normally()
{
    ++visits;
}

void blocks_self()
{
    const int tid = uthread_get_tid();
    CHECK(uthread_sleep(0) == -1);
    CHECK(uthread_sleep(-1) == -1);
    ++visits;
    CHECK(uthread_block(tid) == 0);
    ++visits;
}

void lifecycle()
{
    CHECK(uthread_init(0) == -1 && uthread_init(-100) == -1);
    CHECK(uthread_init(manual_quantum) == 0 && uthread_init(1) == -1);
    CHECK(uthread_get_total_quantums() == 1 && uthread_get_quantums(0) == 1);
    CHECK(uthread_get_tid() == 0 && uthread_sleep(1) == -1);
    CHECK(uthread_block(0) == -1 && uthread_resume(0) == 0);
    CHECK(uthread_spawn(nullptr) == -1);
    for (int i = 0; i < 3 * MAX_THREAD_NUM; ++i) {
        CHECK(uthread_spawn(self_terminating) == 1 && uthread_get_quantums(1) == 0);
        tick();
        CHECK(visits == i + 1 && uthread_get_total_quantums() == 3 + 2 * i);
    }
    CHECK(uthread_get_quantums(1) == -1 && uthread_terminate(1) == -1);
    CHECK(uthread_block(-1) == -1 && uthread_resume(MAX_THREAD_NUM) == -1);
    visits = 0;
    CHECK(uthread_spawn(blocks_self) == 1);
    tick();
    CHECK(visits == 1);
    tick();
    CHECK(visits == 1 && uthread_resume(1) == 0 && uthread_resume(1) == 0);
    tick();
    CHECK(visits == 2 && uthread_get_quantums(1) == -1);
    CHECK(uthread_spawn(returns_normally) == 1);
    tick();
    CHECK(visits == 3 && uthread_get_quantums(1) == -1);
}

volatile sig_atomic_t order[MAX_THREAD_NUM];

void record_id()
{
    order[visits++] = uthread_get_tid();
}

void capacity()
{
    CHECK(uthread_init(manual_quantum) == 0);
    for (int tid = 1; tid < MAX_THREAD_NUM; ++tid)
        CHECK(uthread_spawn(record_id) == tid);
    CHECK(uthread_spawn(record_id) == -1);
    CHECK(uthread_block(2) == 0 && uthread_block(2) == 0);
    CHECK(uthread_terminate(2) == 0 && uthread_spawn(record_id) == 2);
    CHECK(uthread_terminate(1) == 0 && uthread_spawn(record_id) == 1);
    tick();
    CHECK(visits == MAX_THREAD_NUM - 1);
    for (int i = 0; i < MAX_THREAD_NUM - 3; ++i)
        CHECK(order[i] == i + 3);
    CHECK(order[MAX_THREAD_NUM - 3] == 2 && order[MAX_THREAD_NUM - 2] == 1);
}

volatile sig_atomic_t slept_at = 0;
volatile sig_atomic_t awoke_at = 0;

void sleeper()
{
    slept_at = uthread_get_total_quantums();
    CHECK(uthread_sleep(2) == 0);
    awoke_at = uthread_get_total_quantums();
}

void sleep_block()
{
    CHECK(uthread_init(manual_quantum) == 0 && uthread_spawn(sleeper) == 1);
    tick();
    CHECK(slept_at == 2 && uthread_get_total_quantums() == 3);
    CHECK(uthread_block(1) == 0 && uthread_resume(1) == 0);
    tick();
    CHECK(awoke_at == 0 && uthread_get_total_quantums() == 4);
    tick();
    CHECK(awoke_at == slept_at + 3 && uthread_get_total_quantums() == 6);
    awoke_at = 0;
    CHECK(uthread_spawn(sleeper) == 1);
    tick();
    CHECK(uthread_block(1) == 0);
    for (int i = 0; i < 6; ++i) tick();
    CHECK(awoke_at == 0 && uthread_get_quantums(1) == 1);
    CHECK(uthread_resume(1) == 0);
    tick();
    CHECK(awoke_at > slept_at + 3);
}

volatile sig_atomic_t active[2]{};
volatile sig_atomic_t stop_workers = 0;
volatile sig_atomic_t finished[2]{};

void cpu_bound()
{
    const int index = uthread_get_tid() - 1;
    CHECK(index == 0 || index == 1);
    sigset_t mask;
    CHECK(sigprocmask(SIG_SETMASK, nullptr, &mask) == 0);
    CHECK(sigismember(&mask, SIGUSR1) && !sigismember(&mask, SIGVTALRM));
    errno = 80 + index;
    while (!stop_workers) {
        active[index] = 1;
        CHECK(errno == 80 + index);
    }
    finished[index] = 1;
}

void preemption()
{
    sigset_t unrelated;
    sigemptyset(&unrelated);
    sigaddset(&unrelated, SIGUSR1);
    CHECK(sigprocmask(SIG_BLOCK, &unrelated, nullptr) == 0);
    CHECK(uthread_init(1000) == 0);
    CHECK(uthread_spawn(cpu_bound) == 1 && uthread_spawn(cpu_bound) == 2);
    CHECK(sigprocmask(SIG_UNBLOCK, &unrelated, nullptr) == 0);
    errno = 98;
    // Neither worker yields or makes a library call in its busy loop.
    while (!active[0] || !active[1] ||
           uthread_get_quantums(1) < 12 || uthread_get_quantums(2) < 12) {
        for (volatile unsigned spin = 0; spin < 50000; ++spin) {}
        CHECK(errno == 98);
    }
    stop_workers = 1;
    while (!finished[0] || !finished[1]) {}
    CHECK(uthread_get_quantums(0) >= 12);
}

void exit_observer()
{
    if (write(exit_pipe, &exiting_thread, 1) != 1) _exit(1);
}

void stop_process()
{
    exiting_thread = static_cast<char>('0' + uthread_get_tid());
    uthread_terminate(0);
    _exit(1);
}

void termination(bool from_worker)
{
    int channel[2];
    CHECK(pipe(channel) == 0);
    const pid_t child = fork();
    CHECK(child >= 0);
    if (child == 0) {
        close(channel[0]);
        exit_pipe = channel[1];
        CHECK(uthread_init(manual_quantum) == 0);
        CHECK(std::atexit(exit_observer) == 0);
        if (from_worker) {
            CHECK(uthread_spawn(stop_process) == 1);
            tick();
            _exit(1);
        }
        stop_process();
    }
    close(channel[1]);
    int status;
    CHECK(waitpid(child, &status, 0) == child);
    CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
    char witness;
    CHECK(read(channel[0], &witness, 1) == 1);
    CHECK(witness == (from_worker ? '1' : '0'));
    close(channel[0]);
}
}

int main(int argc, char** argv)
{
    CHECK(argc == 2);
    if (std::strcmp(argv[1], "lifecycle") == 0) lifecycle();
    else if (std::strcmp(argv[1], "capacity") == 0) capacity();
    else if (std::strcmp(argv[1], "sleep-block") == 0) sleep_block();
    else if (std::strcmp(argv[1], "preemption") == 0) preemption();
    else if (std::strcmp(argv[1], "terminate-main") == 0) termination(false);
    else if (std::strcmp(argv[1], "terminate-worker") == 0) termination(true);
    else _exit(1);
}
