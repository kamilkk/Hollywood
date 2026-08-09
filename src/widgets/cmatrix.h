#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
extern bool g_show_headers;
extern bool g_single_mode;
#include <random>
#include <memory>
#include <string>
#include <vector>
#include <chrono>

struct MatrixDrop {
    int x;
    int y;
    int length;
};

struct MatrixCell {
    char c = ' ';
    float intensity = 0.0f;
};

struct MatrixState {
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    int width = 0;
    int height = 0;
    std::vector<std::vector<MatrixCell>> grid;
    std::vector<MatrixDrop> drops;

    MatrixState() : gen(std::random_device{}()) {}
    
    char random_char() {
        const char chars[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz!@#$%^&*()_+-=[]{}|;:,.<>?";
        std::uniform_int_distribution<> dist(0, sizeof(chars) - 2);
        return chars[dist(gen)];
    }
};

inline ftxui::Color get_matrix_color(float intensity) {
    if (intensity >= 0.9f) return ftxui::Color::White;          // Head
    if (intensity >= 0.6f) return ftxui::Color::GreenLight;     // Glow
    if (intensity >= 0.3f) return ftxui::Color::Green;          // Body
    if (intensity >= 0.1f) return ftxui::Color::RGB(0, 100, 0); // Fading tail
    return ftxui::Color::Default;
}

inline ftxui::Component create_cmatrix_widget() {
    auto state = std::make_shared<MatrixState>();
    return ftxui::Renderer([state] {
        int w = (g_single_mode ? ftxui::Terminal::Size().dimx : (ftxui::Terminal::Size().dimx / 2)) - 2;
        int h = (g_single_mode ? ftxui::Terminal::Size().dimy : (ftxui::Terminal::Size().dimy / 2)) - 2;
        if (w < 10) w = 10;
        if (h < 5) h = 5;

        // Resize grid dynamically
        if (state->width != w || state->height != h) {
            state->grid.assign(h, std::vector<MatrixCell>(w));
            state->width = w;
            state->height = h;
            state->drops.clear(); 
        }

        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(30)) { // 30ms for faster dropping
            state->last_update = now;
            
            std::uniform_real_distribution<float> glitch_prob(0.0f, 1.0f);
            
            // Fade existing cells and occasionally glitch them
            for(int y = 0; y < h; ++y) {
                for(int x = 0; x < w; ++x) {
                    if (state->grid[y][x].intensity > 0.0f) {
                        state->grid[y][x].intensity -= 0.05f; // Fade out slowly
                        if (state->grid[y][x].intensity < 0.0f) state->grid[y][x].intensity = 0.0f;
                        
                        // Glitch effect: randomly change characters that are visible
                        if (glitch_prob(state->gen) < 0.05f) {
                            state->grid[y][x].c = state->random_char();
                        }
                    }
                }
            }
            
            // Spawn new drops (frequent)
            int num_spawns = std::uniform_int_distribution<>(0, 3)(state->gen);
            for(int i = 0; i < num_spawns; ++i) {
                std::uniform_int_distribution<> x_dist(0, w - 1);
                std::uniform_int_distribution<> len_dist(5, 15);
                state->drops.push_back({x_dist(state->gen), 0, len_dist(state->gen)});
            }
            
            // Move drops
            for (auto it = state->drops.begin(); it != state->drops.end(); ) {
                if (it->y < h) {
                    state->grid[it->y][it->x].c = state->random_char();
                    state->grid[it->y][it->x].intensity = 1.0f; // Head brightness
                }
                it->y += 1;
                
                if (it->y - it->length > h) {
                    it = state->drops.erase(it);
                } else {
                    ++it;
                }
            }
        }

        ftxui::Elements rows;
        for (int y = 0; y < h; ++y) {
            ftxui::Elements cols;
            for (int x = 0; x < w; ++x) {
                float i = state->grid[y][x].intensity;
                if (i <= 0.0f) {
                    cols.push_back(ftxui::text(" "));
                } else {
                    std::string s(1, state->grid[y][x].c);
                    cols.push_back(ftxui::text(s) 
                                   | ftxui::color(get_matrix_color(i)) 
                                   | (i >= 0.9f ? ftxui::bold : ftxui::nothing));
                }
            }
            rows.push_back(ftxui::hbox(cols));
        }
        
        return (g_show_headers ? ftxui::window(ftxui::text(" cmatrix "), ftxui::vbox(rows)) : ftxui::border(ftxui::vbox(rows))) | ftxui::flex;
    });
}
