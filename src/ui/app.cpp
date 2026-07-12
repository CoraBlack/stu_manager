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

    auto go_back = [&] { active_screen_ = 0; };

    auto main_screen = create_main_screen();
    auto student_cmp = student_screen(db_, go_back);
    auto course_cmp  = course_screen(db_, go_back);
    auto grade_cmp   = grade_screen(db_, go_back);
    auto query_cmp   = query_screen(db_, go_back);
    auto report_cmp  = report_screen(db_, go_back);
    auto export_cmp = create_export_screen(go_back);

    auto component = Renderer([&] {
        switch (active_screen_) {
            case 0: return main_screen->Render();
            case 1: return student_cmp->Render();
            case 2: return course_cmp->Render();
            case 3: return grade_cmp->Render();
            case 4: return query_cmp->Render();
            case 5: return report_cmp->Render();
            case 6: return export_cmp->Render();
        }
        return text("Error") | center;
    });

    component |= CatchEvent([&](Event event) {
        switch (active_screen_) {
            case 0: return main_screen->OnEvent(event);
            case 1: return student_cmp->OnEvent(event);
            case 2: return course_cmp->OnEvent(event);
            case 3: return grade_cmp->OnEvent(event);
            case 4: return query_cmp->OnEvent(event);
            case 5: return report_cmp->OnEvent(event);
            case 6: return export_cmp->OnEvent(event);
        }
        return false;
    });

    screen_->Loop(component);
}

auto Application::create_main_screen() -> ftxui::Component {
    using namespace ftxui;

    MenuOption option;
    option.on_enter = [&] {
        if (menu_selected_ == static_cast<int>(menu_entries_.size()) - 1) {
            screen_->ExitLoopClosure()();
        } else {
            active_screen_ = menu_selected_ + 1;
        }
    };
    auto menu = Menu(&menu_entries_, &menu_selected_, option);

    auto header = [&] {
        return vbox({
            text("  ╔══════════════════════════════════════╗") | bold,
            text("  ║         学 生 管 理 系 统           ║") | bold | center,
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
        return false;
    });
}

auto Application::create_export_screen(std::function<void()> on_back) -> ftxui::Component {
    using namespace ftxui;

    struct State {
        std::string status_msg;
        bool exported = false;
    };
    auto s = std::make_shared<State>();

    auto do_export = Button("导出全部数据到CSV", [&db = db_, s] {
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
