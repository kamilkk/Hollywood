#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <vector>
#include <string>
#include <chrono>

struct ShaState {
    std::vector<std::string> lines;
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    ShaState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_sha256_widget() {
    auto state = std::make_shared<ShaState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(50)) {
            state->last_update = now;
            static const char chars[] = "0123456789abcdef";
            std::uniform_int_distribution<> c_dist{0, 15};
            std::string hash = "";
            for(int i=0; i<64; ++i) hash += chars[c_dist(state->gen)];
            
            state->lines.push_back(hash + "  file_" + std::to_string(state->gen()%1000) + ".bin");
            if(state->lines.size() > 25) state->lines.erase(state->lines.begin());
        }
        
        ftxui::Elements dom;
        for(auto& l : state->lines) dom.push_back(ftxui::text(l) | ftxui::color(ftxui::Color::Cyan));
        return ftxui::window(ftxui::text(" sha256sum "), ftxui::vbox(dom)) | ftxui::flex;
    });
}
