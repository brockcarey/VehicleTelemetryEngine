// Comprehensive Benchmark: Test all four implementations with ROAD dataset
// This executable demonstrates all four core modules working together with real data
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <set>
#include <vector>

#include "vte/faults/fault_dispatcher.hpp"
#include "vte/logging/telemetry_ring_buffer.hpp"
#include "vte/road/reader.hpp"
#include "vte/routing/message_router.hpp"
#include "vte/thresholds/threshold_engine.hpp"
#include "vte/types.hpp"

using namespace std;
using vte::CanFrame;
using vte::FaultEvent;
using vte::TelemetrySample;
using vte::faults::FaultDispatcher;
using vte::logging::TelemetryRingBuffer;
using vte::road::Reader;
using vte::road::Record;
using vte::routing::MessageRouter;
using vte::thresholds::ThresholdEngine;

// Timer utility
class Timer
{
public:
    void Start()
    {
        start_ = chrono::steady_clock::now();
    }

    double ElapsedMs()
    {
        auto end = chrono::steady_clock::now();
        return chrono::duration<double, milli>(end - start_).count();
    }

private:
    chrono::steady_clock::time_point start_;
};

// Load ROAD dataset into memory for benchmarking
struct ROADDataset
{
    vector<CanFrame> frames;
    
    bool Load(const string& filename)
    {
        ifstream file(filename);
        if (!file.is_open())
        {
            cerr << "Error: Cannot open ROAD dataset: " << filename << endl;
            return false;
        }

        Reader reader(file);
        Record record;
        while (reader.Next(record))
        {
            frames.push_back(record.frame);
        }
        
        return !frames.empty();
    }
};

// ============================================================================
// 1. MESSAGE ROUTER BENCHMARK
// ============================================================================
void BenchmarkMessageRouter(const ROADDataset& dataset)
{
    cout << "\n" << string(70, '=') << "\n";
    cout << "1. MESSAGE ROUTER (Hash/Trie) - ROAD Dataset\n";
    cout << string(70, '=') << "\n";

    if (dataset.frames.empty())
    {
        cout << "No data loaded\n";
        return;
    }

    MessageRouter router;
    Timer timer;

    // Extract unique CAN IDs and register routes
    // Use a simple handler function
    auto dummyHandler = [](const CanFrame&) {};
    
    set<uint32_t> uniqueIds;
    for (const auto& frame : dataset.frames)
    {
        uniqueIds.insert(frame.arbitration_id);
    }

    cout << "Registering " << uniqueIds.size() << " unique CAN IDs as routes...\n";
    timer.Start();
    for (const auto& id : uniqueIds)
    {
        // All IDs in ROAD dataset are standard (11-bit), not extended
        try
        {
            router.Register(id, false, dummyHandler);
        }
        catch (const exception&)
        {
            // Skip if registration fails (e.g., capacity full)
        }
    }
    double registerTime = timer.ElapsedMs();

    // Dispatch CAN frames through router
    cout << "Dispatching " << dataset.frames.size() << " CAN frames...\n";
    timer.Start();
    int dispatchCount = 0;
    for (const auto& frame : dataset.frames)
    {
        // Note: Dispatch requires a valid handler, so we set a default
        if (router.Dispatch(frame) != MessageRouter::Match::None)
        {
            dispatchCount++;
        }
    }
    double dispatchTime = timer.ElapsedMs();

    const auto& stats = router.GetStats();
    cout << "Results:\n";
    cout << "  Unique CAN IDs registered: " << router.ExactRouteCount() << "\n";
    cout << "  Registration time: " << registerTime << " ms\n";
    cout << "  Total dispatches: " << dispatchCount << "\n";
    cout << "  Dispatch time: " << dispatchTime << " ms\n";
    cout << "  Avg time per dispatch: " << (dispatchTime / max(1, dispatchCount)) << " ms\n";
    cout << "  Exact matches: " << stats.exact << "\n";
    cout << "  Prefix matches: " << stats.prefix << "\n";
    cout << "  Unrouted: " << stats.unrouted << "\n";
}

