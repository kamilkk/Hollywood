#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <string>
#include <vector>
#include <iomanip>
#include <sstream>
#include <chrono>

struct HexState {
    std::vector<std::string> lines;
    uint32_t offset = 0;
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    HexState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_hexdump_widget() {
    auto state = std::make_shared<HexState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(100)) {
            state->last_update = now;
            std::uniform_int_distribution<> byte_dist{0, 255};
            std::stringstream ss;
            ss << std::setfill('0') << std::setw(8) << std::hex << state->offset << "  ";
            state->offset += 16;
            std::string ascii = "|";
            for (int i = 0; i < 16; ++i) {
                int b = byte_dist(state->gen);
                ss << std::setfill('0') << std::setw(2) << std::hex << b << " ";
                if (i == 7) ss << " ";
                ascii += (b >= 32 && b <= 126) ? (char)b : '.';
            }
            ascii += "|";
            ss << " " << ascii;
            state->lines.push_back(ss.str());
            if (state->lines.size() > 20) state->lines.erase(state->lines.begin());
        }

        ftxui::Elements dom_lines;
        for (const auto& line : state->lines) {
            dom_lines.push_back(ftxui::text(line) | ftxui::color(ftxui::Color::Green));
        }
        return ftxui::window(ftxui::text(" hexdump "), ftxui::vbox(dom_lines)) | ftxui::flex;
    });
}
