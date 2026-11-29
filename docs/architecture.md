# Architecture

The engine is divided into four modules, with public interfaces under
`include/vte/` and implementations under the matching `src/` subdirectory.
Shared event types live in `include/vte/types.hpp`; `include/vte/pipeline.hpp`
defines the composition boundary used by the application entry point.

| Module | Planned structure | Responsibility |
| --- | --- | --- |
| `routing` | Hash map or prefix trie | Map standard and extended CAN IDs to message handlers |
| `faults` | Array-backed binary min/max heap | Dispatch high-priority diagnostic trouble codes first |
| `logging` | Fixed-size circular ring buffer | Record telemetry in bounded storage without steady-state allocation |
| `thresholds` | AVL tree | Maintain ordered sensor values and support range queries |

## Constraints from the proposal

- Target C++17 or newer.
- Preallocate buffers, node pools, and hash buckets before steady-state processing.
- Keep hot-path structures cache-friendly and avoid dynamic allocation during
  steady-state processing.
- Preserve clear interfaces between CAN ingestion and downstream modules.
- Evaluate against at least 500,000 telemetry events and compare each module
  with the baselines described in the project proposal.

The proposal leaves several implementation details open, including hash map
versus trie routing, heap priority direction, and concurrency guarantees.
The routing, fault dispatch, and logging headers remain contract-only, and
`TelemetryPipeline::Process` is not implemented. The entry point can read raw
ROAD captures but does not send their frames through the pipeline.

## Threshold engine

`ThresholdEngine` preallocates an AVL node pool at construction. Each insert
retains a sample, including exact duplicates; when full, it returns `Full`
without changing the tree. Non-finite values are rejected as `InvalidValue`.
Capacity is fixed for the lifetime of the engine, and insertions and queries
do not allocate after construction. The engine is not thread-safe.

`QueryRange` filters one signal by an inclusive, finite value range. It writes
samples in ascending value, then timestamp order to a caller-provided array.
`QueryResult` reports how many samples were written and how many matched; if
the array is too small, its status is `BufferTooSmall`. Passing `nullptr` with
zero capacity counts matches without writing them. Reversed or non-finite
bounds and a null nonempty output buffer are reported as errors.

Insertion takes O(log N); a range query takes O(log N + K), where K is the
number of matching samples, including matches beyond the output capacity.
