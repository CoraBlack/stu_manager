#include "course_screen.h"

#include <format>
#include <memory>
#include <string>
#include <vector>

#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"
#include "ui/common/nav.h"
#include "ui/common/status.h"
#include "ui/common/table.h"

enum class CourseMode { kView, kAdd, kEdit };

auto course_screen(Database &db, std::function<void()> on_back) -> ftxui::Component {
    using namespace ftxui;

    // ---- state ----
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

    // ---- inputs ----
    auto name_input = Input(&s->input_name, "课程名称");
    auto teacher_input = Input(&s->input_teacher, "授课教师");
    auto credit_input = Input(&s->input_credit, "学分");

    // ---- buttons ----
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

    // ---- table columns ----
    auto make_cols = [s] {
        return std::vector<ColumnDef>{
            {"ID", 4, [s](int i) { return std::to_string(s->courses[i].id); }},
            {"课程名称", 14, [s](int i) { return s->courses[i].name; }},
            {"授课教师", 14, [s](int i) { return s->courses[i].teacher; }},
            {"学分", 6, [s](int i) { return std::format("{:.1f}", s->courses[i].credit); }},
        };
    };

    // ---- rendering ----
    auto render_table = [s, make_cols] {
        return render_data_table(make_cols(), static_cast<int>(s->courses.size()), s->selected, 16);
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
                render_view_status("a:添加  e:编辑  d:删除  Esc:返回", s->status_msg),
            }) | border;
        }
        return vbox({
            text("  课程信息管理") | bold,
            separator(),
            render_form(),
            text(""),
            render_form_status(s->status_msg),
        }) | border;
    });

    // ---- events ----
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
            return handle_list_navigation(event, s->selected, static_cast<int>(s->courses.size()));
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
