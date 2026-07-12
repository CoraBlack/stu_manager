#pragma once

#include <memory>

#include "ftxui/component/component.hpp"
#include "ftxui/dom/elements.hpp"
#include "ui/grade/grade_state.h"

auto render_grade_table(const std::shared_ptr<GradeState> &s) -> ftxui::Element;
auto render_grade_form(const std::shared_ptr<GradeState> &s,
                       ftxui::Component score_input, ftxui::Component semester_input,
                       ftxui::Component save_btn, ftxui::Component cancel_btn) -> ftxui::Element;
