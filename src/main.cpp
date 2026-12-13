#include <fstream>
#include <iostream>
#include <stdexcept>

#include "vte/faults/fault_dispatcher.hpp"
#include "vte/logging/telemetry_ring_buffer.hpp"
#include "vte/pipeline.hpp"
#include "vte/road/reader.hpp"
#include "vte/routing/message_router.hpp"
#include "vte/thresholds/threshold_engine.hpp"

namespace
{
constexpr std::size_t kLogCapacity = 4096;
}

int main(int argc, char* argv[])
{
    if (argc > 2)
    {
        std::cerr << "Usage: vte_engine [ROAD capture.log]\n";
        return 1;
    }

    vte::routing::MessageRouter router;
    vte::faults::FaultDispatcher fault_dispatcher;
    vte::logging::TelemetryRingBuffer<vte::TelemetrySample, kLogCapacity> event_log;
    vte::thresholds::ThresholdEngine threshold_engine{kLogCapacity};

    vte::TelemetryPipeline<kLogCapacity> pipeline{
        router,
        fault_dispatcher,
        event_log,
        threshold_engine
    };

    if (argc == 1)
    {
        std::cerr << "Error: Please provide a ROAD dataset file\n"
                  << "Usage: vte_engine [ROAD capture.log]\n";
        return 1;
    }

    std::ifstream input(argv[1]);
    if (!input)
    {
        std::cerr << "Could not open ROAD capture: " << argv[1] << '\n';
        return 1;
    }

    try
    {
        vte::road::Reader reader(input);
        vte::road::Record record{};
        std::size_t frames = 0;
        
        // Process each CAN frame through the pipeline
        while (reader.Next(record))
        {
            pipeline.Process(record.frame);
            ++frames;
        }
        
        // Extract and report results
        std::cout << "\n=== Pipeline Processing Complete ===\n"
                  << "Frames processed: " << frames << '\n'
                  << "ROAD placeholders skipped: " << reader.PlaceholderCount() << '\n'
                  << "Telemetry samples logged: " << event_log.Size() << '\n'
                  << "Faults dispatched: " << (fault_dispatcher.Size() + 
                                               fault_dispatcher.DroppedCount()) << '\n'
                  << "Faults dropped (overload): " << fault_dispatcher.DroppedCount() << '\n';
    }
    catch (const std::runtime_error& error)
    {
        std::cerr << argv[1] << ": " << error.what() << '\n';
        return 1;
    }
    return 0;
}
