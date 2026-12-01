#ifndef UTILS_H
#define UTILS_H

#include <cstdlib>
#include <iostream>
#include <new>
#include <utility>

#define SYSTEM_ERROR_EXIT(msg) \
    do { std::cerr << "system error: " << msg << '\n'; std::exit(1); } while (false)

template <typename T, typename... Args>
T* safe_new(Args&&... args)
{
    try {
        return new T(std::forward<Args>(args)...);
    } catch (const std::bad_alloc&) {
        SYSTEM_ERROR_EXIT("memory allocation failed");
    }
}

#endif
