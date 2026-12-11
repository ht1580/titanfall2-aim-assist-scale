#pragma once

#include <array>
#include <charconv>
#include <cmath>
#include <string>
#include <string_view>

namespace assist_settings
{
inline bool Consume(std::string_view& input, char token)
{
    const auto first = input.find_first_not_of(" \t\r\n");
    if (first == std::string_view::npos || input[first] != token)
        return false;
    input.remove_prefix(first + 1);
    return true;
}

inline bool ReadNumber(std::string_view& input, float& value)
{
    const auto first = input.find_first_not_of(" \t\r\n");
    if (first == std::string_view::npos)
        return false;
    input.remove_prefix(first);
    const auto end = input.data() + input.size();
    const auto result = std::from_chars(input.data(), end, value);
    if (result.ec != std::errc{} || !std::isfinite(value))
        return false;
    std::string_view number(input.data(), static_cast<std::size_t>(result.ptr - input.data()));
    const auto length = number.size();
    if (number.front() == '-')
        number.remove_prefix(1);
    const auto digit = [](char c) { return c >= '0' && c <= '9'; };
    if (!digit(number.front()) || (number.size() > 1 && number.front() == '0' && digit(number[1])))
        return false;
    const auto dot = number.find('.');
    if (dot != std::string_view::npos && (dot + 1 == number.size() || !digit(number[dot + 1])))
        return false;
    input.remove_prefix(length);
    return true;
}

// Both plugins own closed numeric settings schemas with plain ASCII ConVar names.
template<std::size_t N>
bool ParseJson(std::string_view input, const std::array<const char*, N>& names, std::array<float, N>& values)
{
    if (!Consume(input, '{'))
        return false;
    std::array<float, N> parsed{};
    std::array<bool, N> seen{};
    for (std::size_t entry = 0; entry < N; ++entry)
    {
        if ((entry && !Consume(input, ',')) || !Consume(input, '"'))
            return false;
        const auto end = input.find('"');
        if (end == std::string_view::npos)
            return false;
        const auto key = input.substr(0, end);
        input.remove_prefix(end + 1);
        std::size_t index = 0;
        while (index < N && key != names[index])
            ++index;
        if (index == N || seen[index] || !Consume(input, ':') || !ReadNumber(input, parsed[index]))
            return false;
        seen[index] = true;
    }
    if (!Consume(input, '}') || input.find_first_not_of(" \t\r\n") != std::string_view::npos)
        return false;
    values = parsed;
    return true;
}

template<std::size_t N>
std::string FormatJson(const std::array<const char*, N>& names, const std::array<float, N>& values)
{
    std::string output = "{\n";
    for (std::size_t i = 0; i < N; ++i)
    {
        if (!std::isfinite(values[i]))
            return {};
        char number[64];
        const auto result = std::to_chars(number, number + sizeof(number), values[i]);
        if (result.ec != std::errc{})
            return {};
        output += "  \"";
        output += names[i];
        output += "\": ";
        output.append(number, result.ptr);
        output += i + 1 == N ? "\n" : ",\n";
    }
    output += "}\n";
    return output;
}
}
