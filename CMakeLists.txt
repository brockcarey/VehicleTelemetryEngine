cmake_minimum_required(VERSION 3.16)

project(VehicleTelemetryEngine VERSION 0.1.0 LANGUAGES CXX)

add_executable(vte_engine
    src/main.cpp
    src/pipeline.cpp
    src/road/reader.cpp
    src/logging/telemetry_ring_buffer.cpp
    src/faults/fault_dispatcher.cpp
    src/thresholds/threshold_engine.cpp
    src/routing/message_router.cpp
)

target_include_directories(vte_engine PRIVATE include)
target_compile_features(vte_engine PRIVATE cxx_std_17)

if(MSVC)
    target_compile_options(vte_engine PRIVATE /W4 /permissive-)
else()
    target_compile_options(vte_engine PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
if(BUILD_TESTING)
    add_test(NAME engine_smoke COMMAND vte_engine "../data/road/attacks/accelerator_attack_drive_1.log")
    add_executable(road_reader_test tests/unit/road_reader_test.cpp src/road/reader.cpp)
    target_include_directories(road_reader_test PRIVATE include)
    target_compile_features(road_reader_test PRIVATE cxx_std_17)
    add_test(NAME road_reader COMMAND road_reader_test)

    add_executable(telemetry_ring_buffer_test
        tests/unit/telemetry_ring_buffer_test.cpp
        src/logging/telemetry_ring_buffer.cpp
    )
    target_include_directories(telemetry_ring_buffer_test PRIVATE include)
    target_compile_features(telemetry_ring_buffer_test PRIVATE cxx_std_17)
    add_test(NAME telemetry_ring_buffer COMMAND telemetry_ring_buffer_test)
    add_executable(test_fault_dispatcher
        tests/unit/test_fault_dispatcher.cpp
        src/faults/fault_dispatcher.cpp
    )
    target_include_directories(test_fault_dispatcher PRIVATE include)
    target_compile_features(test_fault_dispatcher PRIVATE cxx_std_17)
    add_test(NAME fault_dispatcher_unit COMMAND test_fault_dispatcher)
    add_executable(threshold_engine_test
        tests/unit/threshold_engine_test.cpp
        src/thresholds/threshold_engine.cpp
    )
    target_include_directories(threshold_engine_test PRIVATE include)
    target_compile_features(threshold_engine_test PRIVATE cxx_std_17)
    add_test(NAME threshold_engine COMMAND threshold_engine_test)
    add_executable(message_router_test
        tests/unit/message_router_test.cpp
        src/routing/message_router.cpp
    )
    target_include_directories(message_router_test PRIVATE include)
    target_compile_features(message_router_test PRIVATE cxx_std_17)
    add_test(NAME message_router COMMAND message_router_test)
    add_executable(message_router_benchmark benchmarks/message_router_benchmark.cpp src/routing/message_router.cpp)
    target_include_directories(message_router_benchmark PRIVATE include)
    target_compile_features(message_router_benchmark PRIVATE cxx_std_17)

    add_executable(telemetry_ring_buffer_benchmark
        benchmarks/telemetry_ring_buffer_benchmark.cpp
        src/logging/telemetry_ring_buffer.cpp
    )
    target_include_directories(telemetry_ring_buffer_benchmark PRIVATE include)
    target_compile_features(telemetry_ring_buffer_benchmark PRIVATE cxx_std_17)
endif()

# Fault dispatcher benchmark (Member 2): run bench_fault_dispatcher
add_executable(bench_fault_dispatcher
    benchmarks/bench_fault_dispatcher.cpp
    src/faults/fault_dispatcher.cpp
)
target_include_directories(bench_fault_dispatcher PRIVATE include)
target_compile_features(bench_fault_dispatcher PRIVATE cxx_std_17)

# Threshold engine benchmark: run bench_threshold_engine
add_executable(bench_threshold_engine
    benchmarks/bench_threshold_engine.cpp
    src/thresholds/threshold_engine.cpp
    src/road/reader.cpp
)
target_include_directories(bench_threshold_engine PRIVATE include)
target_compile_features(bench_threshold_engine PRIVATE cxx_std_17)

# Comprehensive benchmark: all implementations with ROAD data
add_executable(comprehensive_benchmark
    benchmarks/comprehensive_benchmark.cpp
    src/thresholds/threshold_engine.cpp
    src/faults/fault_dispatcher.cpp
    src/routing/message_router.cpp
    src/road/reader.cpp
    src/logging/telemetry_ring_buffer.cpp
)
target_include_directories(comprehensive_benchmark PRIVATE include)
target_compile_features(comprehensive_benchmark PRIVATE cxx_std_17)
