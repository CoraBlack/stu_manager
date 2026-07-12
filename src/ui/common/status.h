#pragma once

#include <string>

#include "ftxui/dom/elements.hpp"

inline auto render_view_status(std::string_view hints, std::string_view status) -> ftxui::Element {
    using namespace ftxui;
    return hbox({
        text(std::string(2, ' ') + std::string(hints)) | dim,
        text("  "),
        text(std::string(status)) | color(Color::Green),
    });
}

inline auto render_form_status(std::string_view status) -> ftxui::Element {
    using namespace ftxui;
    return text("  " + std::string(status)) | color(Color::Red);
}
