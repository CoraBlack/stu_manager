#include "app.h"

#include <format>
#include <stdexcept>

#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"
#include "ui/course/course_screen.h"
#include "ui/export/export_screen.h"
#include "ui/grade/grade_screen.h"
#include "ui/query/query_screen.h"
#include "ui/report/report_screen.h"
#include "ui/student/student_screen.h"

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

    std::vector<Component> screens = {
        create_main_screen(),
        student_screen(db_, go_back),
        course_screen(db_, go_back),
        grade_screen(db_, go_back),
        query_screen(db_, go_back),
        report_screen(db_, go_back),
        export_screen(db_, go_back),
    };

    auto component = Renderer([&] {
        if (active_screen_ >= 0 && active_screen_ < static_cast<int>(screens.size()))
            return screens[active_screen_]->Render();
        return text("Error") | center;
    });

    component |= CatchEvent([&](Event event) {
        if (active_screen_ >= 0 && active_screen_ < static_cast<int>(screens.size()))
            return screens[active_screen_]->OnEvent(event);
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
