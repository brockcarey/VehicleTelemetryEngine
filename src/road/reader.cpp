#include "vte/road/reader.hpp"

#include <charconv>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

namespace vte::road
{
namespace
{

bool ParseUnsigned(std::string_view text, int base, std::uint64_t& value)
{
    if (text.empty())
    {
        return false;
    }

    const auto result = std::from_chars(text.data(), text.data() + text.size(), value, base);
    return result.ec == std::errc{} && result.ptr == text.data() + text.size();
}

bool ParseLine(std::string_view line, Record& record, bool& placeholder)
{
    const auto timestamp_end = line.find(' ');
    if (timestamp_end == std::string_view::npos || timestamp_end < 3 ||
        line.front() != '(' || line[timestamp_end - 1] != ')')
    {
        return false;
    }

    const auto timestamp = line.substr(1, timestamp_end - 2);
    const auto dot = timestamp.find('.');
    std::uint64_t seconds = 0;
    std::uint64_t microseconds = 0;
    if (dot == std::string_view::npos || timestamp.size() - dot - 1 != 6 ||
        !ParseUnsigned(timestamp.substr(0, dot), 10, seconds) ||
        !ParseUnsigned(timestamp.substr(dot + 1), 10, microseconds) ||
        seconds > (std::numeric_limits<std::uint64_t>::max() - microseconds) / 1000000)
    {
        return false;
    }

    const auto message_start = line.find(' ', timestamp_end + 1);
    if (message_start == std::string_view::npos ||
        line.substr(timestamp_end + 1, message_start - timestamp_end - 1) != "can0")
    {
        return false;
    }

    const auto message = line.substr(message_start + 1);
    const auto hash = message.find('#');
    if (hash == std::string_view::npos || (hash != 3 && hash != 8))
    {
        return false;
    }

    std::uint64_t id = 0;
    if (!ParseUnsigned(message.substr(0, hash), 16, id))
    {
        return false;
    }
    placeholder = hash == 3 && id == 0xfff;
    if (!placeholder && ((hash == 3 && id > 0x7ff) || (hash == 8 && id > 0x1fffffff)))
    {
        return false;
    }

    const auto payload = message.substr(hash + 1);
    if (payload.size() > 16 || payload.size() % 2 != 0)
    {
        return false;
    }

    Record parsed{};
    parsed.timestamp_microseconds = seconds * 1000000 + microseconds;
    parsed.frame.arbitration_id = static_cast<std::uint32_t>(id);
    parsed.frame.is_extended = hash == 8;
    parsed.frame.payload_size = static_cast<std::uint8_t>(payload.size() / 2);
    for (std::size_t i = 0; i < payload.size(); i += 2)
    {
        std::uint64_t byte = 0;
        if (!ParseUnsigned(payload.substr(i, 2), 16, byte))
        {
            return false;
        }
        parsed.frame.payload[i / 2] = static_cast<std::uint8_t>(byte);
    }

    if (placeholder && payload != "0000000000000000")
    {
        return false;
    }
    record = parsed;
    return true;
}

} // namespace

Reader::Reader(std::istream& input) noexcept : input_(input)
{
}

bool Reader::Next(Record& record)
{
    while (std::getline(input_, line_))
    {
        ++line_number_;
        if (!line_.empty() && line_.back() == '\r')
        {
            line_.pop_back();
        }
        bool placeholder = false;
        if (!ParseLine(line_, record, placeholder))
        {
            throw std::runtime_error("Invalid ROAD record at line " + std::to_string(line_number_));
        }
        if (placeholder)
        {
            ++placeholder_count_;
            continue;
        }
        return true;
    }
    if (input_.bad() || !input_.eof())
    {
        throw std::runtime_error("Failed to read ROAD capture after line " + std::to_string(line_number_));
    }
    return false;
}

std::size_t Reader::PlaceholderCount() const noexcept
{
    return placeholder_count_;
}

} // namespace vte::road
