#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <string>

struct SsState {
    std::mt19937 gen;
    SsState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_ss_widget() {
    auto state = std::make_shared<SsState>();
    return ftxui::Renderer([state] {
        std::uniform_int_distribution<> p_dist{1024, 65535};
        ftxui::Elements lines;
        lines.push_back(ftxui::text("State      Recv-Q Send-Q Local Address:Port Peer Address:Port"));
        for(int i=0; i<15; ++i) {
            std::string st = (state->gen()%10 < 8) ? "ESTAB" : "TIME-WAIT";
            lines.push_back(ftxui::text(st + "      0      0      10.0.0.1:" + std::to_string(p_dist(state->gen)) + "    192.168.1.1:" + std::to_string(p_dist(state->gen))));
        }
        return ftxui::window(ftxui::text(" ss "), ftxui::vbox(lines)) | ftxui::flex;
    });
}
