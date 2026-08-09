#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
extern bool g_show_headers;
extern bool g_single_mode;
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
    ftxui::Color color;

    HexState() : gen(std::random_device{}()) {
        std::vector<ftxui::Color> colors = {
            ftxui::Color::GreenLight, 
            ftxui::Color::CyanLight, 
            ftxui::Color::YellowLight, 
            ftxui::Color::MagentaLight
        };
        std::uniform_int_distribution<> dist(0, colors.size() - 1);
        color = colors[dist(gen)];
    }
};

inline ftxui::Component create_hexdump_widget() {
    auto state = std::make_shared<HexState>();
    return ftxui::Renderer([state] {
        int w = (g_single_mode ? ftxui::Terminal::Size().dimx : (ftxui::Terminal::Size().dimx / 2)) - 2;
        int h = (g_single_mode ? ftxui::Terminal::Size().dimy : (ftxui::Terminal::Size().dimy / 2)) - 2;
        if (h < 5) h = 5;
        if (w < 20) w = 20;

        // Calculate how many bytes can fit in the current width:
        // Address (10) + Hex (3*N) + Space (1) + ASCII (N + 2) = 13 + 4N
        int bytes_per_line = (w - 13) / 4;
        if (bytes_per_line < 4) bytes_per_line = 4;

        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(50)) { // 50ms for faster scrolling
            state->last_update = now;
            std::uniform_int_distribution<> byte_dist{0, 255};
            std::stringstream ss;
            ss << std::setfill('0') << std::setw(8) << std::hex << state->offset << "  ";
            state->offset += bytes_per_line;
            
            std::string ascii = "|";
            for (int i = 0; i < bytes_per_line; ++i) {
                int b = byte_dist(state->gen);
                ss << std::setfill('0') << std::setw(2) << std::hex << b << " ";
                ascii += (b >= 32 && b <= 126) ? (char)b : '.';
            }
            ascii += "|";
            ss << " " << ascii;
            state->lines.push_back(ss.str());
        }
        
        // Ensure lines don't exceed current window height if terminal shrinks
        while (state->lines.size() > static_cast<size_t>(h)) {
            state->lines.erase(state->lines.begin());
        }

        ftxui::Elements dom_lines;
        for (const auto& line : state->lines) {
            dom_lines.push_back(ftxui::text(line) | ftxui::color(state->color));
        }
        return (g_show_headers ? ftxui::window(ftxui::text(" hexdump "), ftxui::vbox(dom_lines)) : ftxui::border(ftxui::vbox(dom_lines))) | ftxui::flex;
    });
}
