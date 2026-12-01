# Preemptive user-level threads

This C++ library schedules up to 100 user threads on one Linux kernel thread. Each worker has its own stack and saved register context. A virtual CPU timer interrupts the running thread, allowing another CPU-bound worker to run even when the first one never calls the library.

## Build and run

Run these commands from the collection root on x86-64 Linux with glibc, a C++17 compiler and CMake.

```sh
cmake -S threads -B build/threads -DCMAKE_BUILD_TYPE=Release
cmake --build build/threads
(cd build/threads && ctest --output-on-failure)
```

Clients include `uthreads.h` and link `uthreads`. Main starts in quantum 1 with thread ID 0. A successful `uthread_spawn(fn)` returns the smallest available positive ID and queues the worker. Returning from `fn` terminates the worker. Calling `uthread_terminate(0)` from any thread exits the entire process with status 0.

## Scheduling and storage

The FIFO queue contains ready threads. Timer expiry moves the running thread to the back. A worker can also end its current quantum by sleeping, blocking itself, or terminating. Each dispatch starts a fresh virtual timer and updates the process and per-thread counts. With the API's integer return type, both counters saturate at `INT_MAX`.

Sleep duration and an explicit block are independent. For example, if a worker sleeps for two quantums during quantum 2, quantums 3 and 4 must elapse. It can run in quantum 5 if its place in the queue permits. An explicit block holds it after its sleep expires until someone calls `uthread_resume`. An early resume clears only that explicit block.

All scheduler operations mask `SIGVTALRM` while inspecting or changing scheduling state. The timer path uses fixed-capacity storage and performs no allocation, deallocation or formatted I/O. Termination releases the slot for reuse. A self-terminating thread switches to a different stack before another worker can acquire the old slot. The pool reserves 99 worker stacks for the process lifetime. Each has the submitted implementation's 100,000 bytes, which accommodates application calls and Linux signal frames. The original course header specifies 4,096 bytes.

## Platform and client limits

The bootstrap uses Linux/glibc’s context API to start each worker on a dedicated stack. Subsequent switches save and restore the register context and signal mask with `sigsetjmp` and `siglongjmp`. Only the dispatch translation unit opts out of glibc’s same-stack fortified jump check. The tests run on x86-64 Ubuntu under WSL.

Use one kernel thread and reserve `SIGVTALRM` and `ITIMER_VIRTUAL` for the library. Each new worker inherits its creator's other blocked signals. Linux charges this timer against user CPU time. A blocking system call can stall every worker. Preemption can also interrupt a library call with internal state or locks held. Keep worker code CPU-bound or async-signal-safe, or mask the timer around short calls requiring uninterrupted execution. Each worker's `errno` is preserved across switches. Other native thread-local state is shared.

## What the checks exercise

The real-preemption check runs two busy workers that never yield. Both must receive at least twelve quantums while main continues to run. The other checks drive explicit quantum boundaries to verify FIFO order at capacity, validation errors, 300 rounds of self-termination and ID reuse, normal worker return, both sleep/block orderings, and process termination from main and from a worker. The termination checks observe exit status and an exit-handler message in a separate process. Each test has a ten-second wall-clock limit. [Acceptance checks](tests/checks.cpp)

## Provenance

The scheduler, thread bookkeeping, and public wrappers derive from the submitted implementation. The original Hebrew University assignment provided an interface and a platform-specific bootstrap helper. This public edition declares the API independently, starts workers with `makecontext` and `setcontext`, and preserves the round-robin scheduler. It revises timer masking and rearming, worker startup and return, storage and reclamation, and independent sleep/block state. The CMake build and acceptance checks were added for this edition.
