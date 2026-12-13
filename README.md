# Vehicle Telemetry Engine

A C++ engine scaffold for high-throughput vehicle telemetry routing, fault
prioritization, event logging, and threshold analysis.

## Build and run

Requires CMake 3.16 or newer and a C++17 compiler.

```powershell
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
.\build\Debug\vte_engine.exe
```

For single-configuration generators, the executable is at
`build/vte_engine.exe`.

## Ring-buffer benchmark

The ring-buffer benchmark processes 500,000 telemetry samples and compares the
fixed-capacity ring buffer with a mutex-protected `std::deque` sliding window.
It reports total execution time, throughput, p99 operation latency, runtime
heap allocations, and improvement ratios.

Build the benchmark target:

```powershell
cmake --build build --target telemetry_ring_buffer_benchmark
```

Run it with a multi-configuration generator:

```powershell
.\build\Debug\telemetry_ring_buffer_benchmark.exe
```

For a single-configuration generator:

```powershell
.\build\telemetry_ring_buffer_benchmark.exe
```

On macOS or Linux, use the corresponding executable path:

```bash
./build/telemetry_ring_buffer_benchmark
```

The benchmark is a single-threaded performance and allocation comparison. It
does not by itself validate concurrent producer/consumer correctness.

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
.\build\Debug\vte_engine.exe .\data\road\ambient\ambient_dyno_reverse.log
```

The reader reports the number of CAN frames and skips ROAD's `FFF` placeholder
records, which represent removed or anonymized messages rather than CAN
frames. It reports malformed input and file errors. This only reads raw logs;
decoded CSV signals and telemetry pipeline processing are not implemented yet.
