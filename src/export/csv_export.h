#pragma once

#include <string_view>
#include <vector>

class Database;

namespace csv_export {

auto export_students(Database &db, std::string_view path) -> bool;
auto export_courses(Database &db, std::string_view path) -> bool;
auto export_grades(Database &db, std::string_view path) -> bool;
auto export_course_stats(Database &db, std::string_view path) -> bool;
auto export_student_ranking(Database &db, std::string_view path) -> bool;
auto export_all(Database &db, std::string_view dir) -> void;

}  // namespace csv_export
