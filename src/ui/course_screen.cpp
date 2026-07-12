#include "course_screen.h"

#include <format>
#include <memory>
#include <string>
#include <vector>

#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"

enum class CourseMode { kView, kAdd, kEdit };

auto course_screen(Database &db, std::function<void()> on_back) -> ftxui::Component {
    using namespace ftxui;

    struct State {
        CourseMode mode = CourseMode::kView;
        std::vector<Course> courses;
        int selected = 0;
        std::string input_name;
        std::string input_teacher;
        std::string input_credit;
        std::string status_msg;
    };
    auto s = std::make_shared<State>();
    s->courses = db.get_all_courses();

    auto name_input = Input(&s->input_name, "课程名称");
    auto teacher_input = Input(&s->input_teacher, "授课教师");
    auto credit_input = Input(&s->input_credit, "学分");

    auto save_btn = Button("保存", [&db, s] {
        if (s->input_name.empty()) {
            s->status_msg = "课程名称不能为空！";
            return;
        }
        auto credit = s->input_credit.empty() ? 0.0 : std::stod(s->input_credit);
        if (s->mode == CourseMode::kAdd) {
            Course c{.name = s->input_name, .teacher = s->input_teacher, .credit = credit};
            if (db.insert_course(c) < 0) {
                s->status_msg = "添加失败";
            } else {
                s->status_msg = "添加成功";
                s->courses = db.get_all_courses();
                s->mode = CourseMode::kView;
            }
        } else {
            if (s->selected >= 0 && s->selected < static_cast<int>(s->courses.size())) {
                auto &c = s->courses[s->selected];
                c.name = s->input_name;
                c.teacher = s->input_teacher;
                c.credit = credit;
                if (db.update_course(c)) {
                    s->status_msg = "修改成功";
                    s->courses = db.get_all_courses();
                    s->mode = CourseMode::kView;
                } else {
                    s->status_msg = "修改失败";
                }
            }
        }
    });

    auto cancel_btn = Button("取消", [s] {
        s->mode = CourseMode::kView;
        s->selected = 0;
        s->status_msg.clear();
    });

    auto form_container = Container::Vertical({name_input, teacher_input, credit_input, save_btn, cancel_btn});

    auto render_table = [s] {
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
        for (int i = 0; i < static_cast<int>(s->courses.size()); ++i) {
            auto &c = s->courses[i];
            auto style = (i == s->selected) ? inverted : nothing;
            auto prefix = (i == s->selected) ? ">" : " ";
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

    auto render_form = [s, name_input, teacher_input, credit_input, save_btn, cancel_btn] {
        return vbox({
            text(s->mode == CourseMode::kAdd ? "  添加课程" : "  编辑课程") | bold,
            separator(),
            hbox({text("  名称: "), name_input->Render()}),
            hbox({text("  教师: "), teacher_input->Render()}),
            hbox({text("  学分: "), credit_input->Render()}),
            text(""),
            hbox({save_btn->Render(), text("  "), cancel_btn->Render()}),
        }) | border;
    };

    auto main_component = Renderer(form_container, [s, render_table, render_form] {
        if (s->mode == CourseMode::kView) {
            return vbox({
                text("  课程信息管理") | bold,
                separator(),
                render_table(),
                text(""),
                hbox({
                    text("  a:添加  e:编辑  d:删除  Esc:返回") | dim,
                    text("  "),
                    text(s->status_msg) | color(Color::Green),
                }),
            }) | border;
        }
        return vbox({
            text("  课程信息管理") | bold,
            separator(),
            render_form(),
            text(""),
            text("  " + s->status_msg) | color(Color::Red),
        }) | border;
    });

    main_component |= CatchEvent([&db, s, on_back](Event event) {
        if (s->mode == CourseMode::kView) {
            if (event == Event::Escape) { on_back(); return true; }
            if (event == Event::Character('a')) {
                s->mode = CourseMode::kAdd;
                s->input_name.clear();
                s->input_teacher.clear();
                s->input_credit.clear();
                s->status_msg.clear();
                return true;
            }
            if ((event == Event::Character('e') || event == Event::Return) && !s->courses.empty()) {
                s->mode = CourseMode::kEdit;
                auto &c = s->courses[s->selected];
                s->input_name = c.name;
                s->input_teacher = c.teacher;
                s->input_credit = std::format("{:.1f}", c.credit);
                s->status_msg.clear();
                return true;
            }
            if (event == Event::Character('d') && !s->courses.empty()) {
                if (db.delete_course(s->courses[s->selected].id)) {
                    s->status_msg = "删除成功";
                    s->courses = db.get_all_courses();
                    if (s->selected >= static_cast<int>(s->courses.size())) s->selected = 0;
                } else {
                    s->status_msg = "删除失败";
                }
                return true;
            }
            if (event == Event::ArrowUp && s->selected > 0) {
                --s->selected;
                return true;
            }
            if (event == Event::ArrowDown && s->selected < static_cast<int>(s->courses.size()) - 1) {
                ++s->selected;
                return true;
            }
            if (event == Event::Character('j') && s->selected < static_cast<int>(s->courses.size()) - 1) {
                ++s->selected;
                return true;
            }
            if (event == Event::Character('k') && s->selected > 0) {
                --s->selected;
                return true;
            }
        } else {
            if (event == Event::Escape) {
                s->mode = CourseMode::kView;
                s->selected = 0;
                s->status_msg.clear();
                return true;
            }
        }
        return false;
    });

    return main_component;
}
