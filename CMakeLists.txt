cmake_minimum_required(VERSION 3.16)
project(operating_systems_labs LANGUAGES CXX)

include(CTest)
add_subdirectory(threads)
add_subdirectory(mapreduce)
add_subdirectory(virtual-memory)
add_subdirectory(memory-latency)
