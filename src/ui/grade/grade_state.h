#pragma once

#include <string>
#include <vector>

#include "db/database.h"

enum class GradeMode { kView, kAdd, kEdit };

struct GradeState {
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
