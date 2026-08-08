#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <vector>
#include <string>
#include <chrono>

struct GeoIpState {
    std::vector<std::string> lines;
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    GeoIpState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_geoip_widget() {
    auto state = std::make_shared<GeoIpState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(100)) {
            state->last_update = now;
            const char* countries[] = {"United States (US)", "Germany (DE)", "Japan (JP)", "Brazil (BR)", "Australia (AU)"};
            std::uniform_int_distribution<> ip_dist{1, 254};
            std::uniform_int_distribution<> c_dist{0, 4};
            
            std::string ip = std::to_string(ip_dist(state->gen)) + "." + std::to_string(ip_dist(state->gen)) + ".0.1";
            std::string line = ip + " : " + countries[c_dist(state->gen)];
            
            state->lines.push_back(line);
            if(state->lines.size() > 25) state->lines.erase(state->lines.begin());
        }
        
        ftxui::Elements dom;
        for(auto& l : state->lines) dom.push_back(ftxui::text(l) | ftxui::color(ftxui::Color::BlueLight));
        return ftxui::window(ftxui::text(" geoip "), ftxui::vbox(dom)) | ftxui::flex;
    });
}
