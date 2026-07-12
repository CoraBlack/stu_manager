#include "database.h"

#include <format>
#include <stdexcept>

#include "sqlite3.h"

void Database::SQLite3Deleter::operator()(sqlite3 *db) const noexcept {
    if (db) sqlite3_close(db);
}

void Database::SQLite3StmtDeleter::operator()(sqlite3_stmt *stmt) const noexcept {
    if (stmt) sqlite3_finalize(stmt);
}

Database::~Database() = default;

auto Database::prepare(std::string_view sql) -> StmtPtr {
    sqlite3_stmt *raw = nullptr;
    if (sqlite3_prepare_v2(db_.get(), sql.data(), static_cast<int>(sql.size()), &raw, nullptr) != SQLITE_OK) {
        throw std::runtime_error(std::format("prepare failed: {}", sqlite3_errmsg(db_.get())));
    }
    return StmtPtr{raw};
}

auto Database::open(std::string_view path) -> bool {
    sqlite3 *raw = nullptr;
    if (sqlite3_open(path.data(), &raw) != SQLITE_OK) {
        sqlite3_close(raw);
        return false;
    }
    db_ = DbPtr{raw};
    sqlite3_exec(db_.get(), "PRAGMA foreign_keys = ON;", nullptr, nullptr, nullptr);
    return create_tables();
}

void Database::close() {
    db_.reset();
}

auto Database::create_tables() -> bool {
    constexpr auto sql = R"(
        CREATE TABLE IF NOT EXISTS student (
            id          INTEGER PRIMARY KEY AUTOINCREMENT,
            name        TEXT NOT NULL,
            student_no  TEXT NOT NULL UNIQUE,
            class_name  TEXT NOT NULL
        );
        CREATE TABLE IF NOT EXISTS course (
            id      INTEGER PRIMARY KEY AUTOINCREMENT,
            name    TEXT NOT NULL,
            teacher TEXT DEFAULT '',
            credit  REAL DEFAULT 0.0
        );
        CREATE TABLE IF NOT EXISTS grade (
            id         INTEGER PRIMARY KEY AUTOINCREMENT,
            student_id INTEGER NOT NULL REFERENCES student(id) ON DELETE CASCADE,
            course_id  INTEGER NOT NULL REFERENCES course(id) ON DELETE CASCADE,
            score      REAL NOT NULL,
            semester   TEXT DEFAULT '',
            UNIQUE(student_id, course_id)
        );
    )";
    auto rc = sqlite3_exec(db_.get(), sql, nullptr, nullptr, nullptr);
    return rc == SQLITE_OK;
}

// ==================== Student CRUD ====================

auto Database::insert_student(const Student &s) -> std::int64_t {
    auto stmt = prepare("INSERT INTO student (name, student_no, class_name) VALUES (?, ?, ?);");
    sqlite3_bind_text(stmt.get(), 1, s.name.data(), static_cast<int>(s.name.size()), SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt.get(), 2, s.student_no.data(), static_cast<int>(s.student_no.size()), SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt.get(), 3, s.class_name.data(), static_cast<int>(s.class_name.size()), SQLITE_TRANSIENT);
    if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
        return -1;
    }
    return sqlite3_last_insert_rowid(db_.get());
}

auto Database::update_student(const Student &s) -> bool {
    auto stmt = prepare("UPDATE student SET name = ?, student_no = ?, class_name = ? WHERE id = ?;");
    sqlite3_bind_text(stmt.get(), 1, s.name.data(), static_cast<int>(s.name.size()), SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt.get(), 2, s.student_no.data(), static_cast<int>(s.student_no.size()), SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt.get(), 3, s.class_name.data(), static_cast<int>(s.class_name.size()), SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt.get(), 4, s.id);
    return sqlite3_step(stmt.get()) == SQLITE_DONE;
}

