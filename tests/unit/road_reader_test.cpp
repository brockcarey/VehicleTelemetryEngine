#include <cstdint>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "vte/road/reader.hpp"

namespace
{
void Check(bool condition, const char* message)
{
    if (!condition)
    {
        throw std::runtime_error(message);
    }
}
}

int main()
{
    try
    {
        std::istringstream input(
            "(1080000000.001017) can0 0D7#0000020080000000\n"
            "(1080000000.002000) can0 FFF#0000000000000000\n"
            "(1080000000.002001) can0 1ABCDEFF#12AB\r\n");
        vte::road::Reader reader(input);
        vte::road::Record record{};
        Check(reader.Next(record), "Missing standard frame");
        Check(record.timestamp_microseconds == UINT64_C(1080000000001017), "Incorrect timestamp");
        Check(record.frame.arbitration_id == 0x0d7 && !record.frame.is_extended,
              "Incorrect standard ID");
        Check(record.frame.payload_size == 8 && record.frame.payload[4] == 0x80,
              "Incorrect payload");
        Check(reader.Next(record), "Missing extended frame");
        Check(record.frame.arbitration_id == 0x1abcdeff && record.frame.is_extended &&
              record.frame.payload_size == 2 && record.frame.payload[1] == 0xab,
              "Incorrect extended frame");
        Check(!reader.Next(record) && reader.PlaceholderCount() == 1,
              "Incorrect EOF or placeholder count");

        for (const char* invalid : {
                 "(1.000000) can0 123#0\n",
                 "(1.000000) can0 123#GG\n",
                 "(1.000000) can0 FFF#0100000000000000\n",
                 "(1.000000) can0 800#00\n",
                 "(1.000000) can0 20000000#00\n",
                 "(1.1000000) can0 123#00\n",
                 "(1.000000) can0 123#001122334455667788\n"})
        {
            std::istringstream malformed(std::string("(1.000000) can0 123#00\n") + invalid);
            vte::road::Reader bad_reader(malformed);
            Check(bad_reader.Next(record), "Missing valid first record");
            bool rejected = false;
            try
            {
                bad_reader.Next(record);
            }
            catch (const std::runtime_error& error)
            {
                rejected = std::string(error.what()).find("line 2") != std::string::npos;
            }
            Check(rejected, "Malformed record was not rejected with its line number");
        }
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
