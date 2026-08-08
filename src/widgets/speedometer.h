#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <vector>

struct SpeedometerState {
    std::vector<int> history;
    std::mt19937 gen;
    SpeedometerState() : gen(std::random_device{}()) { history.resize(50, 0); }
};

inline ftxui::Component create_speedometer_widget() {
    auto state = std::make_shared<SpeedometerState>();
    return ftxui::Renderer([state] {
        std::uniform_int_distribution<> val_dist{10, 100};
        state->history.push_back(val_dist(state->gen));
        state->history.erase(state->history.begin());
        
        return ftxui::window(ftxui::text(" speedometer "), 
            ftxui::vbox({
                ftxui::text("Network Traffic (eth0)"),
                ftxui::graph([&](int width, int height) {
                    std::vector<int> out(width, 0);
                    for(int i=0; i<width && i<state->history.size(); ++i) {
                        out[i] = state->history[state->history.size() - 1 - i];
                    }
                    return out;
                }) | ftxui::color(ftxui::Color::Yellow) | ftxui::flex
            })
        ) | ftxui::flex;
    });
}
