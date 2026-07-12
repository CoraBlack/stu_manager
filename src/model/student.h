#pragma once

#include <compare>
#include <cstdint>
#include <string>

struct Student {
    std::int64_t id = 0;
    std::string name;
    std::string student_no;
    std::string class_name;

    auto operator<=>(const Student &) const = default;
};
