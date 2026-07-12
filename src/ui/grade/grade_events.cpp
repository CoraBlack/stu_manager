#include "grade_events.h"

#include "ftxui/component/component.hpp"

auto handle_grade_events(ftxui::Event event, Database &db,
                         const std::shared_ptr<GradeState> &s,
                         std::function<void()> on_back,
                         ftxui::Component score_input, ftxui::Component semester_input,
                         ftxui::Component save_btn, ftxui::Component cancel_btn) -> bool {
    using namespace ftxui;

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
        if (event == Event::ArrowUp && s->selected > 0) { --s->selected; return true; }
        if (event == Event::ArrowDown && s->selected < static_cast<int>(s->grades.size()) - 1) { ++s->selected; return true; }
        if (event == Event::Character('j') && s->selected < static_cast<int>(s->grades.size()) - 1) { ++s->selected; return true; }
        if (event == Event::Character('k') && s->selected > 0) { --s->selected; return true; }
        return false;
    }

    if (event == Event::Tab) { s->form_focus = (s->form_focus + 1) % 5; return true; }
    if (event == Event::ArrowUp) {
        if (s->form_focus == 0 && s->selected_student > 0) { --s->selected_student; return true; }
        if (s->form_focus == 1 && s->selected_course > 0) { --s->selected_course; return true; }
        if (s->form_focus == 2) {
            if (s->input_sub_focus == 1) { s->input_sub_focus = 0; return true; }
            s->form_focus = 1; return true;
        }
        s->form_focus = (s->form_focus + 4) % 5; return true;
    }
    if (event == Event::ArrowDown) {
        if (s->form_focus == 0 && s->selected_student < static_cast<int>(s->students.size()) - 1) { ++s->selected_student; return true; }
        if (s->form_focus == 1 && s->selected_course < static_cast<int>(s->courses.size()) - 1) { ++s->selected_course; return true; }
        if (s->form_focus == 2) {
            if (s->input_sub_focus == 0) { s->input_sub_focus = 1; return true; }
            s->form_focus = 3; return true;
        }
        s->form_focus = (s->form_focus + 1) % 5; return true;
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
    return false;
}
