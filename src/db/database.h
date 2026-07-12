#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "model/course.h"
#include "model/grade.h"
#include "model/student.h"

struct sqlite3;
struct sqlite3_stmt;

class Database {
public:
    Database() = default;
    ~Database();

    Database(Database &&) noexcept = default;
    Database &operator=(Database &&) noexcept = default;
    Database(const Database &) = delete;
    Database &operator=(const Database &) = delete;

    [[nodiscard]] bool open(std::string_view path);
    void close();

    // --- Student CRUD ---
    [[nodiscard]] std::int64_t insert_student(const Student &s);
    [[nodiscard]] bool update_student(const Student &s);
    [[nodiscard]] bool delete_student(std::int64_t id);
    [[nodiscard]] std::optional<Student> get_student(std::int64_t id);
    [[nodiscard]] std::vector<Student> get_all_students();

    // --- Course CRUD ---
    [[nodiscard]] std::int64_t insert_course(const Course &c);
    [[nodiscard]] bool update_course(const Course &c);
    [[nodiscard]] bool delete_course(std::int64_t id);
    [[nodiscard]] std::optional<Course> get_course(std::int64_t id);
    [[nodiscard]] std::vector<Course> get_all_courses();

    // --- Grade CRUD ---
    [[nodiscard]] std::int64_t insert_grade(const Grade &g);
    [[nodiscard]] bool update_grade(const Grade &g);
    [[nodiscard]] bool delete_grade(std::int64_t id);
    [[nodiscard]] std::optional<Grade> get_grade(std::int64_t id);
    [[nodiscard]] std::vector<Grade> get_all_grades();

    // --- Cross query ---
    struct StudentCourseGrade {
        std::int64_t course_id;
        std::string course_name;
        double score;
        std::string semester;

        auto operator<=>(const StudentCourseGrade &) const = default;
    };
    [[nodiscard]] std::vector<StudentCourseGrade> get_courses_for_student(std::int64_t student_id);

    struct CourseStudentGrade {
        std::int64_t student_id;
        std::string student_name;
        std::string student_no;
        std::string class_name;
        double score;
        std::string semester;

        auto operator<=>(const CourseStudentGrade &) const = default;
    };
    [[nodiscard]] std::vector<CourseStudentGrade> get_students_for_course(std::int64_t course_id);

    // --- Statistics ---
    struct CourseStats {
        std::int64_t course_id;
        std::string course_name;
        int student_count;
        double avg_score;
        double max_score;
        double min_score;
        double pass_rate;
    };
    [[nodiscard]] std::vector<CourseStats> get_course_statistics();

    struct StudentRanking {
        std::int64_t student_id;
        std::string student_name;
        std::string student_no;
        std::string class_name;
        double avg_score;
        int course_count;

        auto operator<=>(const StudentRanking &) const = default;
    };
    [[nodiscard]] std::vector<StudentRanking> get_student_ranking();

private:
    struct SQLite3Deleter {
        void operator()(sqlite3 *db) const noexcept;
    };
    struct SQLite3StmtDeleter {
        void operator()(sqlite3_stmt *stmt) const noexcept;
    };

    using DbPtr = std::unique_ptr<sqlite3, SQLite3Deleter>;
    using StmtPtr = std::unique_ptr<sqlite3_stmt, SQLite3StmtDeleter>;

    [[nodiscard]] bool create_tables();
    [[nodiscard]] StmtPtr prepare(std::string_view sql);

    DbPtr db_;
};
