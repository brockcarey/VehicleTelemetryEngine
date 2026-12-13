#include <cmath>
#include <limits>

#include "vte/pipeline.hpp"

namespace vte
{

// Signal extraction logic: derive telemetry samples from CAN frame payload
// For simplicity, treat first byte as temperature value (0-255 -> -40 to 215°C)
// CAN ID becomes the signal_id
static TelemetrySample extractTemperatureSample(const CanFrame& frame)
{
    TelemetrySample sample;
    sample.signal_id = frame.arbitration_id;
    sample.timestamp = frame.timestamp;
    
    if (frame.payload_size >= 1)
    {
        // Simple mapping: byte value -> temperature
        // 0x00 = -40°C, 0xFF = 215°C (standard OBD-II)
        uint8_t raw = frame.payload[0];
        sample.value = -40.0 + (raw * 1.0);
    }
    else
    {
        // No data, use NaN to indicate invalid
        sample.value = std::nan("");
    }
    
    return sample;
}

// Define fault thresholds for different severity levels
// These would normally come from a configuration or sensor database
struct FaultThreshold
{
    double min_value;
    double max_value;
    uint8_t priority;  // 0 = critical (P0), 4 = info (P4)
};

// Example thresholds: if temperature goes outside these ranges, dispatch a fault
static constexpr FaultThreshold kTemperatureThresholds[] = {
    {-40.0, 5.0, 2},      // P2: Too cold (below 5°C)
    {5.0, 50.0, 1},       // P1: Cold (5-50°C) 
    {50.0, 100.0, 4},     // P4: Normal (50-100°C)
    {100.0, 120.0, 2},    // P2: Warm (100-120°C)
    {120.0, 215.0, 0},    // P0: Critical high (above 120°C)
};

template <std::size_t LogCapacity>
void TelemetryPipeline<LogCapacity>::Process(const CanFrame& frame)
{
    // 1. Extract telemetry sample from CAN frame
    TelemetrySample sample = extractTemperatureSample(frame);
    
    // Skip invalid samples
    if (!std::isfinite(sample.value))
    {
        return;
    }
    
    // 2. Insert into threshold engine for indexing
    auto insert_result = threshold_engine_.Insert(sample);
    if (insert_result == thresholds::InsertResult::Full)
    {
        // Log is full, but this is non-fatal - continue processing
        return;
    }
    if (insert_result == thresholds::InsertResult::InvalidValue)
    {
        // Sample value is not finite, skip
        return;
    }
    
    // 3. Check if sample violates any fault thresholds
    for (const auto& threshold : kTemperatureThresholds)
    {
        if (sample.value >= threshold.min_value && 
            sample.value < threshold.max_value)
        {
            // Value is in this threshold band
            // Create a fault event if this is a critical range
            if (threshold.priority < 3)  // P0, P1, P2 are fault conditions
            {
                FaultEvent fault;
                fault.code = frame.arbitration_id;  // Use CAN ID as fault code
                fault.priority = threshold.priority;
                fault.timestamp = frame.timestamp;
                
                // 4. Dispatch the fault through the min-heap
                            fault_dispatcher_.Push(fault);
                // Note: Push doesn't return a status, but increments dropped count if full
            }
            break;  // Only match first threshold band
        }
    }
    
    // 5. Log the sample to the event log
                event_log_.Append(sample);
}

// Explicit template instantiation for the capacity used in main.cpp
template class TelemetryPipeline<4096>;

}  // namespace vte
