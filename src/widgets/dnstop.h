#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <vector>

struct DnstopState {
    std::mt19937 gen;
    DnstopState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_dnstop_widget() {
    auto state = std::make_shared<DnstopState>();
    return ftxui::Renderer([state] {
        std::uniform_int_distribution<> q_dist{100, 5000};
        ftxui::Elements lines;
        lines.push_back(ftxui::text("Queries: " + std::to_string(q_dist(state->gen)) + " new, " + std::to_string(q_dist(state->gen)*10) + " total"));
        lines.push_back(ftxui::separator());
        lines.push_back(ftxui::text("Sources          Count      %"));
        for(int i=0; i<10; ++i) {
            lines.push_back(ftxui::text("10.0.0." + std::to_string(i+1) + "         " + std::to_string(q_dist(state->gen)/10) + "      " + std::to_string(state->gen()%100) + "%"));
        }
        return ftxui::window(ftxui::text(" dnstop "), ftxui::vbox(lines)) | ftxui::flex;
    });
}
