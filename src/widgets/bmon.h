#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>

struct BmonState {
    std::mt19937 gen;
    BmonState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_bmon_widget() {
    auto state = std::make_shared<BmonState>();
    return ftxui::Renderer([state] {
        std::uniform_real_distribution<float> net_dist{0.0f, 100.0f};
        float rx = net_dist(state->gen);
        float tx = net_dist(state->gen);
        return ftxui::window(ftxui::text(" bmon "), 
            ftxui::vbox({
                ftxui::hbox({ftxui::text("RX: "), ftxui::gauge(rx/100.0f) | ftxui::flex | ftxui::color(ftxui::Color::Green), ftxui::text(" " + std::to_string((int)rx) + " MB/s")}),
                ftxui::hbox({ftxui::text("TX: "), ftxui::gauge(tx/100.0f) | ftxui::flex | ftxui::color(ftxui::Color::Red), ftxui::text(" " + std::to_string((int)tx) + " MB/s")})
            })
        ) | ftxui::flex;
    });
}
