// Benchmark: AVL Tree vs. Unsorted Array for Range Queries
// Uses real telemetry data from the ROAD dataset to benchmark performance.
// We insert samples from ROAD and perform range queries on temperature/pressure values.
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <vector>

#include "vte/road/reader.hpp"
#include "vte/thresholds/threshold_engine.hpp"
#include "vte/types.hpp"

using namespace std;
using vte::TelemetrySample;
using vte::thresholds::ThresholdEngine;
using vte::road::Reader;
using vte::road::Record;

vector<TelemetrySample> samples;  // test data from ROAD dataset

// Load samples from ROAD dataset CSV file
// Returns number of samples loaded
size_t loadROADDataset(const string& filename)
{
    ifstream file(filename);
    if (!file.is_open())
    {
        cerr << "Error: Cannot open ROAD dataset file: " << filename << endl;
        return 0;
    }

    Reader reader(file);
    Record record;
    uint32_t sampleTimestamp = 0;

    while (reader.Next(record))
    {
        // Extract signal values from CAN frame
        // Signals are encoded in the CAN data payload
        
        // Parse common automotive signals
        // Temperature signal (typically in first bytes): 0-255 raw -> -40 to 215°C
        if (record.frame.payload_size >= 2)
        {
            uint8_t tempRaw = record.frame.payload[0];
            double tempC = -40.0 + (tempRaw * 1.0); // simplified conversion
            
            TelemetrySample sample;
            sample.signal_id = record.frame.arbitration_id;
            sample.value = tempC;
            sample.timestamp = sampleTimestamp++;
            samples.push_back(sample);
        }
    }

    return samples.size();
}

// ---------- Baseline: unsorted array ----------
// Insert: put at the end, O(1)
// QueryRange: scan every sample, O(n)
vector<TelemetrySample> arrayItems;

void arrayInsert(const TelemetrySample& sample)
{
    arrayItems.push_back(sample);
}

void arrayQueryRange(
    uint32_t signal_id,
    double min_val,
    double max_val,
    vector<TelemetrySample>& output)
{
    output.clear();
    for (const auto& s : arrayItems)
    {
        if (s.signal_id == signal_id && s.value >= min_val && s.value <= max_val)
        {
            output.push_back(s);
        }
    }
}

// ---------- Timer ----------
double now()                                  // current time in milliseconds
{
    return chrono::duration<double, milli>(
        chrono::steady_clock::now().time_since_epoch()).count();
}

// ---------- One test ----------
// "queryCount" = how many range queries to perform
// All queries search for values between 55°C and 85°C (a typical alert range)
void runTest(int queryCount, uint32_t signal_to_query)
{
    if (samples.empty())
    {
        cerr << "No samples loaded. Cannot run test." << endl;
        return;
    }

    size_t N = samples.size();

    // AVL Tree
    ThresholdEngine avlTree(N + 1);
    
    double start = now();
    for (const auto& sample : samples)
    {
        [[maybe_unused]] auto result = avlTree.Insert(sample);
    }
    double avlInsertTime = now() - start;

    start = now();
    vector<TelemetrySample> outputBuffer(N);  // Allocate for maximum possible results
    int totalMatched = 0;
    for (int i = 0; i < queryCount; i++)
    {
        // Query for samples in the 55-85°C range (typical alert threshold)
        auto result = avlTree.QueryRange(signal_to_query, 55.0, 85.0, 
                                        outputBuffer.data(), N);
        totalMatched += result.matched;
    }
    double avlQueryTime = now() - start;

    // Unsorted Array
    arrayItems.clear();
    start = now();
    for (const auto& sample : samples)
    {
        arrayInsert(sample);
    }
    double arrayInsertTime = now() - start;

    start = now();
    vector<TelemetrySample> arrayOutputBuffer;
    int arrayTotalMatched = 0;
    for (int i = 0; i < queryCount; i++)
    {
        arrayQueryRange(signal_to_query, 55.0, 85.0, arrayOutputBuffer);
        arrayTotalMatched += arrayOutputBuffer.size();
    }
    double arrayQueryTime = now() - start;

    cout << queryCount << " queries\t"
         << "AVL Insert: " << avlInsertTime << " ms\t"
         << "Array Insert: " << arrayInsertTime << " ms\t"
         << (arrayInsertTime > 0 ? arrayInsertTime / avlInsertTime : 0) << "x\n"
         << "\t\t"
         << "AVL Query: " << avlQueryTime << " ms\t"
         << "Array Query: " << arrayQueryTime << " ms\t"
         << (avlQueryTime > 0 ? arrayQueryTime / avlQueryTime : 0) << "x faster" << endl;
}

int main(int argc, char* argv[])
{
    // Load ROAD dataset
    string datasetPath = "data/road/attacks/accelerator_attack_drive_1.log";
    if (argc > 1)
    {
        datasetPath = argv[1];
    }

    cout << "Loading ROAD dataset from: " << datasetPath << endl;
    size_t numSamples = loadROADDataset(datasetPath);
    
    if (numSamples == 0)
    {
        cerr << "Failed to load dataset or file is empty." << endl;
        return 1;
    }

    cout << "Loaded " << numSamples << " telemetry samples from ROAD dataset" << endl;
    
    // Verify: collect statistics on loaded data
    int samplesInRange = 0;
    double minValue = 1e10, maxValue = -1e10;
    for (const auto& s : samples)
    {
        minValue = min(minValue, s.value);
        maxValue = max(maxValue, s.value);
        if (s.value >= 55.0 && s.value <= 85.0)
            samplesInRange++;
    }
    cout << "Data range: " << minValue << "°C to " << maxValue << "°C" << endl;
    cout << "Samples in query range (55-85°C): " << samplesInRange << " (" 
         << (100.0 * samplesInRange / numSamples) << "%)" << endl;
    cout << "\nQuery Range: 55°C to 85°C" << endl;
    cout << "Insert & Query Times:" << endl;

    // Find first signal ID in dataset for consistent queries
    uint32_t signalToQuery = samples.empty() ? 0 : samples[0].signal_id;
    cout << "Querying signal ID: 0x" << hex << signalToQuery << dec << endl << endl;
    
    runTest(10, signalToQuery);
    runTest(50, signalToQuery);
    runTest(100, signalToQuery);
    runTest(500, signalToQuery);

    return 0;
}
