#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "db/database.h"
#include "ftxui/component/component.hpp"
#include "ftxui/component/screen_interactive.hpp"

class Application {
public:
    Application();
    ~Application();

    void run();

private:
    auto create_main_screen() -> ftxui::Component;
    auto create_export_screen(std::function<void()> on_back) -> ftxui::Component;

    Database db_;
    std::unique_ptr<ftxui::ScreenInteractive> screen_;
    int active_screen_ = 0;
    int menu_selected_ = 0;
    std::vector<std::string> menu_entries_;
};
