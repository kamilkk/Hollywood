#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <chrono>

struct BmonState {
    std::mt19937 gen;
    float rx = 0, tx = 0;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    BmonState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_bmon_widget() {
    auto state = std::make_shared<BmonState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(100)) {
            state->last_update = now;
            std::uniform_real_distribution<float> net_dist{0.0f, 100.0f};
            state->rx = net_dist(state->gen);
            state->tx = net_dist(state->gen);
        }
        return ftxui::window(ftxui::text(" bmon "), 
            ftxui::vbox({
                ftxui::hbox({ftxui::text("RX: "), ftxui::gauge(state->rx/100.0f) | ftxui::flex | ftxui::color(ftxui::Color::Green), ftxui::text(" " + std::to_string((int)state->rx) + " MB/s")}),
                ftxui::hbox({ftxui::text("TX: "), ftxui::gauge(state->tx/100.0f) | ftxui::flex | ftxui::color(ftxui::Color::Red), ftxui::text(" " + std::to_string((int)state->tx) + " MB/s")})
            })
        ) | ftxui::flex;
    });
}
