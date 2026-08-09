#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
extern bool g_show_headers;
extern bool g_single_mode;
#include <random>
#include <memory>
#include <string>
#include <vector>
#include <chrono>

struct PingTarget {
    std::string domain;
    int bytes;
    ftxui::Color color;
    int seq = 1;
};

struct PingLine {
    std::string text;
    ftxui::Color color;
};

struct PingState {
    std::vector<PingLine> lines;
    std::vector<PingTarget> targets;
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();

    PingState() : gen(std::random_device{}()) {
        const char* domains[] = {
            "gibson.com", "ellingson.net", "davinci.org", "crashoverride.tv", 
            "acidburn.io", "cerealkiller.gov", "phantom.net", "lordnikon.com", 
            "joey.io", "plague.net", "babbage.org", "razor.io", "blade.com", 
            "othello.net", "hal.com", "unix.org", "mainframe.gov", "cyberdelia.tv", 
            "dexter.net", "eugene.com"
        };
        int bytes_options[] = {24, 32, 48, 64, 96};
        ftxui::Color color_options[] = {
            ftxui::Color::RGB(60, 179, 113),  // Medium Sea Green
            ftxui::Color::RGB(70, 130, 180),  // Steel Blue
            ftxui::Color::RGB(205, 92, 92),   // Indian Red
            ftxui::Color::RGB(218, 165, 32),  // Goldenrod
            ftxui::Color::RGB(153, 50, 204),  // Dark Orchid
            ftxui::Color::RGB(95, 158, 160)   // Cadet Blue
        };
        
        std::uniform_int_distribution<> d_dist(0, 19);
        std::uniform_int_distribution<> b_dist(0, 4);
        std::uniform_int_distribution<> c_dist(0, 5);
        std::uniform_int_distribution<> num_dist(3, 6); // 3 to 6 concurrent pings
        
        int num_targets = num_dist(gen);
        for (int i = 0; i < num_targets; ++i) {
            targets.push_back({
                domains[d_dist(gen)],
                bytes_options[b_dist(gen)],
                color_options[c_dist(gen)],
                1
            });
        }
    }
};

inline ftxui::Component create_ping_widget() {
    auto state = std::make_shared<PingState>();
    return ftxui::Renderer([state] {
        int h = (g_single_mode ? ftxui::Terminal::Size().dimy : (ftxui::Terminal::Size().dimy / 2)) - 2;
        if (h < 5) h = 5;

        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(80)) {
            state->last_update = now;
            
            // Randomly select one of the active targets to receive a ping response this tick
            std::uniform_int_distribution<> target_dist(0, state->targets.size() - 1);
            auto& t = state->targets[target_dist(state->gen)];
            
            std::uniform_real_distribution<float> time_dist{1.0f, 50.0f};
            std::string line = std::to_string(t.bytes) + " bytes from " + t.domain + 
                               ": icmp_seq=" + std::to_string(t.seq++) + 
                               " ttl=115 time=" + std::to_string((int)time_dist(state->gen)) + "." + std::to_string(state->gen()%10) + " ms";
                               
            state->lines.push_back({line, t.color});
        }
        
        while (state->lines.size() > static_cast<size_t>(h)) {
            state->lines.erase(state->lines.begin());
        }

        ftxui::Elements dom_lines;
        for (const auto& l : state->lines) {
            dom_lines.push_back(ftxui::text(l.text) | ftxui::color(l.color));
        }
        return (g_show_headers ? ftxui::window(ftxui::text(" ping (multiplexed) "), ftxui::vbox(dom_lines)) : ftxui::border(ftxui::vbox(dom_lines))) | ftxui::flex;
    });
}
