#ifndef LECTURE_HW3_COMMAND_INPUT_HPP
#define LECTURE_HW3_COMMAND_INPUT_HPP

#include <charconv>
#include <istream>
#include <string>
#include <string_view>
#include <system_error>

template <class Integer>
std::errc parseInteger(std::string_view token, Integer& value) {
    if (token.empty()) {
        return std::errc::invalid_argument;
    }
    if (token.front() == '+') {
        token.remove_prefix(1);
        if (token.empty() || token.front() == '-') {
            return std::errc::invalid_argument;
        }
    }

    const char* end = token.data() + token.size();
    const auto result = std::from_chars(token.data(), end, value);
    if (result.ptr != end) {
        return std::errc::invalid_argument;
    }
    return result.ec;
}

inline bool readArgument(std::istream& input, std::string& value) {
    return static_cast<bool>(input >> value);
}

template <class Integer>
bool readArgument(std::istream& input, Integer& value) {
    std::string token;
    return (input >> token) && parseInteger(token, value) == std::errc{};
}

template <class... Args>
bool readArguments(std::istream& input, Args&... args) {
    std::string extra;
    return (readArgument(input, args) && ...) && !(input >> extra);
}

#endif