auto Database::delete_student(std::int64_t id) -> bool {
    auto stmt = prepare("DELETE FROM student WHERE id = ?;");
    sqlite3_bind_int64(stmt.get(), 1, id);
    return sqlite3_step(stmt.get()) == SQLITE_DONE;
}

auto Database::get_student(std::int64_t id) -> std::optional<Student> {
    auto stmt = prepare("SELECT id, name, student_no, class_name FROM student WHERE id = ?;");
    sqlite3_bind_int64(stmt.get(), 1, id);
    if (sqlite3_step(stmt.get()) != SQLITE_ROW) return std::nullopt;
    return Student{
        .id = sqlite3_column_int64(stmt.get(), 0),
        .name = reinterpret_cast<const char *>(sqlite3_column_text(stmt.get(), 1)),
        .student_no = reinterpret_cast<const char *>(sqlite3_column_text(stmt.get(), 2)),
        .class_name = reinterpret_cast<const char *>(sqlite3_column_text(stmt.get(), 3)),
    };
}

auto Database::get_all_students() -> std::vector<Student> {
    auto stmt = prepare("SELECT id, name, student_no, class_name FROM student ORDER BY id;");
    std::vector<Student> result;
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        result.emplace_back(Student{
            .id = sqlite3_column_int64(stmt.get(), 0),
            .name = reinterpret_cast<const char *>(sqlite3_column_text(stmt.get(), 1)),
            .student_no = reinterpret_cast<const char *>(sqlite3_column_text(stmt.get(), 2)),
            .class_name = reinterpret_cast<const char *>(sqlite3_column_text(stmt.get(), 3)),
        });
    }
    return result;
}

// ==================== Course CRUD ====================

auto Database::insert_course(const Course &c) -> std::int64_t {
    auto stmt = prepare("INSERT INTO course (name, teacher, credit) VALUES (?, ?, ?);");
    sqlite3_bind_text(stmt.get(), 1, c.name.data(), static_cast<int>(c.name.size()), SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt.get(), 2, c.teacher.data(), static_cast<int>(c.teacher.size()), SQLITE_TRANSIENT);
    sqlite3_bind_double(stmt.get(), 3, c.credit);
    if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
        return -1;
    }
    return sqlite3_last_insert_rowid(db_.get());
}

auto Database::update_course(const Course &c) -> bool {
    auto stmt = prepare("UPDATE course SET name = ?, teacher = ?, credit = ? WHERE id = ?;");
    sqlite3_bind_text(stmt.get(), 1, c.name.data(), static_cast<int>(c.name.size()), SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt.get(), 2, c.teacher.data(), static_cast<int>(c.teacher.size()), SQLITE_TRANSIENT);
    sqlite3_bind_double(stmt.get(), 3, c.credit);
    sqlite3_bind_int64(stmt.get(), 4, c.id);
    return sqlite3_step(stmt.get()) == SQLITE_DONE;
}

auto Database::delete_course(std::int64_t id) -> bool {
    auto stmt = prepare("DELETE FROM course WHERE id = ?;");
    sqlite3_bind_int64(stmt.get(), 1, id);
    return sqlite3_step(stmt.get()) == SQLITE_DONE;
}

auto Database::get_course(std::int64_t id) -> std::optional<Course> {
    auto stmt = prepare("SELECT id, name, teacher, credit FROM course WHERE id = ?;");
    sqlite3_bind_int64(stmt.get(), 1, id);
    if (sqlite3_step(stmt.get()) != SQLITE_ROW) return std::nullopt;
    return Course{
        .id = sqlite3_column_int64(stmt.get(), 0),
        .name = reinterpret_cast<const char *>(sqlite3_column_text(stmt.get(), 1)),
        .teacher = reinterpret_cast<const char *>(sqlite3_column_text(stmt.get(), 2)),
        .credit = sqlite3_column_double(stmt.get(), 3),
    };
}

