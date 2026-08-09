#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
extern bool g_show_headers;
extern bool g_single_mode;
#include <random>
#include <memory>
#include <vector>
#include <chrono>
#include <iomanip>
#include <sstream>

struct SpeedometerState {
    std::string link_name;
    std::vector<int> rx_history;
    std::vector<int> tx_history;
    float current_rx = 20.0f;
    float current_tx = 20.0f;
    float baseline_rx = 30.0f;
    float baseline_tx = 30.0f;
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    
    SpeedometerState() : gen(std::random_device{}()) {
        const char* names[] = {
            "Gibson_Mainframe", "Ellingson_Mineral", "Cyberdelia_Uplink", 
            "Da_Vinci_Satellite", "Acid_Burn_Node", "Crash_Override_Proxy",
            "Phantom_Phreak_Relay", "Cereal_Killer_Net"
        };
        std::uniform_int_distribution<> dist(0, 7);
        link_name = names[dist(gen)];
    }
};

inline ftxui::Component create_speedometer_widget() {
    auto state = std::make_shared<SpeedometerState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(100)) {
            state->last_update = now;
            
            std::uniform_real_distribution<float> jitter{-15.0f, 15.0f};
            std::uniform_int_distribution<> spike(0, 15);
            std::uniform_real_distribution<float> base_wander{-5.0f, 5.0f};
            
            // Random walk with high volatility
            state->current_rx += jitter(state->gen);
            state->current_tx += jitter(state->gen);
            
            // Frequent bursts and drops
            if (spike(state->gen) == 0) state->current_rx += 60.0f;
            if (spike(state->gen) == 1) state->current_tx += 60.0f;
            if (spike(state->gen) == 2) state->current_rx -= 40.0f;
            if (spike(state->gen) == 3) state->current_tx -= 40.0f;
            
            // Wandering baseline
            state->baseline_rx += base_wander(state->gen);
            state->baseline_tx += base_wander(state->gen);
            if(state->baseline_rx < 15.0f) state->baseline_rx = 15.0f; 
            if(state->baseline_rx > 85.0f) state->baseline_rx = 85.0f;
            if(state->baseline_tx < 15.0f) state->baseline_tx = 15.0f; 
            if(state->baseline_tx > 85.0f) state->baseline_tx = 85.0f;

            // Gravity pulling back to wandering baseline
            state->current_rx += (state->baseline_rx - state->current_rx) * 0.15f;
            state->current_tx += (state->baseline_tx - state->current_tx) * 0.15f;
            
            // Clamp 0-100
            if (state->current_rx < 0.0f) state->current_rx = 0.0f;
            if (state->current_rx > 100.0f) state->current_rx = 100.0f;
            if (state->current_tx < 0.0f) state->current_tx = 0.0f;
            if (state->current_tx > 100.0f) state->current_tx = 100.0f;
            
            state->rx_history.push_back(static_cast<int>(state->current_rx));
            state->tx_history.push_back(static_cast<int>(state->current_tx));
            
            if (state->rx_history.size() > 400) state->rx_history.erase(state->rx_history.begin());
            if (state->tx_history.size() > 400) state->tx_history.erase(state->tx_history.begin());
        }
        
        int h = (g_single_mode ? ftxui::Terminal::Size().dimy : (ftxui::Terminal::Size().dimy / 2)) - 2;
        int rx_graph_h = (h - 5) / 2;
        if (rx_graph_h < 2) rx_graph_h = 2;
        int tx_graph_h = h - 5 - rx_graph_h;
        if (tx_graph_h < 2) tx_graph_h = 2;

        auto build_pattern_chart = [](const std::vector<int>& history, ftxui::Color color, int height) {
            int w = (g_single_mode ? ftxui::Terminal::Size().dimx : (ftxui::Terminal::Size().dimx / 2)) - 4;
            if (w < 10) w = 10;
            
            ftxui::Elements rows;
            for (int y = height - 1; y >= 0; --y) {
                std::string row_str = "";
                for (int x = 0; x < w; ++x) {
                    int hist_idx = static_cast<int>(history.size()) - w + x;
                    int val = (hist_idx >= 0 && hist_idx < static_cast<int>(history.size())) ? history[hist_idx] : 0;
                    
                    int cell_bottom = (y * 100) / height;
                    int cell_top = ((y + 1) * 100) / height;
                    
                    if (val >= cell_top) {
                        row_str += "█";
                    } else if (val > cell_bottom) {
                        int portion = val - cell_bottom;
                        int range = cell_top - cell_bottom;
                        if (portion > range * 0.75) row_str += "▓";
                        else if (portion > range * 0.50) row_str += "▒";
                        else row_str += "░";
                    } else {
                        row_str += " ";
                    }
                }
                rows.push_back(ftxui::text(row_str) | ftxui::color(color));
            }
            return ftxui::vbox(rows);
        };

        auto rx_graph = build_pattern_chart(state->rx_history, ftxui::Color::RGB(60, 179, 113), rx_graph_h);
        auto tx_graph = build_pattern_chart(state->tx_history, ftxui::Color::RGB(205, 92, 92), tx_graph_h);

        std::stringstream ss_rx, ss_tx;
        ss_rx << std::fixed << std::setprecision(2) << state->current_rx;
        ss_tx << std::fixed << std::setprecision(2) << state->current_tx;

        auto rx_label = ftxui::hbox({
            ftxui::text(" UPLINK_RX   :: ") | ftxui::color(ftxui::Color::GrayLight),
            ftxui::text(ss_rx.str() + " TB/s") | ftxui::color(ftxui::Color::RGB(60, 179, 113)) | ftxui::bold
        });

        auto tx_label = ftxui::hbox({
            ftxui::text(" DOWNLINK_TX :: ") | ftxui::color(ftxui::Color::GrayLight),
            ftxui::text(ss_tx.str() + " TB/s") | ftxui::color(ftxui::Color::RGB(205, 92, 92)) | ftxui::bold
        });
        
        return (g_show_headers ? ftxui::window(ftxui::text(" speedometer "), ftxui::vbox({
                ftxui::text(" [ LINK :: " + state->link_name + " ]") | ftxui::bold | ftxui::color(ftxui::Color::White),
                ftxui::separator(),
                rx_label,
                rx_graph,
                ftxui::separator(),
                tx_label,
                tx_graph
            })) : ftxui::border(ftxui::vbox({
                ftxui::text(" [ LINK :: " + state->link_name + " ]") | ftxui::bold | ftxui::color(ftxui::Color::White),
                ftxui::separator(),
                rx_label,
                rx_graph,
                ftxui::separator(),
                tx_label,
                tx_graph
            }))) | ftxui::flex;
    });
}
