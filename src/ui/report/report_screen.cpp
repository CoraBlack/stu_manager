#include "ui/report/report_screen.h"

#include <format>
#include <memory>
#include <string>
#include <vector>

#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"

auto report_screen(Database &db, std::function<void()> on_back) -> ftxui::Component {
    using namespace ftxui;

    struct State {
        int report_type = 0;
    };
    auto s = std::make_shared<State>();

    auto render_course_stats = [&db] {
        auto stats = db.get_course_statistics();
        if (stats.empty()) return text("  暂无统计数据") | dim | center;

        Elements header = {
            text(" 课程名称") | bold | size(WIDTH, EQUAL, 18) | center,
            separator(),
            text(" 人数") | bold | size(WIDTH, EQUAL, 6) | center,
            separator(),
            text(" 平均分") | bold | size(WIDTH, EQUAL, 7) | center,
            separator(),
            text(" 最高分") | bold | size(WIDTH, EQUAL, 7) | center,
            separator(),
            text(" 最低分") | bold | size(WIDTH, EQUAL, 7) | center,
            separator(),
            text(" 及格率") | bold | size(WIDTH, EQUAL, 9) | center,
        };
        Elements rows;
        for (auto &cs : stats) {
            rows.push_back(hbox({
                text(cs.course_name) | size(WIDTH, EQUAL, 18) | center,
                separator(),
                text(std::to_string(cs.student_count)) | size(WIDTH, EQUAL, 6) | center,
                separator(),
                text(std::format("{:.1f}", cs.avg_score)) | size(WIDTH, EQUAL, 7) | center,
                separator(),
                text(std::format("{:.1f}", cs.max_score)) | size(WIDTH, EQUAL, 7) | center,
                separator(),
                text(std::format("{:.1f}", cs.min_score)) | size(WIDTH, EQUAL, 7) | center,
                separator(),
                text(std::format("{:.1f}%", cs.pass_rate)) | size(WIDTH, EQUAL, 9) | center,
            }));
        }
        return vbox({
            hbox(header),
            separator(),
            vbox(rows) | frame | size(HEIGHT, LESS_THAN, 16),
        });
    };

    auto render_student_ranking = [&db] {
        auto ranking = db.get_student_ranking();
        if (ranking.empty()) return text("  暂无排名数据") | dim | center;

        Elements header = {
            text(" 排名") | bold | size(WIDTH, EQUAL, 6) | center,
            separator(),
            text(" 姓名") | bold | size(WIDTH, EQUAL, 10) | center,
            separator(),
            text(" 学号") | bold | size(WIDTH, EQUAL, 13) | center,
            separator(),
            text(" 班级") | bold | size(WIDTH, EQUAL, 8) | center,
            separator(),
            text(" 平均分") | bold | size(WIDTH, EQUAL, 7) | center,
            separator(),
            text(" 课程数") | bold | size(WIDTH, EQUAL, 7) | center,
        };
        Elements rows;
        for (int i = 0; i < static_cast<int>(ranking.size()); ++i) {
            auto &r = ranking[i];
            rows.push_back(hbox({
                text(std::to_string(i + 1)) | size(WIDTH, EQUAL, 6) | center,
                separator(),
                text(r.student_name) | size(WIDTH, EQUAL, 10) | center,
                separator(),
                text(r.student_no) | size(WIDTH, EQUAL, 13) | center,
                separator(),
                text(r.class_name) | size(WIDTH, EQUAL, 8) | center,
                separator(),
                text(std::format("{:.1f}", r.avg_score)) | size(WIDTH, EQUAL, 7) | center,
                separator(),
                text(std::to_string(r.course_count)) | size(WIDTH, EQUAL, 7) | center,
            }));
        }
        return vbox({
            hbox(header),
            separator(),
            vbox(rows) | frame | size(HEIGHT, LESS_THAN, 16),
        });
    };

    auto main_component = Renderer([s, render_course_stats, render_student_ranking] {
        auto tabs = hbox({
            text((s->report_type == 0) ? " [课程统计]" : "  课程统计  ") | (s->report_type == 0 ? bold : nothing),
            text((s->report_type == 1) ? " [学生排名]" : "  学生排名  ") | (s->report_type == 1 ? bold : nothing),
        });

        auto content = (s->report_type == 0) ? render_course_stats() : render_student_ranking();

        return vbox({
            text("  统计报表") | bold,
            separator(),
            tabs,
            separator(),
            content,
            text(""),
            text("  Tab/Enter 切换视图  Esc:返回") | dim,
        }) | border;
    });

    main_component |= CatchEvent([s, on_back](Event event) {
        if (event == Event::Escape) { on_back(); return true; }
        if (event == Event::Tab || event == Event::Return) {
            s->report_type = 1 - s->report_type;
            return true;
        }
        return false;
    });

    return main_component;
}
