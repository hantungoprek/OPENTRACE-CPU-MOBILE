cmake_minimum_required(VERSION 3.20)

project(opentrace_cpu_native VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(OPENTRACE_BUILD_TESTS "Build native C++ unit tests" ON)

add_library(opentrace_engine STATIC
  src/engine/benchmark_engine.cpp
  src/engine/cancellation_token.cpp
  src/engine/engine_info.cpp
  src/engine/scheduler.cpp
  src/engine/types.cpp
  src/threading/worker_manager.cpp
  src/timing/monotonic_timer.cpp
  src/workloads/matrix_workload.cpp
  src/workloads/sha256_workload.cpp
  src/workloads/sieve_workload.cpp
)

target_include_directories(opentrace_engine
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(opentrace_engine PUBLIC cxx_std_20)
set_target_properties(opentrace_engine PROPERTIES POSITION_INDEPENDENT_CODE ON)

if(MSVC)
  target_compile_options(opentrace_engine PRIVATE /W4)
else()
  target_compile_options(opentrace_engine PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_library(opentrace_ffi SHARED
  src/ffi/opentrace_c_api.cpp
)

target_link_libraries(opentrace_ffi PRIVATE opentrace_engine)
target_include_directories(opentrace_ffi
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_compile_definitions(opentrace_ffi PRIVATE OPENTRACE_FFI_EXPORTS)
target_compile_features(opentrace_ffi PUBLIC cxx_std_20)

if(OPENTRACE_BUILD_TESTS)
  enable_testing()

  add_executable(opentrace_native_tests
    tests/test_foundation.cpp
  )
  target_link_libraries(opentrace_native_tests PRIVATE opentrace_engine)
  add_test(NAME foundation_tests COMMAND opentrace_native_tests)

  add_executable(opentrace_engine_foundation_tests
    tests/test_engine_foundation.cpp
  )
  target_link_libraries(opentrace_engine_foundation_tests PRIVATE opentrace_engine)
  add_test(NAME engine_foundation_tests COMMAND opentrace_engine_foundation_tests)

  add_executable(opentrace_workload_tests
    tests/test_workloads.cpp
  )
  target_link_libraries(opentrace_workload_tests PRIVATE opentrace_engine)
  add_test(NAME workload_tests COMMAND opentrace_workload_tests)

  add_executable(opentrace_scheduler_tests
    tests/test_scheduler.cpp
  )
  target_link_libraries(opentrace_scheduler_tests PRIVATE opentrace_engine)
  add_test(NAME scheduler_tests COMMAND opentrace_scheduler_tests)

  add_executable(opentrace_c_api_tests
    tests/test_c_api.cpp
  )
  target_link_libraries(opentrace_c_api_tests PRIVATE opentrace_ffi)
  add_test(NAME c_api_tests COMMAND opentrace_c_api_tests)
endif()