// ============================================================================
// 2. FAULT DISPATCHER BENCHMARK
// ============================================================================
void BenchmarkFaultDispatcher(const ROADDataset& dataset)
{
    cout << "\n" << string(70, '=') << "\n";
    cout << "2. FAULT DISPATCHER (Min-Heap) - ROAD Dataset\n";
    cout << string(70, '=') << "\n";

    if (dataset.frames.empty())
    {
        cout << "No data loaded\n";
        return;
    }

    FaultDispatcher dispatcher;
    Timer timer;

    // Convert frames to faults (simulate fault detection)
    cout << "Creating faults from " << dataset.frames.size() << " CAN frames...\n";
    vector<FaultEvent> faults;
    for (size_t i = 0; i < dataset.frames.size() && i < 10000; ++i)
    {
        const auto& frame = dataset.frames[i];
        
        // Simulate fault creation from CAN data
        if (frame.payload_size >= 1 && frame.payload[0] > 150)  // High temp
        {
            FaultEvent fault;
            fault.code = frame.arbitration_id;
            fault.priority = (frame.payload[0] > 200) ? 0 : 1;  // P0 or P1
            fault.timestamp = frame.timestamp;
            faults.push_back(fault);
        }
    }

    cout << "Pushing " << faults.size() << " faults to heap...\n";
    timer.Start();
    for (const auto& fault : faults)
    {
        dispatcher.Push(fault);
    }
    double pushTime = timer.ElapsedMs();

    // Pop all faults
    cout << "Popping all faults from heap...\n";
    timer.Start();
    int popCount = 0;
    while (auto fault = dispatcher.PopHighestPriority())
    {
        popCount++;
    }
    double popTime = timer.ElapsedMs();

    cout << "Results:\n";
    cout << "  Faults created: " << faults.size() << "\n";
    cout << "  Push time: " << pushTime << " ms (" 
         << (pushTime / faults.size()) << " ms per fault)\n";
    cout << "  Faults popped: " << popCount << "\n";
    cout << "  Pop time: " << popTime << " ms (" 
         << (popTime / max(1, popCount)) << " ms per fault)\n";
    cout << "  Dropped faults: " << dispatcher.DroppedCount() << "\n";
}

// ============================================================================
// 3. RING BUFFER BENCHMARK
// ============================================================================
void BenchmarkRingBuffer(const ROADDataset& dataset)
{
    cout << "\n" << string(70, '=') << "\n";
    cout << "3. RING BUFFER (Logging) - ROAD Dataset\n";
    cout << string(70, '=') << "\n";

    if (dataset.frames.empty())
    {
        cout << "No data loaded\n";
        return;
    }

    TelemetryRingBuffer<TelemetrySample, 4096> ringBuffer;
    Timer timer;

    // Convert frames to samples and append
    cout << "Appending " << dataset.frames.size() << " samples to ring buffer...\n";
    timer.Start();
    for (const auto& frame : dataset.frames)
    {
        if (frame.payload_size >= 1)
        {
            TelemetrySample sample;
            sample.signal_id = frame.arbitration_id;
            sample.value = -40.0 + (frame.payload[0] * 1.0);
            sample.timestamp = frame.timestamp;
            ringBuffer.Append(sample);
        }
    }
    double appendTime = timer.ElapsedMs();

    // Read samples from buffer
    cout << "Reading " << ringBuffer.Size() << " samples from ring buffer...\n";
    timer.Start();
    int readCount = 0;
    for (size_t i = 0; i < ringBuffer.Size(); ++i)
    {
        if (auto sample = ringBuffer.GetOldest(i))
        {
            readCount++;
        }
    }
    double readTime = timer.ElapsedMs();

    cout << "Results:\n";
    cout << "  Total samples appended: " << dataset.frames.size() << "\n";
    cout << "  Append time: " << appendTime << " ms\n";
    cout << "  Avg time per append: " << (appendTime / max(1, (int)dataset.frames.size())) << " ms\n";
    cout << "  Current buffer size: " << ringBuffer.Size() << " / " 
         << ringBuffer.capacity() << " (wraparounds occurred)\n";
    cout << "  Samples read: " << readCount << "\n";
    cout << "  Read time: " << readTime << " ms\n";
}

