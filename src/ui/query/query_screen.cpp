#include "ui/query/query_screen.h"

#include <format>
#include <memory>
#include <string>
#include <vector>

#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"

auto query_screen(Database &db, std::function<void()> on_back) -> ftxui::Component {
    using namespace ftxui;

    struct State {
        std::vector<Student> students;
        std::vector<Course> courses;
        int query_type = 0;
        int selected_student = 0;
        int selected_course = 0;
        std::string status_msg;
    };
    auto s = std::make_shared<State>();
    s->students = db.get_all_students();
    s->courses = db.get_all_courses();

    auto render_student_list = [s] {
        Elements items;
        for (int i = 0; i < static_cast<int>(s->students.size()); ++i) {
            auto style = (i == s->selected_student) ? inverted : nothing;
            auto prefix = (i == s->selected_student) ? ">" : " ";
            items.push_back(
                text(std::format("{} {} ({}) {}", prefix, s->students[i].name, s->students[i].student_no,
                                 s->students[i].class_name)) |
                style);
        }
        return vbox(std::move(items));
    };

    auto render_course_list = [s] {
        Elements items;
        for (int i = 0; i < static_cast<int>(s->courses.size()); ++i) {
            auto style = (i == s->selected_course) ? inverted : nothing;
            auto prefix = (i == s->selected_course) ? ">" : " ";
            items.push_back(
                text(std::format("{} {} ({})", prefix, s->courses[i].name, s->courses[i].teacher)) | style);
        }
        return vbox(std::move(items));
    };

    auto render_student_query = [&db, s] {
        if (s->students.empty()) return text("  暂无学生数据") | dim | center;
        auto &stu = s->students[s->selected_student];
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
        }) | border;
    };

    auto render_course_query = [&db, s] {
        if (s->courses.empty()) return text("  暂无课程数据") | dim | center;
        auto result = db.get_students_for_course(s->courses[s->selected_course].id);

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
        }) | border;
    };

    auto main_component = Renderer([s, render_student_list, render_course_list, render_student_query,
                                   render_course_query] {
        auto tabs = hbox({
            text((s->query_type == 0) ? " [按学生查]" : "  按学生查  ") | (s->query_type == 0 ? bold : nothing),
            text((s->query_type == 1) ? " [按课程查]" : "  按课程查  ") | (s->query_type == 1 ? bold : nothing),
        });

        Element left_panel;
        if (s->query_type == 0) {
            left_panel = vbox({
                text(" 学生列表") | bold,
                render_student_list() | frame | size(HEIGHT, LESS_THAN, 14),
                separator(),
                text("  ↑↓ 选择  Tab 切换查询类型") | dim,
                text(""),
                text("  " + std::format("当前: {} ({}) {}",
                                      s->students.empty() ? "无" : s->students[s->selected_student].name.c_str(),
                                      s->students.empty() ? "" : s->students[s->selected_student].student_no.c_str(),
                                      s->students.empty() ? "" : s->students[s->selected_student].class_name.c_str())) |
                    bold,
            }) | border | size(WIDTH, GREATER_THAN, 30);
        } else {
            left_panel = vbox({
                text(" 课程列表") | bold,
                render_course_list() | frame | size(HEIGHT, LESS_THAN, 14),
                separator(),
                text("  ↑↓ 选择  Tab 切换查询类型") | dim,
                text(""),
                text("  " + std::format("当前: {} ({})",
                                      s->courses.empty() ? "无" : s->courses[s->selected_course].name.c_str(),
                                      s->courses.empty() ? "" : s->courses[s->selected_course].teacher.c_str())) |
                    bold,
            }) | border | size(WIDTH, GREATER_THAN, 30);
        }

        return vbox({
            text("  交叉查询") | bold,
            separator(),
            tabs,
            separator(),
            hbox({
                left_panel,
                separator(),
                vbox({
                    text((s->query_type == 0) ? " 该学生的课程成绩" : " 该课程的学生成绩") | bold,
                    separator(),
                    (s->query_type == 0) ? render_student_query() : render_course_query(),
                }),
            }),
            text(""),
            text("  Esc:返回  " + s->status_msg) | dim,
        }) | border;
    });

    main_component |= CatchEvent([s, on_back](Event event) {
        if (event == Event::Escape) { on_back(); return true; }
        if (event == Event::Tab) {
            s->query_type = 1 - s->query_type;
            s->status_msg.clear();
            return true;
        }
        if (event == Event::ArrowUp) {
            if (s->query_type == 0 && s->selected_student > 0) {
                --s->selected_student;
                return true;
            }
            if (s->query_type == 1 && s->selected_course > 0) {
                --s->selected_course;
                return true;
            }
            return false;
        }
        if (event == Event::ArrowDown) {
            if (s->query_type == 0 && s->selected_student < static_cast<int>(s->students.size()) - 1) {
                ++s->selected_student;
                return true;
            }
            if (s->query_type == 1 && s->selected_course < static_cast<int>(s->courses.size()) - 1) {
                ++s->selected_course;
                return true;
            }
            return false;
        }
        return false;
    });

    return main_component;
}