auto Database::get_all_courses() -> std::vector<Course> {
    auto stmt = prepare("SELECT id, name, teacher, credit FROM course ORDER BY id;");
    std::vector<Course> result;
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        result.emplace_back(Course{
            .id = sqlite3_column_int64(stmt.get(), 0),
            .name = reinterpret_cast<const char *>(sqlite3_column_text(stmt.get(), 1)),
            .teacher = reinterpret_cast<const char *>(sqlite3_column_text(stmt.get(), 2)),
            .credit = sqlite3_column_double(stmt.get(), 3),
        });
    }
    return result;
}

// ==================== Grade CRUD ====================

auto Database::insert_grade(const Grade &g) -> std::int64_t {
    auto stmt = prepare("INSERT OR REPLACE INTO grade (student_id, course_id, score, semester) VALUES (?, ?, ?, ?);");
    sqlite3_bind_int64(stmt.get(), 1, g.student_id);
    sqlite3_bind_int64(stmt.get(), 2, g.course_id);
    sqlite3_bind_double(stmt.get(), 3, g.score);
    sqlite3_bind_text(stmt.get(), 4, g.semester.data(), static_cast<int>(g.semester.size()), SQLITE_TRANSIENT);
    if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
        return -1;
    }
    return sqlite3_last_insert_rowid(db_.get());
}

auto Database::update_grade(const Grade &g) -> bool {
    auto stmt = prepare("UPDATE grade SET score = ?, semester = ? WHERE id = ?;");
    sqlite3_bind_double(stmt.get(), 1, g.score);
    sqlite3_bind_text(stmt.get(), 2, g.semester.data(), static_cast<int>(g.semester.size()), SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt.get(), 3, g.id);
    return sqlite3_step(stmt.get()) == SQLITE_DONE;
}

auto Database::delete_grade(std::int64_t id) -> bool {
    auto stmt = prepare("DELETE FROM grade WHERE id = ?;");
    sqlite3_bind_int64(stmt.get(), 1, id);
    return sqlite3_step(stmt.get()) == SQLITE_DONE;
}

auto Database::get_grade(std::int64_t id) -> std::optional<Grade> {
    auto stmt = prepare("SELECT id, student_id, course_id, score, semester FROM grade WHERE id = ?;");
    sqlite3_bind_int64(stmt.get(), 1, id);
    if (sqlite3_step(stmt.get()) != SQLITE_ROW) return std::nullopt;
    return Grade{
        .id = sqlite3_column_int64(stmt.get(), 0),
        .student_id = sqlite3_column_int64(stmt.get(), 1),
        .course_id = sqlite3_column_int64(stmt.get(), 2),
        .score = sqlite3_column_double(stmt.get(), 3),
        .semester = reinterpret_cast<const char *>(sqlite3_column_text(stmt.get(), 4)),
    };
}

auto Database::get_all_grades() -> std::vector<Grade> {
    auto stmt = prepare("SELECT id, student_id, course_id, score, semester FROM grade ORDER BY id;");
    std::vector<Grade> result;
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        result.emplace_back(Grade{
            .id = sqlite3_column_int64(stmt.get(), 0),
            .student_id = sqlite3_column_int64(stmt.get(), 1),
            .course_id = sqlite3_column_int64(stmt.get(), 2),
            .score = sqlite3_column_double(stmt.get(), 3),
            .semester = reinterpret_cast<const char *>(sqlite3_column_text(stmt.get(), 4)),
        });
    }
    return result;
}

// ==================== Cross Query ====================

