#include "query_screen.h"

#include <format>
#include <string>
#include <vector>

#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"

auto query_screen(Database &db) -> ftxui::Component {
    using namespace ftxui;

    auto students = db.get_all_students();
    auto courses = db.get_all_courses();

    int query_type = 0;
    int selected_student = 0;
    int selected_course = 0;
    std::string status_msg;

    auto render_student_list = [&] {
        Elements items;
        for (int i = 0; i < static_cast<int>(students.size()); ++i) {
            auto style = (i == selected_student) ? inverted : nothing;
            auto prefix = (i == selected_student) ? ">" : " ";
            items.push_back(
                text(std::format("{} {} ({}) {}", prefix, students[i].name, students[i].student_no, students[i].class_name)) | style);
        }
        return vbox(std::move(items));
    };

    auto render_course_list = [&] {
        Elements items;
        for (int i = 0; i < static_cast<int>(courses.size()); ++i) {
            auto style = (i == selected_course) ? inverted : nothing;
            auto prefix = (i == selected_course) ? ">" : " ";
            items.push_back(text(std::format("{} {} ({})", prefix, courses[i].name, courses[i].teacher)) | style);
        }
        return vbox(std::move(items));
    };

    auto render_student_query = [&] {
        if (students.empty()) return text("  暂无学生数据") | dim | center;
        auto &stu = students[selected_student];
        auto result = db.get_courses_for_student(stu.id);

        Elements header = {text(" 课程名称          ") | bold, separator(), text(" 成绩  ") | bold, separator(),
                           text(" 学期           ") | bold};
        Elements rows;
        for (auto &r : result) {
            rows.push_back(hbox({
                text(std::format(" {:<18}", r.course_name)),
                separator(),
                text(std::format(" {:<6.1f}", r.score)),
                separator(),
                text(std::format(" {:<14}", r.semester)),
            }));
        }
        return vbox({
            hbox(header),
            separator(),
            vbox(rows) | frame | size(HEIGHT, LESS_THAN, 12),
        });
    };

    auto render_course_query = [&] {
        if (courses.empty()) return text("  暂无课程数据") | dim | center;
        auto result = db.get_students_for_course(courses[selected_course].id);

        Elements header = {text(" 姓名      ") | bold,  separator(), text(" 学号        ") | bold,
                           separator(),                 text(" 班级    ") | bold, separator(),
                           text(" 成绩  ") | bold,      separator(), text(" 学期           ") | bold};
        Elements rows;
        for (auto &r : result) {
            rows.push_back(hbox({
                text(std::format(" {:<10}", r.student_name)),
                separator(),
                text(std::format(" {:<12}", r.student_no)),
                separator(),
                text(std::format(" {:<8}", r.class_name)),
                separator(),
                text(std::format(" {:<6.1f}", r.score)),
                separator(),
                text(std::format(" {:<14}", r.semester)),
            }));
        }
        return vbox({
            hbox(header),
            separator(),
            vbox(rows) | frame | size(HEIGHT, LESS_THAN, 12),
        });
    };

    auto main_component = Renderer([&] {
        auto tabs = hbox({
            text((query_type == 0) ? " [按学生查]" : "  按学生查  ") | (query_type == 0 ? bold : nothing),
            text((query_type == 1) ? " [按课程查]" : "  按课程查  ") | (query_type == 1 ? bold : nothing),
        });

        Element left_panel;
        if (query_type == 0) {
            left_panel = vbox({
                text(" 学生列表") | bold,
                render_student_list() | border | size(WIDTH, GREATER_THAN, 30) | frame | size(HEIGHT, LESS_THAN, 16),
                text("  ↑↓ 选择  Enter 切换查询类型") | dim,
                text(""),
                text("  " + std::format("当前: {} ({}) {}", students.empty() ? "无" : students[selected_student].name.c_str(),
                                      students.empty() ? "" : students[selected_student].student_no.c_str(),
                                      students.empty() ? "" : students[selected_student].class_name.c_str())) |
                    bold,
            });
        } else {
            left_panel = vbox({
                text(" 课程列表") | bold,
                render_course_list() | border | size(WIDTH, GREATER_THAN, 30) | frame | size(HEIGHT, LESS_THAN, 16),
                text("  ↑↓ 选择  Enter 切换查询类型") | dim,
                text(""),
                text("  " + std::format("当前: {} ({})", courses.empty() ? "无" : courses[selected_course].name.c_str(),
                                      courses.empty() ? "" : courses[selected_course].teacher.c_str())) |
                    bold,
            });
        }

        return vbox({
            text("  交叉查询") | bold,
            separator(),
            tabs,
            separator(),
            hbox({
                left_panel | size(WIDTH, GREATER_THAN, 36),
                separator(),
                vbox({
                    text((query_type == 0) ? " 该学生的课程成绩" : " 该课程的学生成绩") | bold,
                    separator(),
                    (query_type == 0) ? render_student_query() : render_course_query(),
                }) | flex,
            }),
            text(""),
            text("  Esc:返回  " + status_msg) | dim,
        }) | border;
    });

    main_component |= CatchEvent([&](Event event) {
        if (event == Event::Return) {
            query_type = 1 - query_type;
            status_msg.clear();
            return true;
        }
        if (event == Event::ArrowUp) {
            if (query_type == 0 && selected_student > 0) {
                --selected_student;
                return true;
            }
            if (query_type == 1 && selected_course > 0) {
                --selected_course;
                return true;
            }
            return false;
        }
        if (event == Event::ArrowDown) {
            if (query_type == 0 && selected_student < static_cast<int>(students.size()) - 1) {
                ++selected_student;
                return true;
            }
            if (query_type == 1 && selected_course < static_cast<int>(courses.size()) - 1) {
                ++selected_course;
                return true;
            }
            return false;
        }
        return false;
    });

    return main_component;
}
