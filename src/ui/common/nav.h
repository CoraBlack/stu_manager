#pragma once

#include "ftxui/component/event.hpp"

inline auto handle_list_navigation(ftxui::Event event, int &selected, int list_size) -> bool {
    if (event == ftxui::Event::ArrowUp && selected > 0) {
        --selected;
        return true;
    }
    if (event == ftxui::Event::ArrowDown && selected < list_size - 1) {
        ++selected;
        return true;
    }
    if (event == ftxui::Event::Character('j') && selected < list_size - 1) {
        ++selected;
        return true;
    }
    if (event == ftxui::Event::Character('k') && selected > 0) {
        --selected;
        return true;
    }
    return false;
}
