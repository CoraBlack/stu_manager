#pragma once

#include <compare>
#include <cstdint>
#include <string>

struct Grade {
    std::int64_t id = 0;
    std::int64_t student_id = 0;
    std::int64_t course_id = 0;
    double score = 0.0;
    std::string semester;

    auto operator<=>(const Grade &) const = default;
};
