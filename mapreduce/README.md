# Shared-memory MapReduce

This C++11 library runs a client's map and reduce callbacks on a fixed group of threads. In the example, each input is an HTTP response status. Mapping assigns the status to a class such as 2xx, shuffling collects its records, and one reducer per class counts them.

## Run the example

From the collection root on Linux, run

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target mapreduce_demo mapreduce_tests
./build/mapreduce/mapreduce_demo 4
(cd build && ctest -R '^mapreduce_' --output-on-failure)
```

The built-in ten-response sample prints

```text
2xx 5
3xx 1
4xx 2
5xx 2
```

Pass a second argument to count a file of whitespace-separated status codes. The example sorts the results for display. The library leaves output in emission order, which can vary between runs. See [the example client](example/status_counts.cpp).

## Worker coordination and progress

1. The job creates every worker context and initializes map progress before launching any threads. Workers atomically claim input indices and call `map` once per input. Each worker sorts its own intermediate pairs by key.
2. All workers meet at a barrier. Worker zero selects the largest remaining key across the sorted buffers and gathers every equivalent pair into one group. Equivalence uses the key's comparison operator, so distinct objects can belong to the same group.
3. Worker zero resets the work index and publishes reduce progress. A second use of the barrier makes the completed groups available to all workers, which claim groups and execute `reduce` concurrently. A mutex protects the output vector during each `emit3` call.

A single atomic snapshot holds the stage, processed count, and total. Map counts completed input records. Shuffle counts intermediate pairs as they enter groups. Reduce counts the pairs in each group when its callback returns. For groups of sizes three and one, completing the larger group earns 75% even if that reducer emits nothing. Each stage supports up to 2³¹ − 1 pairs. An empty stage reports 100%.

## Client lifetime

Implement the callbacks in [MapReduceClient.h](include/MapReduceClient.h) and start the job with the functions in [MapReduceFramework.h](include/MapReduceFramework.h). Pass at least one worker. Keep the client, input and output vectors, and their referenced data valid while workers use them. Callbacks can execute concurrently and must synchronize any shared mutable client data. Use each callback's context only within that invocation. The client owns the key and value objects.

`getJobState` reads a consistent snapshot. `waitForJob` joins the workers and supports repeated or concurrent waits. `closeJobHandle` waits if necessary and releases the job. Call it once after other callers have finished using the handle. Read or sort the output after waiting or closing.

## Verification

The workload test checks every input and every intermediate record against an independent count using 1, 2, 8, and 16 workers. It also exercises empty input, callbacks that emit no intermediate pairs, and stage progress while work is in flight. The progress test holds four reducers inside their callbacks at once. A separate run holds unequal-sized groups before return to check pair-weighted progress with zero and multiple emissions. The lifecycle test starts two jobs from separate caller threads, closes one while the other is paused, and joins the same job from multiple callers.

The public edition passes all three MapReduce checks in a fresh Linux release build.

## A small timing comparison

To compare the same 300,000 responses with one and four workers, run these commands from the collection root. They time the whole process, including parsing and sorting the output.

```sh
awk 'BEGIN { for (i = 0; i < 50000; i++) print "200 200 204 304 404 503" }' > /tmp/mapreduce-statuses.txt
/usr/bin/time -f '%e s' ./build/mapreduce/mapreduce_demo 1 /tmp/mapreduce-statuses.txt
/usr/bin/time -f '%e s' ./build/mapreduce/mapreduce_demo 4 /tmp/mapreduce-statuses.txt
```

The earlier coursework edition, measured on an Intel Core i7-14700KF under Ubuntu 22.04.5 on WSL2, took a median of 29.6 ms with one worker and 34.8 ms with four. Each configuration had one warm-up and seven timed runs in alternating order. Both produced 150,000 responses in 2xx and 50,000 each in 3xx, 4xx, and 5xx. This workload has four reduced keys and little work per callback.

## Origin

The job and worker contexts, local sorting and shuffle, emit functions, packed progress state, and job lifecycle descend from the submitted implementation for Hebrew University's Operating Systems course. This edition fixes startup ordering, allows overlapping reducers, and accounts for completed pairs. This edition provides declarations for the course interface and uses a POSIX thread barrier for the transitions between map, shuffle and reduce. The HTTP example, focused tests, and CMake setup were added for this edition.
