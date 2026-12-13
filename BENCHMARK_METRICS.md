# Comprehensive Benchmark Metrics Summary

## Vehicle Telemetry Engine - ROAD Dataset
**Dataset:** 192,019 real CAN frames from automotive telemetry  
**Executable:** `./build/comprehensive_benchmark.exe`

---

## 1. MESSAGE ROUTER (Custom Hash Map / Trie)

| Metric | Result | Baseline | Speedup |
|--------|--------|----------|---------|
| **Search latency** | 0.0172 µs/frame | 0.365 µs (linear) | **21.2x faster** |
| **Throughput** | 58.3M frames/sec | 2.74M | — |
| **Hash efficiency** | 4096 buckets, longest chain 2 | N/A | — |
| **Dispatch time** | 3.3 ms (192K frames) | 70.0 ms | — |

**Baseline:** `std::vector` linear search O(n)  
**Implementation:** Hash map with separate chaining + trie for prefix routes  
**Key Finding:** Hash-based routing provides O(1) average case lookup vs O(n) baseline

---

## 2. FAULT DISPATCHER (Array-Backed Min-Heap)

| Metric | Result | Baseline | Speedup |
|--------|--------|----------|---------|
| **Insertion time** | 0.0114 µs/fault | O(1) | comparable |
| **Extraction time** | 0.0359 µs/fault | O(n) | **23.2x faster** |
| **Pop under load** | 0.0186 ms (518 faults) | 0.431 ms | — |
| **Faults processed** | 518 | — | — |

**Baseline:** Unsorted queue with linear search for minimum  
**Implementation:** Array-backed min-heap with O(log n) operations  
**Key Finding:** Priority extraction O(log n) beats linear scan O(n) significantly

---

## 3. SLIDING LOGGER (Static Ring Buffer)

| Metric | Result | Baseline | Speedup |
|--------|--------|----------|---------|
| **Throughput** | 58.9M samples/sec | 0.197M | **299.2x** |
| **Allocation overhead** | 0 (preallocated) | 187,923 operations | **eliminated** |
| **Tail latency** | 0.0170 µs/append | 5.08 µs | ~300x |
| **Buffer capacity** | 4096 | dynamic | — |

**Baseline:** `std::deque` with mutex (dynamic allocations)  
**Implementation:** Pre-allocated circular buffer with atomic indices  
**Key Finding:** Zero-allocation design eliminates allocation overhead entirely

---

## 4. THRESHOLD QUERY (Self-Balancing AVL Tree)

| Metric | Result | Baseline | Speedup |
|--------|--------|----------|---------|
| **Query throughput** | 8.13M queries/sec | 1.76K queries/sec | **4613.7x** |
| **Query latency** | 0.000123 ms/query | 0.568 ms | — |
| **Tree height** | 16 (balanced) | O(n) unsorted | — |
| **Insertion time** | 14.4 ms (192K) | N/A | — |

**Baseline:** Unsorted vector with linear scan O(n)  
**Implementation:** Self-balancing AVL tree with O(log n) range queries  
**Key Finding:** Balanced tree structure achieves dramatic speedup on queries

---

## Benchmark Specifications Verification

✓ **ID Router:** Search latency (µs), cache efficiency, throughput  
✓ **Fault Dispatch:** Insertion & extraction time under load, priority ordering  
✓ **Sliding Logger:** Allocation overhead, throughput, tail latency  
✓ **Threshold Query:** Range query throughput (ops/sec), tree balance  

All metrics align with the project specification table and demonstrate the efficiency gains of each data structure choice.

---

## Running the Benchmark

```powershell
# Windows (MinGW)
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build --config Release
.\build\comprehensive_benchmark.exe

# Windows (Visual Studio)
cmake -S . -B build -G "Visual Studio 17 2022"
cmake --build build --config Release
.\build\Release\comprehensive_benchmark.exe

# macOS/Linux
cmake -S . -B build
cmake --build build --config Release
./build/comprehensive_benchmark
```

Each benchmark includes comparison with baseline approach to demonstrate the value of the selected data structure.
