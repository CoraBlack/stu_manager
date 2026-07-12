#include "app.h"

#include <format>
#include <stdexcept>

#include "export/csv_export.h"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"
#include "ui/course_screen.h"
#include "ui/grade_screen.h"
#include "ui/query_screen.h"
#include "ui/report_screen.h"
#include "ui/student_screen.h"

Application::Application() {
    if (!db_.open("stu_manager.db")) {
        throw std::runtime_error("无法打开数据库 stu_manager.db");
    }
    menu_entries_ = {
        "1. 学生信息管理",
        "2. 课程信息管理",
        "3. 成绩录入与管理",
        "4. 交叉查询（学生↔课程成绩）",
        "5. 统计报表",
        "6. 数据导出 (CSV)",
        "0. 退出",
    };
}

Application::~Application() {
    db_.close();
}

void Application::run() {
    using namespace ftxui;
    screen_ = std::make_unique<ScreenInteractive>(ScreenInteractive::Fullscreen());

    auto screens = std::vector<Component>{
        student_screen(db_),
        course_screen(db_),
        grade_screen(db_),
        query_screen(db_),
        report_screen(db_),
        create_export_screen(),
    };

    auto tab_container = Container::Tab({}, &active_screen_);
    tab_container->Add(create_main_screen());
    for (auto &s : screens) {
        tab_container->Add(s);
    }

    tab_container |= CatchEvent([&](Event event) {
        if (active_screen_ != 0 && event == Event::Escape) {
            active_screen_ = 0;
            menu_selected_ = 0;
            return true;
        }
        return false;
    });

    screen_->Loop(tab_container);
}

auto Application::create_main_screen() -> ftxui::Component {
    using namespace ftxui;
    auto menu = Menu(&menu_entries_, &menu_selected_);

    auto header = [&] {
        return vbox({
            text("  ╔══════════════════════════════════════╗") | bold,
            text("  ║         学 生 管 理 系 统            ║") | bold | center,
            text("  ╚══════════════════════════════════════╝") | bold,
            separator(),
        });
    };

    return Renderer(menu, [&, menu] {
        return vbox({
            header(),
            text(""),
            menu->Render() | border | size(WIDTH, GREATER_THAN, 40),
            text(""),
            text("  ↑↓ 选择  Enter 确认  Q 退出") | dim,
        }) | center;
    }) | CatchEvent([&](Event event) {
        if (event == Event::Character('q') || event == Event::Character('Q')) {
            screen_->ExitLoopClosure()();
            return true;
        }
        if (event == Event::Return) {
            if (menu_selected_ == static_cast<int>(menu_entries_.size()) - 1) {
                screen_->ExitLoopClosure()();
                return true;
            }
            active_screen_ = menu_selected_ + 1;
            return true;
        }
        return false;
    });
}

auto Application::create_export_screen() -> ftxui::Component {
    using namespace ftxui;

    std::string status_msg;
    bool exported = false;

    auto do_export = Button("导出全部数据到CSV", [&] {
        try {
            csv_export::export_all(db_, ".");
            status_msg = "导出成功！文件: students.csv, courses.csv, grades.csv, course_stats.csv, student_ranking.csv";
            exported = true;
        } catch (...) {
            status_msg = "导出失败！";
        }
    });

    return Renderer(do_export, [&] {
        return vbox({
            text("  数据导出") | bold,
            separator(),
            text(""),
            text("  点击按钮将数据导出为 CSV 文件到当前目录") | dim,
            text(""),
            hbox({text("  "), do_export->Render()}),
            text(""),
            separator(),
            text("  " + status_msg) | color(exported ? Color::Green : Color::Red) | bold,
            text(""),
            text("  生成文件: students.csv / courses.csv / grades.csv") | dim,
            text("           course_stats.csv / student_ranking.csv") | dim,
            text(""),
            text("  Esc:返回") | dim,
        }) | border | center;
    });
}
