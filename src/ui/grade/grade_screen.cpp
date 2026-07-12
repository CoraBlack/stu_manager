#include "grade_screen.h"

#include <memory>

#include "ftxui/component/component.hpp"
#include "ui/common/status.h"
#include "ui/grade/grade_events.h"
#include "ui/grade/grade_render.h"
#include "ui/grade/grade_state.h"

auto grade_screen(Database &db, std::function<void()> on_back) -> ftxui::Component {
    using namespace ftxui;

    auto s = std::make_shared<GradeState>();
    s->grades = db.get_all_grades();
    s->students = db.get_all_students();
    s->courses = db.get_all_courses();

    auto score_input = Input(&s->input_score, "分数 (0-100)");
    auto semester_input = Input(&s->input_semester, "学期 (如: 2024-2025-1)");

    auto save_btn = Button("保存", [&db, s] {
        if (s->students.empty() || s->courses.empty()) { s->status_msg = "请先添加学生和课程！"; return; }
        if (s->input_score.empty()) { s->status_msg = "请输入分数！"; return; }
        auto score = std::stod(s->input_score);
        if (score < 0 || score > 100) { s->status_msg = "分数范围 0-100！"; return; }
        if (s->mode == GradeMode::kAdd) {
            Grade g{.student_id = s->students[s->selected_student].id,
                    .course_id = s->courses[s->selected_course].id, .score = score, .semester = s->input_semester};
            if (db.insert_grade(g) < 0) { s->status_msg = "添加失败"; }
            else { s->status_msg = "添加成功"; s->grades = db.get_all_grades(); s->mode = GradeMode::kView; }
        } else {
            if (s->selected >= 0 && s->selected < static_cast<int>(s->grades.size())) {
                auto &g = s->grades[s->selected];
                g.score = score; g.semester = s->input_semester;
                if (db.update_grade(g)) { s->status_msg = "修改成功"; s->grades = db.get_all_grades(); s->mode = GradeMode::kView; }
                else { s->status_msg = "修改失败"; }
            }
        }
    });

    auto cancel_btn = Button("取消", [s] {
        s->mode = GradeMode::kView; s->selected = 0; s->status_msg.clear();
    });

    auto form_container = Container::Vertical({score_input, semester_input, save_btn, cancel_btn}, &s->input_sub_focus);

    auto main_component = Renderer(form_container, [s, score_input, semester_input, save_btn, cancel_btn] {
        if (s->mode == GradeMode::kView) {
            return vbox({
                text("  成绩录入与管理") | bold,
                separator(),
                render_grade_table(s),
                text(""),
                render_view_status("a:录入  e:编辑  d:删除  Esc:返回", s->status_msg),
            }) | border;
        }
        return vbox({
            text("  成绩录入与管理") | bold,
            separator(),
            render_grade_form(s, score_input, semester_input, save_btn, cancel_btn),
            text(""),
            render_form_status(s->status_msg),
        }) | border;
    });

    main_component |= CatchEvent([&db, s, on_back, score_input, semester_input, save_btn, cancel_btn](Event event) {
        return handle_grade_events(event, db, s, on_back, score_input, semester_input, save_btn, cancel_btn);
    });

    return main_component;
}
