#pragma once

#include <signal.h>

inline sigset_t timer_signal_set()
{
    sigset_t signals;
    sigemptyset(&signals);
    sigaddset(&signals, SIGVTALRM);
    return signals;
}
