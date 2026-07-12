#pragma once

#include <functional>
#include <memory>

namespace ftxui {
class ComponentBase;
using Component = std::shared_ptr<ComponentBase>;
}  // namespace ftxui

class Database;

auto export_screen(Database &db, std::function<void()> on_back) -> ftxui::Component;
