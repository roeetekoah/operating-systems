add_executable(memory_latency memory_latency.cpp)
target_compile_features(memory_latency PRIVATE cxx_std_11)

if(BUILD_TESTING)
  add_test(NAME latency_sweep COMMAND memory_latency 400 2 10000)
  set_tests_properties(latency_sweep PROPERTIES
    PASS_REGULAR_EXPRESSION "400,[-0-9.]+,[-0-9.]+" TIMEOUT 5)
  add_test(NAME latency_reject_nan COMMAND memory_latency 400 nan 10000)
  set_tests_properties(latency_reject_nan PROPERTIES WILL_FAIL TRUE TIMEOUT 5)
endif()
