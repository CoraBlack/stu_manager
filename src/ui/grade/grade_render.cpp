#include "grade_render.h"

#include <format>

auto render_grade_table(const std::shared_ptr<GradeState> &s) -> ftxui::Element {
    using namespace ftxui;

    auto get_student_name = [&](std::int64_t id) -> std::string {
        for (auto &stu : s->students)
            if (stu.id == id) return stu.name;
        return "未知";
    };
    auto get_course_name = [&](std::int64_t id) -> std::string {
        for (auto &c : s->courses)
            if (c.id == id) return c.name;
        return "未知";
    };

    Elements header = {
        text(" ID  ") | bold, separator(), text(" 学生     ") | bold,
        separator(),           text(" 课程        ") | bold, separator(),
        text(" 成绩  ") | bold, separator(), text(" 学期           ") | bold,
    };
    Elements rows;
    for (int i = 0; i < static_cast<int>(s->grades.size()); ++i) {
        auto &g = s->grades[i];
        auto style = (i == s->selected) ? inverted : nothing;
        auto prefix = (i == s->selected) ? ">" : " ";
        rows.push_back(hbox({
            text(std::format("{} {:<4}", prefix, g.id)) | style, separator(),
            text(std::format(" {:<8}", get_student_name(g.student_id))) | style, separator(),
            text(std::format(" {:<12}", get_course_name(g.course_id))) | style, separator(),
            text(std::format(" {:<6.1f}", g.score)) | style, separator(),
            text(std::format(" {:<14}", g.semester)) | style,
        }));
    }
    return vbox({
        hbox(header),
        separator(),
        vbox(rows) | frame | size(HEIGHT, LESS_THAN, 14),
    });
}

auto render_grade_form(const std::shared_ptr<GradeState> &s,
                       ftxui::Component score_input, ftxui::Component semester_input,
                       ftxui::Component save_btn, ftxui::Component cancel_btn) -> ftxui::Element {
    using namespace ftxui;
    auto r = s->form_focus;
    auto sf = s->input_sub_focus;

    auto render_student_sel = [s] {
        Elements items;
        for (int i = 0; i < static_cast<int>(s->students.size()); ++i) {
            auto prefix = (i == s->selected_student) ? "> " : "  ";
            auto style = (i == s->selected_student) ? inverted : nothing;
            items.push_back(text(std::format("{}{} ({})", prefix, s->students[i].name, s->students[i].student_no)) | style);
        }
        return vbox(std::move(items));
    };

    auto render_course_sel = [s] {
        Elements items;
        for (int i = 0; i < static_cast<int>(s->courses.size()); ++i) {
            auto prefix = (i == s->selected_course) ? "> " : "  ";
            auto style = (i == s->selected_course) ? inverted : nothing;
            items.push_back(text(std::format("{}{}", prefix, s->courses[i].name)) | style);
        }
        return vbox(std::move(items));
    };

    return vbox({
        text(s->mode == GradeMode::kAdd ? "  录入成绩" : "  编辑成绩") | bold,
        separator(),
        hbox({
            vbox({text(" 选择学生:") | (r == 0 ? bold | color(Color::Cyan) : nothing),
                  render_student_sel() | border | (r == 0 ? color(Color::Cyan) : nothing) | size(WIDTH, GREATER_THAN, 22),
                  text("  ↑↓ 选择  Tab 切换") | (r == 0 ? bold : dim)}),
            separator(),
            vbox({text(" 选择课程:") | (r == 1 ? bold | color(Color::Cyan) : nothing),
                  render_course_sel() | border | (r == 1 ? color(Color::Cyan) : nothing) | size(WIDTH, GREATER_THAN, 22),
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
}
