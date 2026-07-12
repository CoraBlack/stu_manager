#pragma once

#include <functional>
#include <memory>

#include "ftxui/component/event.hpp"
#include "ui/grade/grade_state.h"

namespace ftxui {
class ComponentBase;
using Component = std::shared_ptr<ComponentBase>;
}  // namespace ftxui

class Database;

auto handle_grade_events(ftxui::Event event, Database &db,
                         const std::shared_ptr<GradeState> &s,
                         std::function<void()> on_back,
                         ftxui::Component score_input, ftxui::Component semester_input,
                         ftxui::Component save_btn, ftxui::Component cancel_btn) -> bool;
