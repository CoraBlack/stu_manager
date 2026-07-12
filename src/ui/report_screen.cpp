#include "report_screen.h"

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
            text(" 课程名称          ") | bold, separator(),      text(" 人数 ") | bold,
            separator(),                        text(" 平均分 ") | bold, separator(),
            text(" 最高分 ") | bold,            separator(),      text(" 最低分 ") | bold,
            separator(),                        text(" 及格率 ") | bold,
        };
        Elements rows;
        for (auto &cs : stats) {
            rows.push_back(hbox({
                text(std::format(" {:<18}", cs.course_name)),
                separator(),
                text(std::format(" {:<4}", cs.student_count)),
                separator(),
                text(std::format(" {:<6.1f}", cs.avg_score)),
                separator(),
                text(std::format(" {:<6.1f}", cs.max_score)),
                separator(),
                text(std::format(" {:<6.1f}", cs.min_score)),
                separator(),
                text(std::format(" {:<6.1f}%", cs.pass_rate)),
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
            text(" 排名 ") | bold,    separator(),             text(" 姓名      ") | bold,
            separator(),             text(" 学号        ") | bold, separator(),
            text(" 班级    ") | bold, separator(),             text(" 平均分 ") | bold,
            separator(),             text(" 课程数 ") | bold,
        };
        Elements rows;
        for (int i = 0; i < static_cast<int>(ranking.size()); ++i) {
            auto &r = ranking[i];
            rows.push_back(hbox({
                text(std::format(" {:<4}", i + 1)),
                separator(),
                text(std::format(" {:<10}", r.student_name)),
                separator(),
                text(std::format(" {:<12}", r.student_no)),
                separator(),
                text(std::format(" {:<8}", r.class_name)),
                separator(),
                text(std::format(" {:<6.1f}", r.avg_score)),
                separator(),
                text(std::format(" {:<6}", r.course_count)),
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
