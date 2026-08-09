#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
extern bool g_show_headers;
extern bool g_single_mode;
#include <ftxui/screen/terminal.hpp>
#include <random>
#include <memory>
#include <string>
#include <vector>
#include <chrono>

struct MinerState {
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    std::vector<ftxui::Element> lines;
    
    std::vector<std::string> current_hash;
    int flash_ticks = 0;
    
    std::string random_hex(int count) {
        static const char chars[] = "0123456789ABCDEF";
        std::string s;
        for(int i=0; i<count; ++i) s += chars[gen() % 16];
        return s;
    }
    
    void tick(int max_w, int max_h) {
        if (flash_ticks > 0) {
            flash_ticks--;
        } else {
            int hex_cols = max_w / 3;
            if (hex_cols < 4) hex_cols = 4;
            
            int matrix_rows = (max_h - 1) / 2;
            if (matrix_rows < 2) matrix_rows = 2;
            
            current_hash.clear();
            for(int i=0; i<matrix_rows; ++i) {
                std::string row = "";
                for (int j=0; j<hex_cols; ++j) {
                    row += random_hex(2) + " ";
                }
                current_hash.push_back(row);
            }
            
            if (gen() % 30 == 0) {
                flash_ticks = 10; 
                current_hash[0] = "00 00 00 00 " + current_hash[0].substr(12);
                
                auto log = ftxui::hbox({
                    ftxui::text("[GIBSON_NODE] "),
                    ftxui::filler(),
                    ftxui::text(">>> BLOCK SOLVED! <<< (+12.5 BTC)") | ftxui::bold
                }) | ftxui::color(ftxui::Color::Yellow);
                lines.push_back(log);
            } else {
                if (gen() % 2 == 0) {
                    int gpu = gen() % 4;
                    int temp = 70 + gen() % 25;
                    float hashrate = 80.0f + (gen() % 400) / 10.0f;
                    
                    char hr_buf[32];
                    snprintf(hr_buf, sizeof(hr_buf), "%5.1f MH/s", hashrate);
                    
                    ftxui::Color col = ftxui::Color::GrayLight;
                    if (temp > 90) col = ftxui::Color::Red; // overheat warning!
                    
                    auto log = ftxui::hbox({
                        ftxui::text("[GPU" + std::to_string(gpu) + "] ") | ftxui::color(ftxui::Color::GrayDark),
                        ftxui::text(std::to_string(temp) + "C | ") | ftxui::color(col),
                        ftxui::text(hr_buf) | ftxui::color(ftxui::Color::GrayLight),
                        ftxui::filler(),
                        ftxui::text("-> 0000" + random_hex(8) + " ") | ftxui::color(ftxui::Color::Cyan),
                        ftxui::text("[OK]") | ftxui::color(ftxui::Color::GreenLight)
                    });
                    
                    lines.push_back(log);
                }
            }
        }
        
        int log_h = max_h - current_hash.size() - 1; 
        if (log_h < 1) log_h = 1;
        while(lines.size() > static_cast<size_t>(log_h)) {
            lines.erase(lines.begin());
        }
    }
    
    MinerState() : gen(std::random_device{}()) {
        for(int i=0; i<30; ++i) tick(40, 20); // pre-fill history
    }
};

inline ftxui::Component create_cryptominer_widget() {
    auto state = std::make_shared<MinerState>();
    return ftxui::Renderer([state] {
        int max_w = (g_single_mode ? ftxui::Terminal::Size().dimx : (ftxui::Terminal::Size().dimx / 2)) - 2;
        if (max_w < 20) max_w = 20;
        int max_h = (g_single_mode ? ftxui::Terminal::Size().dimy : (ftxui::Terminal::Size().dimy / 2)) - 2;
        if (max_h < 5) max_h = 5;
        
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(50)) {
            state->last_update = now;
            state->tick(max_w, max_h);
        }
        
        ftxui::Color mat_col = (state->flash_ticks > 0) ? ftxui::Color::Yellow : ftxui::Color::Green;
        ftxui::Elements mat_els;
        for (size_t i=0; i<state->current_hash.size(); ++i) {
            mat_els.push_back(ftxui::text(state->current_hash[i]) | ftxui::color(mat_col) | ftxui::bold);
        }
        
        ftxui::Elements final_dom;
        final_dom.push_back(ftxui::vbox(mat_els));
        final_dom.push_back(ftxui::separator());
        for(auto& l : state->lines) final_dom.push_back(l);
        
        return (g_show_headers ? ftxui::window(ftxui::text(" cryptominer "), ftxui::vbox(final_dom)) : ftxui::border(ftxui::vbox(final_dom))) | ftxui::flex;
    });
}
