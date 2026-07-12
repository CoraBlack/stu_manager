#include "grade_screen.h"

#include <format>
#include <string>
#include <vector>

#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"

enum class GradeMode { kView, kAdd, kEdit };

auto grade_screen(Database &db) -> ftxui::Component {
    using namespace ftxui;

    auto mode = GradeMode::kView;
    auto grades = db.get_all_grades();
    auto students = db.get_all_students();
    auto courses = db.get_all_courses();
    int selected = 0;
    int selected_student = 0;
    int selected_course = 0;

    std::string input_score;
    std::string input_semester;
    std::string status_msg;

    auto score_input = Input(&input_score, "分数 (0-100)");
    auto semester_input = Input(&input_semester, "学期 (如: 2024-2025-1)");

    auto save_btn = Button("保存", [&] {
        if (students.empty() || courses.empty()) {
            status_msg = "请先添加学生和课程！";
            return;
        }
        if (input_score.empty()) {
            status_msg = "请输入分数！";
            return;
        }
        auto score = std::stod(input_score);
        if (score < 0 || score > 100) {
            status_msg = "分数范围 0-100！";
            return;
        }
        if (mode == GradeMode::kAdd) {
            Grade g{.student_id = students[selected_student].id,
                    .course_id = courses[selected_course].id,
                    .score = score,
                    .semester = input_semester};
            if (db.insert_grade(g) < 0) {
                status_msg = "添加失败";
            } else {
                status_msg = "添加成功";
                grades = db.get_all_grades();
                mode = GradeMode::kView;
            }
        } else {
            if (selected >= 0 && selected < static_cast<int>(grades.size())) {
                auto &g = grades[selected];
                g.score = score;
                g.semester = input_semester;
                if (db.update_grade(g)) {
                    status_msg = "修改成功";
                    grades = db.get_all_grades();
                    mode = GradeMode::kView;
                } else {
                    status_msg = "修改失败";
                }
            }
        }
    });

    auto cancel_btn = Button("取消", [&] {
        mode = GradeMode::kView;
        status_msg.clear();
    });

    auto form_container = Container::Vertical({score_input, semester_input, save_btn, cancel_btn});

    auto get_student_name = [&](std::int64_t id) -> std::string {
        for (auto &s : students) {
            if (s.id == id) return s.name;
        }
        return "未知";
    };
    auto get_course_name = [&](std::int64_t id) -> std::string {
        for (auto &c : courses) {
            if (c.id == id) return c.name;
        }
        return "未知";
    };

    auto render_table = [&] {
        Elements header = {
            text(" ID  ") | bold,     separator(),        text(" 学生     ") | bold,
            separator(),             text(" 课程        ") | bold, separator(),
            text(" 成绩  ") | bold,  separator(),        text(" 学期           ") | bold,
        };
        Elements rows;
        for (int i = 0; i < static_cast<int>(grades.size()); ++i) {
            auto &g = grades[i];
            auto style = (i == selected) ? inverted : nothing;
            auto prefix = (i == selected) ? ">" : " ";
            rows.push_back(hbox({
                text(std::format("{} {:<4}", prefix, g.id)) | style,
                separator(),
                text(std::format(" {:<8}", get_student_name(g.student_id))) | style,
                separator(),
                text(std::format(" {:<12}", get_course_name(g.course_id))) | style,
                separator(),
                text(std::format(" {:<6.1f}", g.score)) | style,
                separator(),
                text(std::format(" {:<14}", g.semester)) | style,
            }));
        }
        return vbox({
            hbox(header),
            separator(),
            vbox(rows) | frame | size(HEIGHT, LESS_THAN, 14),
        });
    };

    auto render_student_selector = [&] {
        Elements items;
        for (int i = 0; i < static_cast<int>(students.size()); ++i) {
            auto prefix = (i == selected_student) ? "> " : "  ";
            auto s = (i == selected_student) ? inverted : nothing;
            items.push_back(text(std::format("{}{} ({})", prefix, students[i].name, students[i].student_no)) | s);
        }
        return vbox(std::move(items));
    };

    auto render_course_selector = [&] {
        Elements items;
        for (int i = 0; i < static_cast<int>(courses.size()); ++i) {
            auto prefix = (i == selected_course) ? "> " : "  ";
            auto s = (i == selected_course) ? inverted : nothing;
            items.push_back(text(std::format("{}{}", prefix, courses[i].name)) | s);
        }
        return vbox(std::move(items));
    };

    auto render_form = [&] {
        return vbox({
            text(mode == GradeMode::kAdd ? "  录入成绩" : "  编辑成绩") | bold,
            separator(),
            hbox({
                vbox({text(" 选择学生:") | bold, render_student_selector() | border | size(WIDTH, GREATER_THAN, 22),
                      text("  ↑↓ 选择") | dim}),
                separator(),
                vbox({text(" 选择课程:") | bold, render_course_selector() | border | size(WIDTH, GREATER_THAN, 22),
                      text("  ↑↓ 选择") | dim}),
            }),
            separator(),
            hbox({text("  分数: "), score_input->Render()}),
            hbox({text("  学期: "), semester_input->Render()}),
            text(""),
            hbox({save_btn->Render(), text("  "), cancel_btn->Render()}),
        }) | border;
    };

    auto main_component = Renderer(form_container, [&] {
        if (mode == GradeMode::kView) {
            return vbox({
                text("  成绩录入与管理") | bold,
                separator(),
                render_table(),
                text(""),
                hbox({
                    text("  a:录入  e:编辑  d:删除  Esc:返回") | dim,
                    text("  "),
                    text(status_msg) | color(Color::Green),
                }),
            }) | border;
        }
        return vbox({
            text("  成绩录入与管理") | bold,
            separator(),
            render_form(),
            text(""),
            text("  " + status_msg) | color(Color::Red),
        }) | border;
    });

    main_component |= CatchEvent([&](Event event) {
        if (mode == GradeMode::kView) {
            if (event == Event::Character('a')) {
                if (students.empty() || courses.empty()) {
                    status_msg = "请先在学生/课程管理中录入数据！";
                    return true;
                }
                mode = GradeMode::kAdd;
                input_score.clear();
                input_semester.clear();
                selected_student = 0;
                selected_course = 0;
                students = db.get_all_students();
                courses = db.get_all_courses();
                status_msg.clear();
                return true;
            }
            if ((event == Event::Character('e') || event == Event::Return) && !grades.empty()) {
                mode = GradeMode::kEdit;
                auto &g = grades[selected];
                input_score = std::format("{:.1f}", g.score);
                input_semester = g.semester;
                students = db.get_all_students();
                courses = db.get_all_courses();
                status_msg.clear();
                return true;
            }
            if (event == Event::Character('d') && !grades.empty()) {
                if (db.delete_grade(grades[selected].id)) {
                    status_msg = "删除成功";
                    grades = db.get_all_grades();
                    if (selected >= static_cast<int>(grades.size())) selected = 0;
                } else {
                    status_msg = "删除失败";
                }
                return true;
            }
            if (event == Event::ArrowUp && selected > 0) {
                --selected;
                return true;
            }
            if (event == Event::ArrowDown && selected < static_cast<int>(grades.size()) - 1) {
                ++selected;
                return true;
            }
            if (event == Event::Character('j') && selected < static_cast<int>(grades.size()) - 1) {
                ++selected;
                return true;
            }
            if (event == Event::Character('k') && selected > 0) {
                --selected;
                return true;
            }
        } else {
            if (event == Event::ArrowUp) {
                if (selected_student > 0) {
                    --selected_student;
                    return true;
                }
                if (selected_course > 0) {
                    --selected_course;
                    return true;
                }
                return false;
            }
            if (event == Event::ArrowDown) {
                if (selected_student < static_cast<int>(students.size()) - 1) {
                    ++selected_student;
                    return true;
                }
                if (selected_course < static_cast<int>(courses.size()) - 1) {
                    ++selected_course;
                    return true;
                }
                return false;
            }
            if (event == Event::Escape) {
                mode = GradeMode::kView;
                status_msg.clear();
                return true;
            }
        }
        return false;
    });

    return main_component;
}
