#include "grade_screen.h"

#include <format>
#include <memory>
#include <string>
#include <vector>

#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"

enum class GradeMode { kView, kAdd, kEdit };

auto grade_screen(Database &db, std::function<void()> on_back) -> ftxui::Component {
    using namespace ftxui;

    struct State {
        GradeMode mode = GradeMode::kView;
        std::vector<Grade> grades;
        std::vector<Student> students;
        std::vector<Course> courses;
        int selected = 0;
        int selected_student = 0;
        int selected_course = 0;
        int form_focus = 0;
        int input_sub_focus = 0;
        std::string input_score;
        std::string input_semester;
        std::string status_msg;
    };
    auto s = std::make_shared<State>();
    s->grades = db.get_all_grades();
    s->students = db.get_all_students();
    s->courses = db.get_all_courses();

    auto score_input = Input(&s->input_score, "分数 (0-100)");
    auto semester_input = Input(&s->input_semester, "学期 (如: 2024-2025-1)");

    auto save_btn = Button("保存", [&db, s] {
        if (s->students.empty() || s->courses.empty()) {
            s->status_msg = "请先添加学生和课程！";
            return;
        }
        if (s->input_score.empty()) {
            s->status_msg = "请输入分数！";
            return;
        }
        auto score = std::stod(s->input_score);
        if (score < 0 || score > 100) {
            s->status_msg = "分数范围 0-100！";
            return;
        }
        if (s->mode == GradeMode::kAdd) {
            Grade g{.student_id = s->students[s->selected_student].id,
                    .course_id = s->courses[s->selected_course].id,
                    .score = score,
                    .semester = s->input_semester};
            if (db.insert_grade(g) < 0) {
                s->status_msg = "添加失败";
            } else {
                s->status_msg = "添加成功";
                s->grades = db.get_all_grades();
                s->mode = GradeMode::kView;
            }
        } else {
            if (s->selected >= 0 && s->selected < static_cast<int>(s->grades.size())) {
                auto &g = s->grades[s->selected];
                g.score = score;
                g.semester = s->input_semester;
                if (db.update_grade(g)) {
                    s->status_msg = "修改成功";
                    s->grades = db.get_all_grades();
                    s->mode = GradeMode::kView;
                } else {
                    s->status_msg = "修改失败";
                }
            }
        }
    });

    auto cancel_btn = Button("取消", [s] {
        s->mode = GradeMode::kView;
        s->selected = 0;
        s->status_msg.clear();
    });

    auto form_container = Container::Vertical({score_input, semester_input, save_btn, cancel_btn}, &s->input_sub_focus);

    auto get_student_name = [s](std::int64_t id) -> std::string {
        for (auto &stu : s->students) {
            if (stu.id == id) return stu.name;
        }
        return "未知";
    };
    auto get_course_name = [s](std::int64_t id) -> std::string {
        for (auto &c : s->courses) {
            if (c.id == id) return c.name;
        }
        return "未知";
    };

    auto render_table = [s, get_student_name, get_course_name] {
        Elements header = {
            text(" ID  ") | bold,     separator(),        text(" 学生     ") | bold,
            separator(),             text(" 课程        ") | bold, separator(),
            text(" 成绩  ") | bold,  separator(),        text(" 学期           ") | bold,
        };
        Elements rows;
        for (int i = 0; i < static_cast<int>(s->grades.size()); ++i) {
            auto &g = s->grades[i];
            auto style = (i == s->selected) ? inverted : nothing;
            auto prefix = (i == s->selected) ? ">" : " ";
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

    auto render_student_selector = [s] {
        Elements items;
        for (int i = 0; i < static_cast<int>(s->students.size()); ++i) {
            auto prefix = (i == s->selected_student) ? "> " : "  ";
            auto style = (i == s->selected_student) ? inverted : nothing;
            items.push_back(text(std::format("{}{} ({})", prefix, s->students[i].name, s->students[i].student_no)) | style);
        }
        return vbox(std::move(items));
    };

    auto render_course_selector = [s] {
        Elements items;
        for (int i = 0; i < static_cast<int>(s->courses.size()); ++i) {
            auto prefix = (i == s->selected_course) ? "> " : "  ";
            auto style = (i == s->selected_course) ? inverted : nothing;
            items.push_back(text(std::format("{}{}", prefix, s->courses[i].name)) | style);
        }
        return vbox(std::move(items));
    };

    auto render_form = [s, render_student_selector, render_course_selector, score_input, semester_input, save_btn,
                        cancel_btn] {
        auto r = s->form_focus;
        auto sf = s->input_sub_focus;
        return vbox({
            text(s->mode == GradeMode::kAdd ? "  录入成绩" : "  编辑成绩") | bold,
            separator(),
            hbox({
                vbox({text(" 选择学生:") | (r == 0 ? bold | color(Color::Cyan) : nothing),
                      render_student_selector() | border | (r == 0 ? color(Color::Cyan) : nothing) | size(WIDTH, GREATER_THAN, 22),
                      text("  ↑↓ 选择  Tab 切换") | (r == 0 ? bold : dim)}),
                separator(),
                vbox({text(" 选择课程:") | (r == 1 ? bold | color(Color::Cyan) : nothing),
                      render_course_selector() | border | (r == 1 ? color(Color::Cyan) : nothing) | size(WIDTH, GREATER_THAN, 22),
                      text("  ↑↓ 选择  Tab 切换") | (r == 1 ? bold : dim)}),
            }),
            separator(),
            hbox({text("  分数: ") | (r == 2 && sf == 0 ? bold | color(Color::Cyan) : (r == 2 ? dim : nothing)),
                  score_input->Render() | (r == 2 && sf == 0 ? border | color(Color::Cyan) : (r == 2 ? dim : nothing))}),
            hbox({text("  学期: ") | (r == 2 && sf == 1 ? bold | color(Color::Cyan) : (r == 2 ? dim : nothing)),
                  semester_input->Render() | (r == 2 && sf == 1 ? border | color(Color::Cyan) : (r == 2 ? dim : nothing))}),
            text(""),
            hbox({(r == 3 ? text(" ") | inverted : text(" ")),
                  save_btn->Render() | (r == 3 ? inverted : nothing),
                  text("  "),
                  (r == 4 ? text(" ") | inverted : text(" ")),
                  cancel_btn->Render() | (r == 4 ? inverted : nothing)}),
        }) | border;
    };

    auto main_component = Renderer(form_container, [s, render_table, render_form] {
        if (s->mode == GradeMode::kView) {
            return vbox({
                text("  成绩录入与管理") | bold,
                separator(),
                render_table(),
                text(""),
                hbox({
                    text("  a:录入  e:编辑  d:删除  Esc:返回") | dim,
                    text("  "),
                    text(s->status_msg) | color(Color::Green),
                }),
            }) | border;
        }
        return vbox({
            text("  成绩录入与管理") | bold,
            separator(),
            render_form(),
            text(""),
            text("  " + s->status_msg) | color(Color::Red),
        }) | border;
    });

    main_component |= CatchEvent([&db, s, score_input, semester_input, save_btn, cancel_btn, on_back](Event event) {
        if (s->mode == GradeMode::kView) {
            if (event == Event::Escape) { on_back(); return true; }
            if (event == Event::Character('a')) {
                if (s->students.empty() || s->courses.empty()) {
                    s->status_msg = "请先在学生/课程管理中录入数据！";
                    return true;
                }
                s->mode = GradeMode::kAdd;
                s->input_score.clear();
                s->input_semester.clear();
                s->selected_student = 0;
                s->selected_course = 0;
                s->form_focus = 0;
                s->input_sub_focus = 0;
                s->students = db.get_all_students();
                s->courses = db.get_all_courses();
                s->status_msg.clear();
                return true;
            }
            if ((event == Event::Character('e') || event == Event::Return) && !s->grades.empty()) {
                s->mode = GradeMode::kEdit;
                auto &g = s->grades[s->selected];
                s->input_score = std::format("{:.1f}", g.score);
                s->input_semester = g.semester;
                s->form_focus = 0;
                s->input_sub_focus = 0;
                s->students = db.get_all_students();
                s->courses = db.get_all_courses();
                s->status_msg.clear();
                return true;
            }
            if (event == Event::Character('d') && !s->grades.empty()) {
                if (db.delete_grade(s->grades[s->selected].id)) {
                    s->status_msg = "删除成功";
                    s->grades = db.get_all_grades();
                    if (s->selected >= static_cast<int>(s->grades.size())) s->selected = 0;
                } else {
                    s->status_msg = "删除失败";
                }
                return true;
            }
            if (event == Event::ArrowUp && s->selected > 0) {
                --s->selected;
                return true;
            }
            if (event == Event::ArrowDown && s->selected < static_cast<int>(s->grades.size()) - 1) {
                ++s->selected;
                return true;
            }
            if (event == Event::Character('j') && s->selected < static_cast<int>(s->grades.size()) - 1) {
                ++s->selected;
                return true;
            }
            if (event == Event::Character('k') && s->selected > 0) {
                --s->selected;
                return true;
            }
        } else {
            if (event == Event::Tab) {
                s->form_focus = (s->form_focus + 1) % 5;
                return true;
            }
            if (event == Event::ArrowUp) {
                if (s->form_focus == 0 && s->selected_student > 0) {
                    --s->selected_student;
                    return true;
                }
                if (s->form_focus == 1 && s->selected_course > 0) {
                    --s->selected_course;
                    return true;
                }
                if (s->form_focus == 2) {
                    if (s->input_sub_focus == 1) { s->input_sub_focus = 0; return true; }
                    s->form_focus = 1;
                    return true;
                }
                s->form_focus = (s->form_focus + 4) % 5;
                return true;
            }
            if (event == Event::ArrowDown) {
                if (s->form_focus == 0 && s->selected_student < static_cast<int>(s->students.size()) - 1) {
                    ++s->selected_student;
                    return true;
                }
                if (s->form_focus == 1 && s->selected_course < static_cast<int>(s->courses.size()) - 1) {
                    ++s->selected_course;
                    return true;
                }
                if (s->form_focus == 2) {
                    if (s->input_sub_focus == 0) { s->input_sub_focus = 1; return true; }
                    s->form_focus = 3;
                    return true;
                }
                s->form_focus = (s->form_focus + 1) % 5;
                return true;
            }
            if (event == Event::Return) {
                if (s->form_focus == 3) return save_btn->OnEvent(event);
                if (s->form_focus == 4) return cancel_btn->OnEvent(event);
            }
            if (event == Event::Escape) {
                s->mode = GradeMode::kView;
                s->selected = 0;
                s->form_focus = 0;
                s->input_sub_focus = 0;
                s->status_msg.clear();
                return true;
            }
            if (s->form_focus == 2) return false;
        }
        return false;
    });

    return main_component;
}
