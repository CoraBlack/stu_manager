#include "course_screen.h"

#include <format>
#include <string>
#include <vector>

#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"

enum class CourseMode { kView, kAdd, kEdit };

auto course_screen(Database &db) -> ftxui::Component {
    using namespace ftxui;

    auto mode = CourseMode::kView;
    auto courses = db.get_all_courses();
    int selected = 0;

    std::string input_name;
    std::string input_teacher;
    std::string input_credit;
    std::string status_msg;

    auto name_input = Input(&input_name, "课程名称");
    auto teacher_input = Input(&input_teacher, "授课教师");
    auto credit_input = Input(&input_credit, "学分");

    auto save_btn = Button("保存", [&] {
        if (input_name.empty()) {
            status_msg = "课程名称不能为空！";
            return;
        }
        auto credit = input_credit.empty() ? 0.0 : std::stod(input_credit);
        if (mode == CourseMode::kAdd) {
            Course c{.name = input_name, .teacher = input_teacher, .credit = credit};
            if (db.insert_course(c) < 0) {
                status_msg = "添加失败";
            } else {
                status_msg = "添加成功";
                courses = db.get_all_courses();
                mode = CourseMode::kView;
            }
        } else {
            if (selected >= 0 && selected < static_cast<int>(courses.size())) {
                auto &c = courses[selected];
                c.name = input_name;
                c.teacher = input_teacher;
                c.credit = credit;
                if (db.update_course(c)) {
                    status_msg = "修改成功";
                    courses = db.get_all_courses();
                    mode = CourseMode::kView;
                } else {
                    status_msg = "修改失败";
                }
            }
        }
    });

    auto cancel_btn = Button("取消", [&] {
        mode = CourseMode::kView;
        status_msg.clear();
    });

    auto form_container = Container::Vertical({name_input, teacher_input, credit_input, save_btn, cancel_btn});

    auto render_table = [&] {
        Elements header = {
            text(" ID  ") | bold,
            separator(),
            text(" 课程名称      ") | bold,
            separator(),
            text(" 授课教师      ") | bold,
            separator(),
            text(" 学分  ") | bold,
        };
        Elements rows;
        for (int i = 0; i < static_cast<int>(courses.size()); ++i) {
            auto &c = courses[i];
            auto style = (i == selected) ? inverted : nothing;
            auto prefix = (i == selected) ? ">" : " ";
            rows.push_back(hbox({
                text(std::format("{} {:<4}", prefix, c.id)) | style,
                separator(),
                text(std::format(" {:<14}", c.name)) | style,
                separator(),
                text(std::format(" {:<14}", c.teacher)) | style,
                separator(),
                text(std::format(" {:<6.1f}", c.credit)) | style,
            }));
        }
        return vbox({
            hbox(header),
            separator(),
            vbox(rows) | frame | size(HEIGHT, LESS_THAN, 16),
        });
    };

    auto render_form = [&] {
        return vbox({
            text(mode == CourseMode::kAdd ? "  添加课程" : "  编辑课程") | bold,
            separator(),
            hbox({text("  名称: "), name_input->Render()}),
            hbox({text("  教师: "), teacher_input->Render()}),
            hbox({text("  学分: "), credit_input->Render()}),
            text(""),
            hbox({save_btn->Render(), text("  "), cancel_btn->Render()}),
        }) | border;
    };

    auto main_component = Renderer(form_container, [&] {
        if (mode == CourseMode::kView) {
            return vbox({
                text("  课程信息管理") | bold,
                separator(),
                render_table(),
                text(""),
                hbox({
                    text("  a:添加  e:编辑  d:删除  Esc:返回") | dim,
                    text("  "),
                    text(status_msg) | color(Color::Green),
                }),
            }) | border;
        }
        return vbox({
            text("  课程信息管理") | bold,
            separator(),
            render_form(),
            text(""),
            text("  " + status_msg) | color(Color::Red),
        }) | border;
    });

    main_component |= CatchEvent([&](Event event) {
        if (mode == CourseMode::kView) {
            if (event == Event::Character('a')) {
                mode = CourseMode::kAdd;
                input_name.clear();
                input_teacher.clear();
                input_credit.clear();
                status_msg.clear();
                return true;
            }
            if ((event == Event::Character('e') || event == Event::Return) && !courses.empty()) {
                mode = CourseMode::kEdit;
                auto &c = courses[selected];
                input_name = c.name;
                input_teacher = c.teacher;
                input_credit = std::format("{:.1f}", c.credit);
                status_msg.clear();
                return true;
            }
            if (event == Event::Character('d') && !courses.empty()) {
                if (db.delete_course(courses[selected].id)) {
                    status_msg = "删除成功";
                    courses = db.get_all_courses();
                    if (selected >= static_cast<int>(courses.size())) selected = 0;
                } else {
                    status_msg = "删除失败";
                }
                return true;
            }
            if (event == Event::ArrowUp && selected > 0) {
                --selected;
                return true;
            }
            if (event == Event::ArrowDown && selected < static_cast<int>(courses.size()) - 1) {
                ++selected;
                return true;
            }
            if (event == Event::Character('j') && selected < static_cast<int>(courses.size()) - 1) {
                ++selected;
                return true;
            }
            if (event == Event::Character('k') && selected > 0) {
                --selected;
                return true;
            }
        } else {
            if (event == Event::Escape) {
                mode = CourseMode::kView;
                status_msg.clear();
                return true;
            }
        }
        return false;
    });

    return main_component;
}
