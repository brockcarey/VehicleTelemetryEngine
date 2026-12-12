cmake_minimum_required(VERSION 3.16)

project(VehicleTelemetryEngine VERSION 0.1.0 LANGUAGES CXX)

add_executable(vte_engine
    src/main.cpp
    src/road/reader.cpp
    src/logging/telemetry_ring_buffer.cpp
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

    add_executable(telemetry_ring_buffer_test
        tests/unit/telemetry_ring_buffer_test.cpp
        src/logging/telemetry_ring_buffer.cpp
    )
    target_include_directories(telemetry_ring_buffer_test PRIVATE include)
    target_compile_features(telemetry_ring_buffer_test PRIVATE cxx_std_17)
    add_test(NAME telemetry_ring_buffer COMMAND telemetry_ring_buffer_test)
endif()
