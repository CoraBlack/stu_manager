#pragma once

#include <functional>

#include "db/database.h"

namespace ftxui {
class ComponentBase;
using Component = std::shared_ptr<ComponentBase>;
}  // namespace ftxui

auto student_screen(Database &db, std::function<void()> on_back) -> ftxui::Component;
