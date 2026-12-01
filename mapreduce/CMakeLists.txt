cmake_minimum_required(VERSION 3.16)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(mapreduce LANGUAGES CXX)
    include(CTest)
endif()

find_package(Threads REQUIRED)

add_library(MapReduceFramework STATIC
    src/Barrier.cpp src/Emit.cpp src/JobContext.cpp src/MapReduceFramework.cpp
    src/StageState.cpp src/ThreadContext.cpp src/WorkerLogic.cpp)
target_include_directories(MapReduceFramework PUBLIC include)
target_compile_features(MapReduceFramework PUBLIC cxx_std_11)
target_link_libraries(MapReduceFramework PUBLIC Threads::Threads)

add_executable(mapreduce_demo example/status_counts.cpp)
target_link_libraries(mapreduce_demo PRIVATE MapReduceFramework)

if(BUILD_TESTING)
    add_executable(mapreduce_tests tests/mapreduce_tests.cpp)
    target_link_libraries(mapreduce_tests PRIVATE MapReduceFramework)
    foreach(scenario IN ITEMS workload progress lifecycle)
        add_test(NAME mapreduce_${scenario} COMMAND mapreduce_tests ${scenario})
        set_tests_properties(mapreduce_${scenario} PROPERTIES TIMEOUT 30)
    endforeach()
endif()
