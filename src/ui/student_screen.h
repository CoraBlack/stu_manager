#pragma once

#include "db/database.h"

namespace ftxui {
class ComponentBase;
using Component = std::shared_ptr<ComponentBase>;
}  // namespace ftxui

auto student_screen(Database &db) -> ftxui::Component;
