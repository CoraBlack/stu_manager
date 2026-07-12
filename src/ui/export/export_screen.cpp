#include "export_screen.h"

#include <memory>
#include <string>

#include "export/csv_export.h"
#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"

auto export_screen(Database &db, std::function<void()> on_back) -> ftxui::Component {
    using namespace ftxui;

    struct State {
        std::string status_msg;
        bool exported = false;
    };
    auto s = std::make_shared<State>();

    auto do_export = Button("导出全部数据到CSV", [&db, s] {
        try {
            csv_export::export_all(db, ".");
            s->status_msg = "导出成功！文件: students.csv, courses.csv, grades.csv, course_stats.csv, student_ranking.csv";
            s->exported = true;
        } catch (...) {
            s->status_msg = "导出失败！";
        }
    });

    auto component = Renderer(do_export, [s, do_export] {
        return vbox({
            text("  数据导出") | bold,
            separator(),
            text(""),
            text("  点击按钮将数据导出为 CSV 文件到当前目录") | dim,
            text(""),
            hbox({text("  "), do_export->Render()}),
            text(""),
            separator(),
            text("  " + s->status_msg) | color(s->exported ? Color::Green : Color::Red) | bold,
            text(""),
            text("  生成文件: students.csv / courses.csv / grades.csv") | dim,
            text("           course_stats.csv / student_ranking.csv") | dim,
            text(""),
            text("  Esc:返回") | dim,
        }) | border | center;
    });

    component |= CatchEvent([on_back](Event event) {
        if (event == Event::Escape) { on_back(); return true; }
        return false;
    });

    return component;
}
