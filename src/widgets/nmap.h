#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <vector>
#include <string>
#include <chrono>

struct NmapState {
    std::vector<std::string> lines;
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    NmapState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_nmap_widget() {
    auto state = std::make_shared<NmapState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(100)) {
            state->last_update = now;
            const char* ports[] = {"22/tcp open ssh", "80/tcp open http", "443/tcp open https", "3306/tcp open mysql"};
            std::uniform_int_distribution<> p_dist{0, 3};
            
            state->lines.push_back(ports[p_dist(state->gen)]);
            if(state->lines.size() > 25) state->lines.erase(state->lines.begin());
        }
        
        ftxui::Elements dom;
        for(auto& l : state->lines) dom.push_back(ftxui::text(l) | ftxui::color(ftxui::Color::White));
        return ftxui::window(ftxui::text(" nmap "), ftxui::vbox(dom)) | ftxui::flex;
    });
}
