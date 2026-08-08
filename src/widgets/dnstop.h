#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <vector>
#include <chrono>

struct DnstopState {
    std::mt19937 gen;
    int q_new = 0, q_tot = 0;
    std::vector<int> counts, pct;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    DnstopState() : gen(std::random_device{}()) {
        counts.resize(10); pct.resize(10);
    }
};

inline ftxui::Component create_dnstop_widget() {
    auto state = std::make_shared<DnstopState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(200)) {
            state->last_update = now;
            std::uniform_int_distribution<> q_dist{100, 5000};
            state->q_new = q_dist(state->gen);
            state->q_tot = q_dist(state->gen)*10;
            for(int i=0; i<10; ++i) {
                state->counts[i] = q_dist(state->gen)/10;
                state->pct[i] = state->gen()%100;
            }
        }
        
        ftxui::Elements lines;
        lines.push_back(ftxui::text("Queries: " + std::to_string(state->q_new) + " new, " + std::to_string(state->q_tot) + " total"));
        lines.push_back(ftxui::separator());
        lines.push_back(ftxui::text("Sources          Count      %"));
        for(int i=0; i<10; ++i) {
            lines.push_back(ftxui::text("10.0.0." + std::to_string(i+1) + "         " + std::to_string(state->counts[i]) + "      " + std::to_string(state->pct[i]) + "%"));
        }
        return ftxui::window(ftxui::text(" dnstop "), ftxui::vbox(lines)) | ftxui::flex;
    });
}
