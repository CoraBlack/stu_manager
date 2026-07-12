#pragma once

#include <compare>
#include <cstdint>
#include <string>

struct Course {
    std::int64_t id = 0;
    std::string name;
    std::string teacher;
    double credit = 0.0;

    auto operator<=>(const Course &) const = default;
};