// ============================================================================
// 4. THRESHOLD ENGINE BENCHMARK
// ============================================================================
void BenchmarkThresholdEngine(const ROADDataset& dataset)
{
    cout << "\n" << string(70, '=') << "\n";
    cout << "4. THRESHOLD ENGINE (AVL Tree) - ROAD Dataset\n";
    cout << string(70, '=') << "\n";

    if (dataset.frames.empty())
    {
        cout << "No data loaded\n";
        return;
    }

    ThresholdEngine threshold(10000);
    Timer timer;

    // Insert all samples
    cout << "Inserting " << dataset.frames.size() << " CAN frames...\n";
    timer.Start();
    for (const auto& frame : dataset.frames)
    {
        if (frame.payload_size >= 1)
        {
            TelemetrySample sample;
            sample.signal_id = frame.arbitration_id;
            sample.value = -40.0 + (frame.payload[0] * 1.0);
            sample.timestamp = frame.timestamp;
            (void)threshold.Insert(sample);
        }
    }
    double insertTime = timer.ElapsedMs();

    // Query ranges
    cout << "Performing range queries...\n";
    timer.Start();
    TelemetrySample outputBuffer[1000];
    int totalMatched = 0;
    int queryCount = 100;
    for (int i = 0; i < queryCount; i++)
    {
        auto result = threshold.QueryRange(0x100, 50.0, 100.0, 
                                          outputBuffer, 1000);
        totalMatched += result.matched;
    }
    double queryTime = timer.ElapsedMs();

    cout << "Results:\n";
    cout << "  Insertion time: " << insertTime << " ms\n";
    cout << "  " << queryCount << " queries time: " << queryTime << " ms\n";
    cout << "  Avg time per query: " << (queryTime / queryCount) << " ms\n";
    cout << "  Total matches found: " << totalMatched << "\n";
    cout << "  Tree height: " << threshold.Height() << "\n";
}

// ============================================================================
// MAIN
// ============================================================================
int main(int argc, char* argv[])
{
    string datasetPath = "data/road/attacks/accelerator_attack_drive_1.log";
    if (argc > 1)
    {
        datasetPath = argv[1];
    }

    cout << "\n╔════════════════════════════════════════════════════════════════════════╗\n";
    cout << "║          Vehicle Telemetry Engine - Comprehensive Benchmark            ║\n";
    cout << "║                     All Modules with ROAD Dataset                       ║\n";
    cout << "╚════════════════════════════════════════════════════════════════════════╝\n";
    cout << "\nLoading ROAD dataset from: " << datasetPath << "\n";

    // Load ROAD dataset
    ROADDataset dataset;
    if (!dataset.Load(datasetPath))
    {
        cerr << "Failed to load ROAD dataset\n";
        return 1;
    }

    cout << "Successfully loaded " << dataset.frames.size() << " CAN frames\n";

    // Run all benchmarks in order: MessageRouter, FaultDispatcher, RingBuffer, ThresholdEngine
    BenchmarkMessageRouter(dataset);
    BenchmarkFaultDispatcher(dataset);
    BenchmarkRingBuffer(dataset);
    BenchmarkThresholdEngine(dataset);

    cout << "\n" << string(70, '=') << "\n";
    cout << "COMPREHENSIVE BENCHMARK COMPLETE\n";
    cout << string(70, '=') << "\n";
    cout << "All four implementations tested with real ROAD automotive data\n";
    cout << "Dataset: " << datasetPath << "\n";
    cout << "Frames: " << dataset.frames.size() << "\n\n";

    return 0;
}
