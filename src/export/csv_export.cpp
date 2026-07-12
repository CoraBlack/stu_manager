#include "csv_export.h"

#include <format>
#include <fstream>

#include "db/database.h"

namespace csv_export {

namespace {

auto write_csv_line(std::ofstream &file, const std::vector<std::string> &fields) -> void {
    for (size_t i = 0; i < fields.size(); ++i) {
        file << fields[i];
        if (i < fields.size() - 1) file << ",";
    }
    file << "\n";
}

}  // namespace

auto export_students(Database &db, std::string_view path) -> bool {
    auto file = std::ofstream(path.data());
    if (!file) return false;
    write_csv_line(file, {"ID", "姓名", "学号", "班级"});
    for (auto &s : db.get_all_students()) {
        write_csv_line(file, {std::to_string(s.id), s.name, s.student_no, s.class_name});
    }
    return true;
}

auto export_courses(Database &db, std::string_view path) -> bool {
    auto file = std::ofstream(path.data());
    if (!file) return false;
    write_csv_line(file, {"ID", "课程名称", "授课教师", "学分"});
    for (auto &c : db.get_all_courses()) {
        write_csv_line(file,
                       {std::to_string(c.id), c.name, c.teacher, std::format("{:.1f}", c.credit)});
    }
    return true;
}

auto export_grades(Database &db, std::string_view path) -> bool {
    auto file = std::ofstream(path.data());
    if (!file) return false;
    auto students = db.get_all_students();
    auto courses = db.get_all_courses();
    auto get_student_name = [&](std::int64_t id) -> std::string {
        for (auto &s : students)
            if (s.id == id) return s.name;
        return "";
    };
    auto get_course_name = [&](std::int64_t id) -> std::string {
        for (auto &c : courses)
            if (c.id == id) return c.name;
        return "";
    };
    write_csv_line(file, {"ID", "学生", "课程", "成绩", "学期"});
    for (auto &g : db.get_all_grades()) {
        write_csv_line(file, {std::to_string(g.id), get_student_name(g.student_id),
                              get_course_name(g.course_id), std::format("{:.1f}", g.score),
                              g.semester});
    }
    return true;
}

auto export_course_stats(Database &db, std::string_view path) -> bool {
    auto file = std::ofstream(path.data());
    if (!file) return false;
    write_csv_line(file, {"课程", "人数", "平均分", "最高分", "最低分", "及格率"});
    for (auto &s : db.get_course_statistics()) {
        write_csv_line(file,
                       {s.course_name, std::to_string(s.student_count),
                        std::format("{:.1f}", s.avg_score), std::format("{:.1f}", s.max_score),
                        std::format("{:.1f}", s.min_score), std::format("{:.1f}%", s.pass_rate)});
    }
    return true;
}

auto export_student_ranking(Database &db, std::string_view path) -> bool {
    auto file = std::ofstream(path.data());
    if (!file) return false;
    write_csv_line(file, {"排名", "姓名", "学号", "班级", "平均分", "课程数"});
    auto ranking = db.get_student_ranking();
    for (int i = 0; i < static_cast<int>(ranking.size()); ++i) {
        auto &r = ranking[i];
        write_csv_line(file, {std::to_string(i + 1), r.student_name, r.student_no, r.class_name,
                              std::format("{:.1f}", r.avg_score),
                              std::to_string(r.course_count)});
    }
    return true;
}

auto export_all(Database &db, std::string_view dir) -> void {
    auto base = std::string(dir);
    if (!base.empty() && base.back() != '/' && base.back() != '\\') base += "/";
    export_students(db, base + "students.csv");
    export_courses(db, base + "courses.csv");
    export_grades(db, base + "grades.csv");
    export_course_stats(db, base + "course_stats.csv");
    export_student_ranking(db, base + "student_ranking.csv");
}

}  // namespace csv_export
