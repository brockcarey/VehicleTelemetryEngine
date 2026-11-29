cmake_minimum_required(VERSION 3.16)

project(VehicleTelemetryEngine VERSION 0.1.0 LANGUAGES CXX)

add_executable(vte_engine
    src/main.cpp
    src/road/reader.cpp
    src/faults/fault_dispatcher.cpp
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
    add_test(NAME engine_smoke COMMAND vte_engine)
    add_executable(road_reader_test tests/unit/road_reader_test.cpp src/road/reader.cpp)
    target_include_directories(road_reader_test PRIVATE include)
    target_compile_features(road_reader_test PRIVATE cxx_std_17)
    add_test(NAME road_reader COMMAND road_reader_test)

    # Fault dispatcher (Member 2)
    add_executable(test_fault_dispatcher
        tests/unit/test_fault_dispatcher.cpp
        src/faults/fault_dispatcher.cpp
    )
    target_include_directories(test_fault_dispatcher PRIVATE include)
    target_compile_features(test_fault_dispatcher PRIVATE cxx_std_17)
    add_test(NAME fault_dispatcher_unit COMMAND test_fault_dispatcher)
endif()

# Fault dispatcher benchmark (Member 2): run bench_fault_dispatcher [events]
add_executable(bench_fault_dispatcher
    benchmarks/bench_fault_dispatcher.cpp
    src/faults/fault_dispatcher.cpp
)
target_include_directories(bench_fault_dispatcher PRIVATE include)
target_compile_features(bench_fault_dispatcher PRIVATE cxx_std_17)
