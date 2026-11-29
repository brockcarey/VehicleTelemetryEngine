#pragma once

#include <cstddef>
#include <cstdint>
#include <istream>
#include <string>

#include "vte/types.hpp"

namespace vte::road
{

struct Record
{
    CanFrame frame;
    std::uint64_t timestamp_microseconds{};
};

class Reader
{
public:
    explicit Reader(std::istream& input) noexcept;

    // Returns false at end of input; malformed records and I/O errors throw.
    bool Next(Record& record);
    [[nodiscard]] std::size_t PlaceholderCount() const noexcept;

private:
    std::istream& input_;
    std::string line_;
    std::size_t line_number_{};
    std::size_t placeholder_count_{};
};

} // namespace vte::road
