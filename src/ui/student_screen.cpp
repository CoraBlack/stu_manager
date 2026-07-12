#include "student_screen.h"

#include <format>
#include <memory>
#include <string>
#include <vector>

#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"

enum class StudentMode { kView, kAdd, kEdit };

auto student_screen(Database &db, std::function<void()> on_back) -> ftxui::Component {
    using namespace ftxui;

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

    auto name_input = Input(&s->input_name, "姓名");
    auto no_input = Input(&s->input_no, "学号");
    auto class_input = Input(&s->input_class, "班级");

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

    auto render_table = [s] {
        Elements header = {
            text(" ID  ") | bold,
            separator(),
            text(" 姓名    ") | bold,
            separator(),
            text(" 学号        ") | bold,
            separator(),
            text(" 班级    ") | bold,
        };
        Elements rows;
        for (int i = 0; i < static_cast<int>(s->students.size()); ++i) {
            auto &stu = s->students[i];
            auto style = (i == s->selected) ? inverted : nothing;
            auto prefix = (i == s->selected) ? ">" : " ";
            rows.push_back(hbox({
                text(std::format("{} {:<4}", prefix, stu.id)) | style,
                separator(),
                text(std::format(" {:<8}", stu.name)) | style,
                separator(),
                text(std::format(" {:<12}", stu.student_no)) | style,
                separator(),
                text(std::format(" {:<8}", stu.class_name)) | style,
            }));
        }
        return vbox({
            hbox(header),
            separator(),
            vbox(rows) | frame | size(HEIGHT, LESS_THAN, 16),
        });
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
                hbox({
                    text("  a:添加  e:编辑  d:删除  Esc:返回") | dim,
                    text("  "),
                    text(s->status_msg) | color(Color::Green),
                }),
            }) | border;
        }
        return vbox({
            text("  学生信息管理") | bold,
            separator(),
            render_form(),
            text(""),
            text("  " + s->status_msg) | color(Color::Red),
        }) | border;
    });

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
            if (event == Event::ArrowUp && s->selected > 0) {
                --s->selected;
                return true;
            }
            if (event == Event::ArrowDown && s->selected < static_cast<int>(s->students.size()) - 1) {
                ++s->selected;
                return true;
            }
            if (event == Event::Character('j') && s->selected < static_cast<int>(s->students.size()) - 1) {
                ++s->selected;
                return true;
            }
            if (event == Event::Character('k') && s->selected > 0) {
                --s->selected;
                return true;
            }
        } else {
            if (event == Event::Escape) {
                s->mode = StudentMode::kView;
                s->selected = 0;
                s->status_msg.clear();
                return true;
            }
            if (event == Event::Tab) {
                return false;
            }
            if (event == Event::Return) {
                return false;
            }
        }
        return false;
    });

    return main_component;
}
