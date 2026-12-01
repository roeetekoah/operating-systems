cmake_minimum_required(VERSION 3.16)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(virtual_memory LANGUAGES CXX)
    include(CTest)
endif()

add_library(vm_geometry INTERFACE)
target_compile_features(vm_geometry INTERFACE cxx_std_17)
target_include_directories(vm_geometry INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/simulator")

# A client may supply its own implementation of the physical-memory API.
add_library(virtual_memory STATIC VirtualMemory.cpp)
target_link_libraries(virtual_memory PUBLIC vm_geometry)
add_library(vm_simulator STATIC simulator/PhysicalMemory.cpp)
target_link_libraries(vm_simulator PUBLIC vm_geometry)

function(vm_executable target source offset physical virtual)
    add_executable(${target} ${source} VirtualMemory.cpp simulator/PhysicalMemory.cpp)
    target_link_libraries(${target} PRIVATE vm_geometry)
    target_compile_definitions(${target} PRIVATE VM_OFFSET_BITS=${offset}
        VM_PHYSICAL_BITS=${physical} VM_VIRTUAL_BITS=${virtual})
endfunction()

vm_executable(vm_demo demo.cpp 3 4 6)

if(BUILD_TESTING)
    function(vm_test name)
        add_test(NAME ${name} COMMAND ${ARGN})
        set_tests_properties(${name} PROPERTIES TIMEOUT 20)
    endfunction()

    add_executable(vm_checks_default tests/vm_checks.cpp)
    target_link_libraries(vm_checks_default PRIVATE virtual_memory vm_simulator)
    vm_test(vm_default vm_checks_default)
    vm_test(vm_demo_example vm_demo)

    function(vm_shape name offset physical virtual)
        vm_executable(vm_checks_${name} tests/vm_checks.cpp ${offset} ${physical} ${virtual})
        vm_test(vm_${name} vm_checks_${name})
    endfunction()

    vm_shape(binary 1 4 5)
    vm_shape(deep 2 5 12)
    vm_shape(partial_root 2 5 7)
    vm_shape(minimum_frames 2 4 8)
    vm_shape(single_level 3 4 6)
    vm_shape(surplus_frames 3 9 6)
    vm_shape(wide_addresses 4 9 63)

    vm_executable(vm_frame_policy tests/frame_policy.cpp 2 5 6)
    vm_test(vm_empty_table_reuse vm_frame_policy reuse)
    vm_test(vm_eviction_tie vm_frame_policy tie)
endif()
