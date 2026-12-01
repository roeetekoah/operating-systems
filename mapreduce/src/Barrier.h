#pragma once

#include <pthread.h>

class Barrier {
public:
    explicit Barrier(int workers);
    ~Barrier();
    Barrier(const Barrier&) = delete;
    Barrier& operator=(const Barrier&) = delete;
    void barrier();

private:
    pthread_barrier_t gate;
};
