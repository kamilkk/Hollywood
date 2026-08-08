#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <chrono>

struct Jp2aState {
    std::mt19937 gen;
    int frame = 0;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    Jp2aState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_jp2a_widget() {
    auto state = std::make_shared<Jp2aState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(150)) {
            state->last_update = now;
            state->frame = (state->frame + 1) % 4;
        }
        
        ftxui::Color col = (state->frame % 2 == 0) ? ftxui::Color::White : ftxui::Color::GrayLight;
        ftxui::Elements art;
        if (state->frame == 0 || state->frame == 2) {
            art = {
                ftxui::text("      .---.") | ftxui::color(col),
                ftxui::text("     / | | \\\\") | ftxui::color(col),
                ftxui::text("    |  | |  |") | ftxui::color(col),
                ftxui::text("    |  | |  |") | ftxui::color(col),
                ftxui::text("    |__|_|__|") | ftxui::color(col),
                ftxui::text("    (_______)") | ftxui::color(col)
            };
        } else if (state->frame == 1) {
            art = {
                ftxui::text("      .---.") | ftxui::color(col),
                ftxui::text("    -( | | )-") | ftxui::color(col),
                ftxui::text("    |  | |  |") | ftxui::color(col),
                ftxui::text("    |  | |  |") | ftxui::color(col),
                ftxui::text("    |__|_|__|") | ftxui::color(col),
                ftxui::text("    (_______)") | ftxui::color(col)
            };
        } else {
            art = {
                ftxui::text("      .---.") | ftxui::color(col),
                ftxui::text("     / | | \\\\") | ftxui::color(col),
                ftxui::text("   -(  | |  )-") | ftxui::color(col),
                ftxui::text("    |  | |  |") | ftxui::color(col),
                ftxui::text("    |__|_|__|") | ftxui::color(col),
                ftxui::text("    (_______)") | ftxui::color(col)
            };
        }
        return ftxui::window(ftxui::text(" jp2a "), ftxui::vbox(art) | ftxui::center) | ftxui::flex;
    });
}
