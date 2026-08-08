#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/terminal.hpp>
#include <random>
#include <memory>
#include <string>
#include <vector>
#include <chrono>

struct MinerState {
    std::vector<ftxui::Element> lines;
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    MinerState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_cryptominer_widget() {
    auto state = std::make_shared<MinerState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(100)) {
            state->last_update = now;
            int h = ftxui::Terminal::Size().dimy / 2 - 4;
            if(h < 5) h = 5;
            
            static const char chars[] = "0123456789abcdef";
            std::uniform_int_distribution<> c_dist{0, 15};
            std::string hash = "";
            for(int i=0; i<64; ++i) hash += chars[c_dist(state->gen)];
            
            if (state->gen() % 100 < 5) {
                state->lines.push_back(ftxui::text(">>> BLOCK ACCEPTED! Reward: 12.5 BTC <<<") | ftxui::color(ftxui::Color::Yellow) | ftxui::bold);
            } else {
                state->lines.push_back(ftxui::text("Mining... Hash: " + hash) | ftxui::color(ftxui::Color::Cyan));
            }
            
            if (state->lines.size() > h) state->lines.erase(state->lines.begin());
        }
        
        return ftxui::window(ftxui::text(" cryptominer "), ftxui::vbox(state->lines)) | ftxui::flex;
    });
}
