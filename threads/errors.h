#pragma once

#include <unistd.h>
#include <cstddef>

// Scheduler diagnostics may run with another user thread suspended in stdio.
template <std::size_t N>
int library_error(const char (&message)[N])
{
    constexpr char prefix[] = "thread library error: ";
    (void)!write(STDERR_FILENO, prefix, sizeof(prefix) - 1);
    (void)!write(STDERR_FILENO, message, N - 1);
    return -1;
}

template <std::size_t N>
[[noreturn]] void system_error(const char (&message)[N])
{
    constexpr char prefix[] = "system error: ";
    (void)!write(STDERR_FILENO, prefix, sizeof(prefix) - 1);
    (void)!write(STDERR_FILENO, message, N - 1);
    _exit(1);
}
