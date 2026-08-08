#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <vector>
#include <string>
#include <chrono>

struct VirusState {
    std::mt19937 gen;
    int x=0, y=0;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    VirusState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_virustracker_widget() {
    auto state = std::make_shared<VirusState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        constexpr int W = 40, H = 20;
        char grid[H][W];
        for(int y=0;y<H;++y) for(int x=0;x<W;++x) grid[y][x] = '.';
        grid[2][2] = '#'; grid[2][3] = '#'; grid[5][8] = '#';
        grid[10][15] = '#'; grid[11][15] = '#'; grid[15][30] = '#';

        if (now - state->last_update > std::chrono::milliseconds(50)) {
            state->last_update = now;
            std::uniform_int_distribution<> move_dist{-1, 1};
            int nx, ny;
            do {
                nx = state->x + move_dist(state->gen);
                ny = state->y + move_dist(state->gen);
                if(nx < 0) nx = 0; if(nx >= W) nx = W-1;
                if(ny < 0) ny = 0; if(ny >= H) ny = H-1;
            } while (grid[ny][nx] == '#'); // Validation Loop
            state->x = nx; state->y = ny;
        }
        
        grid[state->y][state->x] = 'V';

        ftxui::Elements lines;
        for(int y=0;y<H;++y) {
            std::string l; for(int x=0;x<W;++x) l += grid[y][x];
            lines.push_back(ftxui::text(l) | ftxui::color(ftxui::Color::Red));
        }
        return ftxui::window(ftxui::text(" virustracker "), ftxui::vbox(std::move(lines)) | ftxui::center) | ftxui::flex;
    });
}
