# Vehicle Telemetry Engine

A C++ engine scaffold for high-throughput vehicle telemetry routing, fault
prioritization, event logging, and threshold analysis.

## Quick Start

Build the entire project and run the comprehensive benchmark (all four implementations with ROAD dataset):

**On Windows (with MinGW):**
```powershell
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build --config Release
.\build\comprehensive_benchmark.exe
```

**On Windows (with Visual Studio):**
```powershell
cmake -S . -B build -G "Visual Studio 17 2022"
cmake --build build --config Release
.\build\Release\comprehensive_benchmark.exe
```

**On macOS or Linux:**
```bash
cmake -S . -B build
cmake --build build --config Release
./build/comprehensive_benchmark
```

This single executable tests all four core modules:
- **Message Router** (Hash/Trie) — CAN frame routing by arbitration ID
- **Fault Dispatcher** (Min-Heap) — Priority-based fault processing
- **Ring Buffer** (Logging) — Fixed-capacity circular buffer for telemetry
- **Threshold Engine** (AVL Tree) — Insert and range query performance

Each module is benchmarked using the ROAD dataset (192,019 real CAN frames).

## Build and test

Requires CMake 3.16 or newer and a C++17 compiler (GCC, Clang, or MSVC).

**Windows (MinGW):**
```powershell
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

**Windows (Visual Studio):**
```powershell
cmake -S . -B build -G "Visual Studio 17 2022"
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

Run the main pipeline engine with a ROAD dataset:

```powershell
.\build\vte_engine.exe .\data\road\attacks\accelerator_attack_drive_1.log
```

## Available benchmarks

### Comprehensive benchmark (all four implementations)

```powershell
.\build\comprehensive_benchmark.exe
```

Benchmarks all modules together with real ROAD automotive data, printing timing results and statistics for each implementation.

### Individual benchmarks

```powershell
.\build\bench_threshold_engine.exe
.\build\bench_fault_dispatcher.exe
.\build\message_router_benchmark.exe
.\build\telemetry_ring_buffer_benchmark.exe
```

The ring-buffer benchmark processes 500,000 telemetry samples and compares the
fixed-capacity ring buffer with a mutex-protected `std::deque` sliding window.
It reports total execution time, throughput, p99 operation latency, runtime
heap allocations, and improvement ratios.

Build a specific benchmark target:

```powershell
cmake --build build --target telemetry_ring_buffer_benchmark
```

## Project layout

- `include/vte/` — public interfaces, grouped by engine module
- `src/` — implementations and application entry point
- `tests/` — unit and integration tests
- `benchmarks/` — performance benchmarks
- `data/` — local datasets; generated or recorded data is not committed
- `docs/architecture.md` — module responsibilities and design constraints

The threshold module implements a preallocated AVL tree; the remaining module
headers are initial API contracts. The entry point wires the modules, but the
telemetry pipeline is not yet implemented.

## Dataset setup

The full [ROAD CAN dataset](https://zenodo.org/records/10462796) is not
committed to Git because of its size. Each team member who needs it should
download `road.zip` from that page and extract it into `data/`, producing
`data/road/`. The archive can optionally be kept at `data/road.zip`; both
paths are ignored by Git.

The dataset providers request that users cite their paper; see the dataset
page or `data/road/readme.md` for citation details.

To stream a raw ROAD capture from the repository root, pass its path to the
built executable (adjust the executable path for your CMake generator):

```powershell
.\build\vte_engine.exe .\data\road\ambient\ambient_dyno_reverse.log
```

The reader reports the number of CAN frames and skips ROAD's `FFF` placeholder
records, which represent removed or anonymized messages rather than CAN
frames. It reports malformed input and file errors. This only reads raw logs;
decoded CSV signals and telemetry pipeline processing are not implemented yet.
