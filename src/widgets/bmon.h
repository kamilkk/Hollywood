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
#include <iomanip>
#include <sstream>

struct BmonIface {
    std::string name;
    float rx;
    float tx;
};

struct BmonState {
    std::mt19937 gen;
    std::vector<BmonIface> ifaces;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    
    BmonState() : gen(std::random_device{}()) {}
};

inline ftxui::Color get_bmon_color(float usage) {
    if (usage >= 80.0f) return ftxui::Color::RGB(205, 92, 92);   // Indian Red
    if (usage >= 50.0f) return ftxui::Color::RGB(218, 165, 32);  // Goldenrod
    if (usage >= 20.0f) return ftxui::Color::RGB(60, 179, 113);  // Medium Sea Green
    return ftxui::Color::RGB(70, 130, 180);                      // Steel Blue
}

inline ftxui::Component create_bmon_widget() {
    auto state = std::make_shared<BmonState>();
    return ftxui::Renderer([state] {
        int h = (g_single_mode ? ftxui::Terminal::Size().dimy : (ftxui::Terminal::Size().dimy / 2)) - 2;
        int w = (g_single_mode ? ftxui::Terminal::Size().dimx : (ftxui::Terminal::Size().dimx / 2)) - 2;
        int bar_width = w - 32;
        if (bar_width < 10) bar_width = 10;
        
        int target_ifaces = h / 2; // 2 rows per interface (RX and TX)
        if (target_ifaces < 1) target_ifaces = 1;
        
        const char* bmon_names[] = {
            "Gibson_ETH", "Ellingson_WLAN", "DaVinci_NET", "Crash_O_VLAN", 
            "Acid_Burn_TUN", "Cereal_K_PPP", "Phantom_WAN", "Lord_Nikon_LAN",
            "Joey_ETH", "Plague_NET", "Babbage_LAN", "Razor_WAN", 
            "Blade_WLAN", "Othello_VLAN", "Hal_TUN", "Unix_PPP", 
            "Mainframe_ETH", "Cyberdelia_LAN", "Dexter_WLAN", "Eugene_NET"
        };
        
        while (state->ifaces.size() < target_ifaces) {
            int idx = state->ifaces.size() % 20;
            std::uniform_real_distribution<float> init_dist{0.0f, 100.0f};
            state->ifaces.push_back({bmon_names[idx], init_dist(state->gen), init_dist(state->gen)});
        }
        while (state->ifaces.size() > target_ifaces) {
            state->ifaces.pop_back();
        }

        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(300)) { // Slower updates
            state->last_update = now;
            std::uniform_real_distribution<float> jitter{-15.0f, 15.0f};
            
            for(auto& iface : state->ifaces) {
                iface.rx += jitter(state->gen);
                iface.tx += jitter(state->gen);
                if (iface.rx < 0.0f) iface.rx = 0.0f;
                if (iface.rx > 100.0f) iface.rx = 100.0f;
                if (iface.tx < 0.0f) iface.tx = 0.0f;
                if (iface.tx > 100.0f) iface.tx = 100.0f;
            }
        }
        
        ftxui::Elements rows;
        for (const auto& iface : state->ifaces) {
            int filled_rx = (int)((iface.rx / 100.0f) * bar_width);
            std::string pat_rx = "";
            for(int j=0; j<bar_width; ++j) pat_rx += (j < filled_rx) ? "█" : "░";
            
            int filled_tx = (int)((iface.tx / 100.0f) * bar_width);
            std::string pat_tx = "";
            for(int j=0; j<bar_width; ++j) pat_tx += (j < filled_tx) ? "█" : "░";

            std::stringstream ss_rx, ss_tx;
            ss_rx << std::setw(3) << (int)iface.rx << " MB/s";
            ss_tx << std::setw(3) << (int)iface.tx << " MB/s";
            
            std::string padded_name = iface.name;
            if (padded_name.size() < 14) padded_name.append(14 - padded_name.size(), ' ');

            rows.push_back(
                ftxui::hbox({
                    ftxui::text(padded_name + " RX [") | ftxui::color(ftxui::Color::GrayLight),
                    ftxui::text(pat_rx) | ftxui::color(get_bmon_color(iface.rx)),
                    ftxui::text("] " + ss_rx.str()) | ftxui::color(ftxui::Color::GrayLight)
                })
            );
            rows.push_back(
                ftxui::hbox({
                    ftxui::text(padded_name + " TX [") | ftxui::color(ftxui::Color::GrayLight),
                    ftxui::text(pat_tx) | ftxui::color(get_bmon_color(iface.tx)),
                    ftxui::text("] " + ss_tx.str()) | ftxui::color(ftxui::Color::GrayLight)
                })
            );
        }

        return (g_show_headers ? ftxui::window(ftxui::text(" bmon "), ftxui::vbox(rows)) : ftxui::border(ftxui::vbox(rows))) | ftxui::flex;
    });
}
