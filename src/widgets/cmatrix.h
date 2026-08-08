#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <string>
#include <vector>
#include <chrono>

struct MatrixState {
    std::vector<std::string> grid;
    std::mt19937 gen;
    std::uniform_int_distribution<> char_dist{33, 126};
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    int width = 80;
    int height = 25;
    MatrixState() : gen(std::random_device{}()) {
        grid.resize(height, std::string(width, ' '));
    }
};

inline ftxui::Component create_cmatrix_widget() {
    auto state = std::make_shared<MatrixState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(100)) {
            state->last_update = now;
            for(int y = state->height - 1; y > 0; --y) {
                state->grid[y] = state->grid[y-1];
            }
            std::string top(state->width, ' ');
            for(int x = 0; x < state->width; ++x) {
                if (state->gen() % 10 < 2) top[x] = (char)state->char_dist(state->gen);
            }
            state->grid[0] = top;
        }

        ftxui::Elements rows;
        for (const auto& row : state->grid) {
            rows.push_back(ftxui::text(row) | ftxui::color(ftxui::Color::Green));
        }
        return ftxui::window(ftxui::text(" cmatrix "), ftxui::vbox(rows)) | ftxui::flex;
    });
}
