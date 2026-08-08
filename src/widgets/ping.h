#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <string>
#include <vector>

struct PingState {
    std::vector<std::string> lines;
    int seq = 1;
    std::mt19937 gen;
    PingState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_ping_widget() {
    auto state = std::make_shared<PingState>();
    return ftxui::Renderer([state] {
        std::uniform_real_distribution<float> time_dist{1.0f, 50.0f};
        
        std::string line = "64 bytes from 8.8.8.8: icmp_seq=" + std::to_string(state->seq++) + 
                           " ttl=115 time=" + std::to_string((int)time_dist(state->gen)) + "." + std::to_string(state->gen()%10) + " ms";
        
        state->lines.push_back(line);
        if (state->lines.size() > 20) state->lines.erase(state->lines.begin());

        ftxui::Elements dom_lines;
        for (const auto& l : state->lines) {
            dom_lines.push_back(ftxui::text(l) | ftxui::color(ftxui::Color::White));
        }
        return ftxui::window(ftxui::text(" ping 8.8.8.8 "), ftxui::vbox(dom_lines)) | ftxui::flex;
    });
}