#pragma once

#include <format>
#include <functional>
#include <string>
#include <vector>

#include "ftxui/dom/elements.hpp"

struct ColumnDef {
    std::string header;
    int width = 8;
    std::function<std::string(int row_index)> formatter;
};

inline auto render_data_table(const std::vector<ColumnDef> &cols, int row_count, int selected,
                              int max_height = 16) -> ftxui::Element {
    using namespace ftxui;

    Elements header;
    for (size_t i = 0; i < cols.size(); ++i) {
        if (i > 0) header.push_back(separator());
        header.push_back(text(" " + cols[i].header + " ") | bold);
    }

    Elements rows;
    for (int i = 0; i < row_count; ++i) {
        auto style = (i == selected) ? inverted : nothing;
        auto prefix = (i == selected) ? ">" : " ";
        Elements row;
        for (size_t j = 0; j < cols.size(); ++j) {
            if (j > 0) row.push_back(separator());
            auto raw = cols[j].formatter(i);
            auto formatted = (j == 0) ? std::format("{} {:<{}}", prefix, raw, cols[j].width)
                                      : std::format(" {:<{}}", raw, cols[j].width);
            row.push_back(text(formatted) | style);
        }
        rows.push_back(hbox(std::move(row)));
    }

    return vbox({
        hbox(header),
        separator(),
        vbox(rows) | frame | size(HEIGHT, LESS_THAN, max_height),
    });
}
