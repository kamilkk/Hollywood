#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <vector>

struct SysbenchState {
    std::vector<int> history;
    std::mt19937 gen;
    SysbenchState() : gen(std::random_device{}()) { history.resize(50, 0); }
};

inline ftxui::Component create_sysbench_widget() {
    auto state = std::make_shared<SysbenchState>();
    return ftxui::Renderer([state] {
        std::uniform_int_distribution<> val_dist{1000, 5000};
        state->history.push_back(val_dist(state->gen));
        state->history.erase(state->history.begin());
        
        return ftxui::window(ftxui::text(" sysbench "), 
            ftxui::vbox({
                ftxui::text("CPU stress test (events/sec)"),
                ftxui::graph([&](int width, int height) {
                    std::vector<int> out(width, 0);
                    for(int i=0; i<width && i<state->history.size(); ++i) {
                        out[i] = state->history[state->history.size() - 1 - i] / 100;
                    }
                    return out;
                }) | ftxui::color(ftxui::Color::Magenta) | ftxui::flex
            })
        ) | ftxui::flex;
    });
}
