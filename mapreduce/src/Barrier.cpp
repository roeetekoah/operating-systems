#include "Barrier.h"
#include <exception>
#include <system_error>

Barrier::Barrier(int workers)
{
    const int result = pthread_barrier_init(&gate, nullptr, workers);
    if (result) throw std::system_error(result, std::generic_category(), "thread barrier");
}

Barrier::~Barrier()
{
    pthread_barrier_destroy(&gate);
}

void Barrier::barrier()
{
    const int result = pthread_barrier_wait(&gate);
    if (result != 0 && result != PTHREAD_BARRIER_SERIAL_THREAD) std::terminate();
}
