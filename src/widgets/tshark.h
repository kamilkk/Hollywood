#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <vector>
#include <string>

struct TsharkState {
    std::vector<std::string> lines;
    std::mt19937 gen;
    TsharkState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_tshark_widget() {
    auto state = std::make_shared<TsharkState>();
    return ftxui::Renderer([state] {
        std::uniform_int_distribution<> ip_dist{1, 254};
        std::uniform_int_distribution<> port_dist{1024, 65535};
        
        std::string ip1 = "10.0.0." + std::to_string(ip_dist(state->gen));
        std::string ip2 = "192.168.1." + std::to_string(ip_dist(state->gen));
        std::string line = ip1 + " -> " + ip2 + " TCP 74 " + std::to_string(port_dist(state->gen)) + " > 443 [ACK]";
        
        state->lines.push_back(line);
        if(state->lines.size() > 20) state->lines.erase(state->lines.begin());
        
        ftxui::Elements dom;
        for(auto& l : state->lines) dom.push_back(ftxui::text(l) | ftxui::color(ftxui::Color::CyanLight));
        return ftxui::window(ftxui::text(" tshark "), ftxui::vbox(dom)) | ftxui::flex;
    });
}
