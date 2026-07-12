#include "student_screen.h"

#include <format>
#include <string>
#include <vector>

#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"

enum class StudentMode { kView, kAdd, kEdit };

auto student_screen(Database &db) -> ftxui::Component {
    using namespace ftxui;

    auto mode = StudentMode::kView;
    auto students = db.get_all_students();
    int selected = 0;

    std::string input_name;
    std::string input_no;
    std::string input_class;
    std::string status_msg;

    auto name_input = Input(&input_name, "姓名");
    auto no_input = Input(&input_no, "学号");
    auto class_input = Input(&input_class, "班级");

    auto save_btn = Button("保存", [&] {
        if (input_name.empty() || input_no.empty() || input_class.empty()) {
            status_msg = "所有字段不能为空！";
            return;
        }
        if (mode == StudentMode::kAdd) {
            Student s{.name = input_name, .student_no = input_no, .class_name = input_class};
            auto id = db.insert_student(s);
            if (id < 0) {
                status_msg = "添加失败，学号可能重复";
            } else {
                status_msg = "添加成功";
                students = db.get_all_students();
                mode = StudentMode::kView;
            }
        } else {
            if (selected >= 0 && selected < static_cast<int>(students.size())) {
                auto &s = students[selected];
                s.name = input_name;
                s.student_no = input_no;
                s.class_name = input_class;
                if (db.update_student(s)) {
                    status_msg = "修改成功";
                    students = db.get_all_students();
                    mode = StudentMode::kView;
                } else {
                    status_msg = "修改失败，学号可能重复";
                }
            }
        }
    });

    auto cancel_btn = Button("取消", [&] {
        mode = StudentMode::kView;
        status_msg.clear();
    });

    auto form_container = Container::Vertical({name_input, no_input, class_input, save_btn, cancel_btn});

    auto render_table = [&] {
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
        for (int i = 0; i < static_cast<int>(students.size()); ++i) {
            auto &s = students[i];
            auto style = (i == selected) ? inverted : nothing;
            auto prefix = (i == selected) ? ">" : " ";
            rows.push_back(hbox({
                text(std::format("{} {:<4}", prefix, s.id)) | style,
                separator(),
                text(std::format(" {:<8}", s.name)) | style,
                separator(),
                text(std::format(" {:<12}", s.student_no)) | style,
                separator(),
                text(std::format(" {:<8}", s.class_name)) | style,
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
            text(mode == StudentMode::kAdd ? "  添加学生" : "  编辑学生") | bold,
            separator(),
            hbox({text("  姓名: "), name_input->Render()}),
            hbox({text("  学号: "), no_input->Render()}),
            hbox({text("  班级: "), class_input->Render()}),
            text(""),
            hbox({save_btn->Render(), text("  "), cancel_btn->Render()}),
        }) | border;
    };

    auto main_component = Renderer(form_container, [&] {
        if (mode == StudentMode::kView) {
            return vbox({
                text("  学生信息管理") | bold,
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
            text("  学生信息管理") | bold,
            separator(),
            render_form(),
            text(""),
            text("  " + status_msg) | color(Color::Red),
        }) | border;
    });

    main_component |= CatchEvent([&](Event event) {
        if (mode == StudentMode::kView) {
            if (event == Event::Character('a')) {
                mode = StudentMode::kAdd;
                input_name.clear();
                input_no.clear();
                input_class.clear();
                status_msg.clear();
                return true;
            }
            if ((event == Event::Character('e') || event == Event::Return) && !students.empty()) {
                mode = StudentMode::kEdit;
                auto &s = students[selected];
                input_name = s.name;
                input_no = s.student_no;
                input_class = s.class_name;
                status_msg.clear();
                return true;
            }
            if (event == Event::Character('d') && !students.empty()) {
                if (db.delete_student(students[selected].id)) {
                    status_msg = "删除成功";
                    students = db.get_all_students();
                    if (selected >= static_cast<int>(students.size())) selected = 0;
                } else {
                    status_msg = "删除失败";
                }
                return true;
            }
            if (event == Event::ArrowUp && selected > 0) {
                --selected;
                return true;
            }
            if (event == Event::ArrowDown && selected < static_cast<int>(students.size()) - 1) {
                ++selected;
                return true;
            }
            if (event == Event::Character('j') && selected < static_cast<int>(students.size()) - 1) {
                ++selected;
                return true;
            }
            if (event == Event::Character('k') && selected > 0) {
                --selected;
                return true;
            }
        } else {
            if (event == Event::Escape) {
                mode = StudentMode::kView;
                status_msg.clear();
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
