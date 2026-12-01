cmake_minimum_required(VERSION 3.16)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(user_threads LANGUAGES CXX)
    include(CTest)
endif()

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux" OR NOT CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64)$")
    message(FATAL_ERROR "uthreads requires x86-64 Linux with glibc")
endif()

add_library(uthreads STATIC scheduler.cpp uthread.cpp uthreads.cpp)
target_compile_features(uthreads PUBLIC cxx_std_17)
target_include_directories(uthreads PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
# glibc's fortified longjmp rejects jumps between independent stacks.
# Apply the exemption only to the translation unit that dispatches contexts.
set_source_files_properties(uthread.cpp PROPERTIES COMPILE_OPTIONS "-U_FORTIFY_SOURCE")

if(BUILD_TESTING)
    add_executable(uthreads_checks tests/checks.cpp)
    target_link_libraries(uthreads_checks PRIVATE uthreads)
    foreach(scenario IN ITEMS lifecycle capacity sleep-block preemption terminate-main terminate-worker)
        add_test(NAME threads.${scenario} COMMAND uthreads_checks ${scenario})
        set_tests_properties(threads.${scenario} PROPERTIES TIMEOUT 10)
    endforeach()
endif()
