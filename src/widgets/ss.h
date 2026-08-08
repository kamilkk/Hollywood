#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <string>
#include <chrono>

struct SsState {
    std::mt19937 gen;
    std::vector<int> ports1, ports2;
    std::vector<bool> estab;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    SsState() : gen(std::random_device{}()) {
        ports1.resize(15); ports2.resize(15); estab.resize(15);
    }
};

inline ftxui::Component create_ss_widget() {
    auto state = std::make_shared<SsState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(200)) {
            state->last_update = now;
            std::uniform_int_distribution<> p_dist{1024, 65535};
            for(int i=0; i<15; ++i) {
                state->ports1[i] = p_dist(state->gen);
                state->ports2[i] = p_dist(state->gen);
                state->estab[i] = (state->gen()%10 < 8);
            }
        }
        
        ftxui::Elements lines;
        lines.push_back(ftxui::text("State      Recv-Q Send-Q Local Address:Port Peer Address:Port"));
        for(int i=0; i<15; ++i) {
            std::string st = state->estab[i] ? "ESTAB    " : "TIME-WAIT";
            lines.push_back(ftxui::text(st + "  0      0      10.0.0.1:" + std::to_string(state->ports1[i]) + "    192.168.1.1:" + std::to_string(state->ports2[i])));
        }
        return ftxui::window(ftxui::text(" ss "), ftxui::vbox(lines)) | ftxui::flex;
    });
}
