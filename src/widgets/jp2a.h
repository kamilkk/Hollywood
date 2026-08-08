#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>

struct Jp2aState {
    std::mt19937 gen;
    Jp2aState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_jp2a_widget() {
    auto state = std::make_shared<Jp2aState>();
    return ftxui::Renderer([state] {
        ftxui::Color col = (state->gen()%2==0) ? ftxui::Color::White : ftxui::Color::GrayLight;
        return ftxui::window(ftxui::text(" jp2a "), 
            ftxui::vbox({
                ftxui::text("      .---.") | ftxui::color(col),
                ftxui::text("     / | | \\") | ftxui::color(col),
                ftxui::text("    |  | |  |") | ftxui::color(col),
                ftxui::text("    |  | |  |") | ftxui::color(col),
                ftxui::text("    |__|_|__|") | ftxui::color(col),
                ftxui::text("    (_______)") | ftxui::color(col)
            })
        ) | ftxui::flex;
    });
}
