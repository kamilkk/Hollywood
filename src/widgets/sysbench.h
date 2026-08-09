#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
extern bool g_show_headers;
extern bool g_single_mode;
#include <ftxui/screen/terminal.hpp>
#include <random>
#include <memory>
#include <vector>
#include <chrono>

struct SysbenchState {
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    
    std::vector<int> cpu_hist;
    std::vector<int> mem_hist;
    std::vector<int> disk_hist;
    
    int cpu_val = 50;
    int mem_val = 50;
    int disk_val = 5;
    
    void tick() {
        // CPU: wild organic random walk (spiky)
        if (gen() % 5 == 0) {
            cpu_val += (gen() % 60) - 30; // large spike/drop
        } else {
            cpu_val += (gen() % 20) - 10; // normal walk
        }
        if (cpu_val < 10) cpu_val = 10 + gen() % 15;
        if (cpu_val > 100) cpu_val = 100 - gen() % 10;
        
        // Mem: very erratic
        if (gen() % 3 == 0) {
            mem_val = (cpu_val * 0.8) + (gen() % 40) - 20;
        } else {
            mem_val += (gen() % 30) - 15;
        }
        if (mem_val < 5) mem_val = 5 + gen() % 10;
        if (mem_val > 100) mem_val = 100;
        
        // Disk: huge bursts
        if (gen() % 8 == 0) {
            disk_val = 70 + gen() % 30; // 70-100
        } else {
            disk_val = disk_val * 0.5; // fast decay
            if (disk_val < 2) disk_val = 2;
        }
        
        cpu_hist.push_back(cpu_val);
        mem_hist.push_back(mem_val);
        disk_hist.push_back(disk_val);
        
        if (cpu_hist.size() > 400) cpu_hist.erase(cpu_hist.begin());
        if (mem_hist.size() > 400) mem_hist.erase(mem_hist.begin());
        if (disk_hist.size() > 400) disk_hist.erase(disk_hist.begin());
    }
    
    SysbenchState() : gen(std::random_device{}()) {
        for(int i=0; i<400; ++i) tick(); // pre-fill graphs
    }
};

inline ftxui::Component create_sysbench_widget() {
    auto state = std::make_shared<SysbenchState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(100)) {
            state->last_update = now;
            state->tick();
        }
        
        int total_h = (g_single_mode ? ftxui::Terminal::Size().dimy : (ftxui::Terminal::Size().dimy / 2)) - 4; 
        if (total_h < 6) total_h = 6;
        int total_w = (g_single_mode ? ftxui::Terminal::Size().dimx : (ftxui::Terminal::Size().dimx / 2)) - 2; 
        if (total_w < 20) total_w = 20;
        
        int top_h = total_h / 2;
        int bot_h = total_h - top_h - 1; 
        
        int left_w = total_w / 2;
        int right_w = total_w - left_w - 1; 
        
        auto build_pattern_chart = [](const std::vector<int>& history, ftxui::Color color, int height, int width) {
            ftxui::Elements rows;
            for (int y = height - 1; y >= 0; --y) {
                std::string row_str = "";
                for (int x = 0; x < width; ++x) {
                    int hist_idx = static_cast<int>(history.size()) - width + x;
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
        
        auto cpu_graph = ftxui::vbox({
            ftxui::hbox({
                ftxui::text(" DA_VINCI CPU ") | ftxui::color(ftxui::Color::Red) | ftxui::bold,
                ftxui::filler(),
                ftxui::text("[ " + std::to_string(state->cpu_val) + "% ] ") | ftxui::color(ftxui::Color::GrayLight)
            }),
            build_pattern_chart(state->cpu_hist, ftxui::Color::Red, top_h, total_w)
        });
        
        auto mem_graph = ftxui::vbox({
            ftxui::hbox({
                ftxui::text(" GIBSON VRAM ") | ftxui::color(ftxui::Color::Yellow) | ftxui::bold,
                ftxui::filler(),
                ftxui::text("[ " + std::to_string(state->mem_val) + "GB/s ] ") | ftxui::color(ftxui::Color::GrayLight)
            }),
            build_pattern_chart(state->mem_hist, ftxui::Color::Yellow, bot_h, left_w)
        });
        
        auto disk_graph = ftxui::vbox({
            ftxui::hbox({
                ftxui::text(" GARBAGE I/O ") | ftxui::color(ftxui::Color::Blue) | ftxui::bold,
                ftxui::filler(),
                ftxui::text("[ " + std::to_string(state->disk_val * 10) + "MB/s ] ") | ftxui::color(ftxui::Color::GrayLight)
            }),
            build_pattern_chart(state->disk_hist, ftxui::Color::Blue, bot_h, right_w)
        });
        
        return (g_show_headers ? ftxui::window(ftxui::text(" sysbench "), ftxui::vbox({
                cpu_graph,
                ftxui::separator(),
                ftxui::hbox({
                    mem_graph,
                    ftxui::separator(),
                    disk_graph
                })
            })) : ftxui::border(ftxui::vbox({
                cpu_graph,
                ftxui::separator(),
                ftxui::hbox({
                    mem_graph,
                    ftxui::separator(),
                    disk_graph
                })
            }))) | ftxui::flex;
    });
}