auto Database::get_courses_for_student(std::int64_t student_id) -> std::vector<StudentCourseGrade> {
    auto sql = std::format(
        "SELECT c.id, c.name, g.score, g.semester "
        "FROM grade g JOIN course c ON g.course_id = c.id "
        "WHERE g.student_id = {} ORDER BY c.name;",
        student_id);
    auto stmt = prepare(sql);
    std::vector<StudentCourseGrade> result;
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        result.emplace_back(StudentCourseGrade{
            .course_id = sqlite3_column_int64(stmt.get(), 0),
            .course_name = reinterpret_cast<const char *>(sqlite3_column_text(stmt.get(), 1)),
            .score = sqlite3_column_double(stmt.get(), 2),
            .semester = reinterpret_cast<const char *>(sqlite3_column_text(stmt.get(), 3)),
        });
    }
    return result;
}

auto Database::get_students_for_course(std::int64_t course_id) -> std::vector<CourseStudentGrade> {
    auto sql = std::format(
        "SELECT s.id, s.name, s.student_no, s.class_name, g.score, g.semester "
        "FROM grade g JOIN student s ON g.student_id = s.id "
        "WHERE g.course_id = {} ORDER BY g.score DESC;",
        course_id);
    auto stmt = prepare(sql);
    std::vector<CourseStudentGrade> result;
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        result.emplace_back(CourseStudentGrade{
            .student_id = sqlite3_column_int64(stmt.get(), 0),
            .student_name = reinterpret_cast<const char *>(sqlite3_column_text(stmt.get(), 1)),
            .student_no = reinterpret_cast<const char *>(sqlite3_column_text(stmt.get(), 2)),
            .class_name = reinterpret_cast<const char *>(sqlite3_column_text(stmt.get(), 3)),
            .score = sqlite3_column_double(stmt.get(), 4),
            .semester = reinterpret_cast<const char *>(sqlite3_column_text(stmt.get(), 5)),
        });
    }
    return result;
}

// ==================== Statistics ====================

auto Database::get_course_statistics() -> std::vector<CourseStats> {
    auto stmt = prepare(
        "SELECT c.id, c.name, "
        "       COUNT(g.id), "
        "       ROUND(AVG(g.score), 1), "
        "       ROUND(MAX(g.score), 1), "
        "       ROUND(MIN(g.score), 1), "
        "       ROUND(SUM(CASE WHEN g.score >= 60.0 THEN 1 ELSE 0 END) * 100.0 / COUNT(g.id), 1) "
        "FROM course c "
        "LEFT JOIN grade g ON c.id = g.course_id "
        "GROUP BY c.id "
        "ORDER BY c.name;");
    std::vector<CourseStats> result;
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        result.push_back({
            .course_id = sqlite3_column_int64(stmt.get(), 0),
            .course_name = reinterpret_cast<const char *>(sqlite3_column_text(stmt.get(), 1)),
            .student_count = sqlite3_column_int(stmt.get(), 2),
            .avg_score = sqlite3_column_double(stmt.get(), 3),
            .max_score = sqlite3_column_double(stmt.get(), 4),
            .min_score = sqlite3_column_double(stmt.get(), 5),
            .pass_rate = sqlite3_column_double(stmt.get(), 6),
        });
    }
    return result;
}

auto Database::get_student_ranking() -> std::vector<StudentRanking> {
    auto stmt = prepare(
        "SELECT s.id, s.name, s.student_no, s.class_name, "
        "       ROUND(AVG(g.score), 1), COUNT(g.id) "
        "FROM student s "
        "JOIN grade g ON s.id = g.student_id "
        "GROUP BY s.id "
        "ORDER BY AVG(g.score) DESC;");
    std::vector<StudentRanking> result;
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        result.push_back({
            .student_id = sqlite3_column_int64(stmt.get(), 0),
            .student_name = reinterpret_cast<const char *>(sqlite3_column_text(stmt.get(), 1)),
            .student_no = reinterpret_cast<const char *>(sqlite3_column_text(stmt.get(), 2)),
            .class_name = reinterpret_cast<const char *>(sqlite3_column_text(stmt.get(), 3)),
            .avg_score = sqlite3_column_double(stmt.get(), 4),
            .course_count = sqlite3_column_int(stmt.get(), 5),
        });
    }
    return result;
}
