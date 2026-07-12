#include "student_screen.h"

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

enum class StudentMode { kView, kAdd, kEdit };

auto student_screen(Database &db, std::function<void()> on_back) -> ftxui::Component {
    using namespace ftxui;

    // ---- state ----
    struct State {
        StudentMode mode = StudentMode::kView;
        std::vector<Student> students;
        int selected = 0;
        std::string input_name;
        std::string input_no;
        std::string input_class;
        std::string status_msg;
    };
    auto s = std::make_shared<State>();
    s->students = db.get_all_students();

    // ---- inputs ----
    auto name_input = Input(&s->input_name, "姓名");
    auto no_input = Input(&s->input_no, "学号");
    auto class_input = Input(&s->input_class, "班级");

    // ---- buttons ----
    auto save_btn = Button("保存", [&db, s] {
        if (s->input_name.empty() || s->input_no.empty() || s->input_class.empty()) {
            s->status_msg = "所有字段不能为空！";
            return;
        }
        if (s->mode == StudentMode::kAdd) {
            Student stu{.name = s->input_name, .student_no = s->input_no, .class_name = s->input_class};
            auto id = db.insert_student(stu);
            if (id < 0) {
                s->status_msg = "添加失败，学号可能重复";
            } else {
                s->status_msg = "添加成功";
                s->students = db.get_all_students();
                s->mode = StudentMode::kView;
            }
        } else {
            if (s->selected >= 0 && s->selected < static_cast<int>(s->students.size())) {
                auto &stu = s->students[s->selected];
                stu.name = s->input_name;
                stu.student_no = s->input_no;
                stu.class_name = s->input_class;
                if (db.update_student(stu)) {
                    s->status_msg = "修改成功";
                    s->students = db.get_all_students();
                    s->mode = StudentMode::kView;
                } else {
                    s->status_msg = "修改失败，学号可能重复";
                }
            }
        }
    });

    auto cancel_btn = Button("取消", [s] {
        s->mode = StudentMode::kView;
        s->selected = 0;
        s->status_msg.clear();
    });

    auto form_container = Container::Vertical({name_input, no_input, class_input, save_btn, cancel_btn});

    // ---- table columns ----
    auto make_cols = [s] {
        return std::vector<ColumnDef>{
            {"ID", 4, [s](int i) { return std::to_string(s->students[i].id); }},
            {"姓名", 8, [s](int i) { return s->students[i].name; }},
            {"学号", 12, [s](int i) { return s->students[i].student_no; }},
            {"班级", 8, [s](int i) { return s->students[i].class_name; }},
        };
    };

    // ---- rendering ----
    auto render_table = [s, make_cols] {
        return render_data_table(make_cols(), static_cast<int>(s->students.size()), s->selected, 16);
    };

    auto render_form = [s, name_input, no_input, class_input, save_btn, cancel_btn] {
        return vbox({
            text(s->mode == StudentMode::kAdd ? "  添加学生" : "  编辑学生") | bold,
            separator(),
            hbox({text("  姓名: "), name_input->Render()}),
            hbox({text("  学号: "), no_input->Render()}),
            hbox({text("  班级: "), class_input->Render()}),
            text(""),
            hbox({save_btn->Render(), text("  "), cancel_btn->Render()}),
        }) | border;
    };

    auto main_component = Renderer(form_container, [s, render_table, render_form] {
        if (s->mode == StudentMode::kView) {
            return vbox({
                text("  学生信息管理") | bold,
                separator(),
                render_table(),
                text(""),
                render_view_status("a:添加  e:编辑  d:删除  Esc:返回", s->status_msg),
            }) | border;
        }
        return vbox({
            text("  学生信息管理") | bold,
            separator(),
            render_form(),
            text(""),
            render_form_status(s->status_msg),
        }) | border;
    });

    // ---- events ----
    main_component |= CatchEvent([&db, s, on_back](Event event) {
        if (s->mode == StudentMode::kView) {
            if (event == Event::Escape) { on_back(); return true; }
            if (event == Event::Character('a')) {
                s->mode = StudentMode::kAdd;
                s->input_name.clear();
                s->input_no.clear();
                s->input_class.clear();
                s->status_msg.clear();
                return true;
            }
            if ((event == Event::Character('e') || event == Event::Return) && !s->students.empty()) {
                s->mode = StudentMode::kEdit;
                auto &stu = s->students[s->selected];
                s->input_name = stu.name;
                s->input_no = stu.student_no;
                s->input_class = stu.class_name;
                s->status_msg.clear();
                return true;
            }
            if (event == Event::Character('d') && !s->students.empty()) {
                if (db.delete_student(s->students[s->selected].id)) {
                    s->status_msg = "删除成功";
                    s->students = db.get_all_students();
                    if (s->selected >= static_cast<int>(s->students.size())) s->selected = 0;
                } else {
                    s->status_msg = "删除失败";
                }
                return true;
            }
            return handle_list_navigation(event, s->selected, static_cast<int>(s->students.size()));
        } else {
            if (event == Event::Escape) {
                s->mode = StudentMode::kView;
                s->selected = 0;
                s->status_msg.clear();
                return true;
            }
        }
        return false;
    });

    return main_component;
}
