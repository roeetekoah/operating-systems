# Operating Systems Labs

Three C++ implementations explore how a program shares a CPU, distributes work across threads, and maps a virtual address onto physical memory. A fourth lab measures how access order changes the cost of reading memory on a real machine.

| Lab | What to look for |
| --- | --- |
| [Preemptive threads](threads/README.md) | A timer interrupts a running thread. The scheduler saves its context and resumes the next runnable thread on its own stack. |
| [MapReduce](mapreduce/README.md) | Workers claim inputs, sort their intermediate records, and reduce groups of matching keys. The caller can follow job progress while the workers run. |
| [Virtual memory](virtual-memory/README.md) | Follow a virtual address through a multilevel page table, then see how the simulator makes room for a missing page and restores its contents. |
| [Memory-access study](memory-latency/README.md) | Compare sequential and pseudorandom reads across 189 working-set sizes in a recorded Intel Core i5-8500 experiment. |

## Build and run

Use x86-64 Linux with glibc, GCC or Clang with C++17 support, and CMake 3.16 or newer. The thread library uses platform-specific context switching.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
(cd build && ctest --output-on-failure)
```

For a quick demonstration, run `./build/virtual-memory/vm_demo` from the repository root. Each lab links its implementation, examples and checks.

## Origin

Developed from my Operating Systems coursework at the Hebrew University of Jerusalem. This edition includes subsequent fixes, examples and tests. Each module documents its origins. The public build includes its own declarations, thread bootstrap, synchronization wrapper, memory emulator and benchmark support. The memory study includes the original measurements.
