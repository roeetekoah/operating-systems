# Memory access across the cache hierarchy

How much does access order matter as a working set grows? On the historical Intel Core i5-8500 run, the largest allocation (5.86 GB) cost about 70.4 ns per pseudorandom iteration and 0.62 ns per sequential iteration after subtracting each loop's baseline.

![Historical baseline-adjusted times for sequential and pseudorandom reads over 189 working sets](data/i5-8500.png)

In the original experiment, the course supplied the random-access routine and interfaces. My coursework added the sequential measurement, allocation-size sweep and comparison of the two traces. The runnable public benchmark uses freshly implemented sequential and xorshift-based pseudorandom loops. Each loop has a matching baseline for index generation and arithmetic. The difference estimates the extra time per loop iteration in this benchmark. Prefetching and overlapping memory operations affect that number.

The [189 historical observations](data/i5-8500.csv) come from the original console log, with both time columns preserved at their recorded precision. The dotted lines show the reported L1 data, L2 and L3 cache capacities. The run captured one pair of estimates per size on one machine.

## Run a small sweep

From the repository root, after building in Release mode:

```sh
./build/memory-latency/memory_latency 1048576 2 1000000
```

Arguments are the maximum allocation in bytes, the growth factor and the minimum iterations per size. Output columns are bytes, random ns and sequential ns. The public benchmark uses a monotonic clock, keeps the loop result visible to the compiler, validates numeric arguments and ensures each step advances. Its access generator differs from the historical experiment, so its output is a fresh comparison.

To redraw the historical chart with Python and Matplotlib, run `python3 memory-latency/plot.py`.
