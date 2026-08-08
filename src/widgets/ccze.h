#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <vector>
#include <string>
#include <chrono>

struct CczeState {
    std::vector<ftxui::Element> lines;
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    CczeState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_ccze_widget() {
    auto state = std::make_shared<CczeState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(100)) {
            state->last_update = now;
            const char* msgs[] = {"WARN Disk space low", "ERROR Segmentation fault", "INFO Starting service", "DEBUG Loaded plugin"};
            ftxui::Color colors[] = {ftxui::Color::Yellow, ftxui::Color::Red, ftxui::Color::BlueLight, ftxui::Color::GrayDark};
            std::uniform_int_distribution<> m_dist{0, 3};
            
            int idx = m_dist(state->gen);
            state->lines.push_back(ftxui::text(msgs[idx]) | ftxui::color(colors[idx]));
            if(state->lines.size() > 25) state->lines.erase(state->lines.begin());
        }
        
        return ftxui::window(ftxui::text(" ccze "), ftxui::vbox(state->lines)) | ftxui::flex;
    });
}
