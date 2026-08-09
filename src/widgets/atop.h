#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
extern bool g_show_headers;
extern bool g_single_mode;
#include <random>
#include <memory>
#include <vector>
#include <string>
#include <chrono>
#include <iomanip>
#include <sstream>

struct AtopProc {
    int pid;
    float syscpu;
    float usrcpu;
    int vgrow;
    int rgrow;
    int rddsk;
    int wrdsk;
    int cpu;
    std::string cmd;
};

struct AtopState {
    std::mt19937 gen;
    float cpu_sys, cpu_usr, cpu_irq, cpu_idle;
    float mem_free, mem_cache, mem_dirty;
    int disk_busy, disk_read, disk_write;
    int net_pcki, net_pcko;
    
    std::vector<AtopProc> procs;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    
    AtopState() : gen(std::random_device{}()) {
        const char* cmds[] = {"gibson_os", "nginx", "sshd", "da_vinci", "cereal_killer", "acid_proxy", "override_fw", "kernel_task", "systemd", "xorg", "bash", "grep"};
        for(int i=0; i<100; ++i) { // 100 processes
            procs.push_back({
                static_cast<int>(1000 + gen() % 9000),
                0.0f, 0.0f, 0, 0, 0, 0, 0,
                cmds[gen() % 12]
            });
        }
    }
};

inline std::string pad_left(std::string s, int width) {
    if (static_cast<int>(s.size()) >= width) return s.substr(0, width);
    return std::string(width - s.size(), ' ') + s;
}

inline std::string pad_right(std::string s, int width) {
    if (static_cast<int>(s.size()) >= width) return s.substr(0, width);
    return s + std::string(width - s.size(), ' ');
}

inline std::string to_s(float val, int precision, std::string suffix) {
    std::stringstream ss;
    ss << std::fixed << std::setprecision(precision) << val << suffix;
    return ss.str();
}

inline std::string to_s(int val, std::string suffix) {
    return std::to_string(val) + suffix;
}

inline ftxui::Component create_atop_widget() {
    auto state = std::make_shared<AtopState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(500)) {
            state->last_update = now;
            
            std::uniform_real_distribution<float> fdist(0.0f, 1.0f);
            state->cpu_sys = 5.0f + fdist(state->gen) * 20.0f;
            state->cpu_usr = 10.0f + fdist(state->gen) * 40.0f;
            state->cpu_irq = fdist(state->gen) * 5.0f;
            state->cpu_idle = 100.0f - state->cpu_sys - state->cpu_usr - state->cpu_irq;
            
            state->mem_free = 1.0f + fdist(state->gen) * 5.0f;
            state->mem_cache = 10.0f + fdist(state->gen) * 5.0f;
            state->mem_dirty = fdist(state->gen) * 0.5f;
            
            state->disk_busy = state->gen() % 100;
            state->disk_read = state->gen() % 500;
            state->disk_write = state->gen() % 500;
            
            state->net_pcki = state->gen() % 5000;
            state->net_pcko = state->gen() % 5000;
            
            for(auto& p : state->procs) {
                p.syscpu = fdist(state->gen) * 0.5f;
                p.usrcpu = fdist(state->gen) * 1.5f;
                p.vgrow = (state->gen() % 10) == 0 ? static_cast<int>(state->gen() % 50) : 0;
                p.rgrow = (state->gen() % 10) == 0 ? static_cast<int>(state->gen() % 50) : 0;
                p.rddsk = (state->gen() % 5) == 0 ? static_cast<int>(state->gen() % 100) : 0;
                p.wrdsk = (state->gen() % 5) == 0 ? static_cast<int>(state->gen() % 100) : 0;
                p.cpu = static_cast<int>((p.syscpu + p.usrcpu) * 10.0f); // fake cpu%
                
                // Add some gravity so processes don't constantly jump around randomly
                p.cpu += static_cast<int>(fdist(state->gen) * 5.0f); 
            }
            
            // Sort processes by CPU
            std::sort(state->procs.begin(), state->procs.end(), [](const AtopProc& a, const AtopProc& b) {
                return a.cpu > b.cpu;
            });
        }
        
        auto build_sys_row = [](std::string header, std::vector<std::pair<std::string, std::string>> cells) {
            ftxui::Elements elements;
            elements.push_back(ftxui::text(header) | ftxui::color(ftxui::Color::Cyan) | ftxui::bold);
            elements.push_back(ftxui::text(" | ") | ftxui::color(ftxui::Color::GrayDark));
            for (size_t i = 0; i < cells.size(); ++i) {
                elements.push_back(ftxui::text(pad_right(cells[i].first, 5)) | ftxui::color(ftxui::Color::GrayLight));
                elements.push_back(ftxui::text(" "));
                
                ftxui::Color val_col = ftxui::Color::White;
                // If value ends in % and > 80, color red
                if (cells[i].second.find("%") != std::string::npos) {
                    try {
                        int v = std::stoi(cells[i].second);
                        if (v > 80) val_col = ftxui::Color::RGB(205, 92, 92);
                    } catch(...) {}
                }
                
                elements.push_back(ftxui::text(pad_left(cells[i].second, 7)) | ftxui::color(val_col) | ftxui::bold);
                
                if (i < cells.size() - 1) {
                    elements.push_back(ftxui::text(" | ") | ftxui::color(ftxui::Color::GrayDark));
                }
            }
            return ftxui::hbox(elements);
        };
        
        ftxui::Elements lines;
        lines.push_back(build_sys_row("PRC", {{"sys", to_s(state->cpu_sys/2.0f, 2, "s")}, {"user", to_s(state->cpu_usr/2.0f, 2, "s")}, {"#proc", "145"}, {"#zombie", "0"}}));
        lines.push_back(build_sys_row("CPU", {{"sys", to_s((int)state->cpu_sys, "%")}, {"user", to_s((int)state->cpu_usr, "%")}, {"irq", to_s((int)state->cpu_irq, "%")}, {"idle", to_s((int)state->cpu_idle, "%")}}));
        lines.push_back(build_sys_row("CPL", {{"avg1", "1.24"}, {"avg5", "0.98"}, {"avg15", "0.75"}, {"csw", to_s(14234 + static_cast<int>(state->gen()%100), "")}}));
        lines.push_back(build_sys_row("MEM", {{"tot", "32.0G"}, {"free", to_s(state->mem_free, 1, "G")}, {"cache", to_s(state->mem_cache, 1, "G")}, {"dirty", to_s(state->mem_dirty, 1, "G")}}));
        lines.push_back(build_sys_row("SWP", {{"tot", "8.0G"}, {"free", "8.0G"}, {"vmcom", "12.4G"}, {"vmlim", "24.0G"}}));
        lines.push_back(build_sys_row("DSK", {{"disk", "sda"}, {"busy", to_s(state->disk_busy, "%")}, {"read", to_s(state->disk_read, "/s")}, {"write", to_s(state->disk_write, "/s")}}));
        lines.push_back(build_sys_row("NET", {{"if", "eth0"}, {"pcki", to_s(state->net_pcki, "")}, {"pcko", to_s(state->net_pcko, "")}, {"sp", "10Gbps"}}));
        
        lines.push_back(ftxui::separator());
        
        // Process List Header
        lines.push_back(ftxui::hbox({
            ftxui::text("  PID SYSCPU USRCPU  VGROW  RGROW  RDDSK  WRDSK   CPU CMD") | ftxui::color(ftxui::Color::Black) | ftxui::bgcolor(ftxui::Color::GrayLight) | ftxui::bold
        }));
        
        // Process List
        for (int i = 0; i < static_cast<int>(state->procs.size()); ++i) {
            const auto& p = state->procs[i];
            std::string row = 
                pad_left(std::to_string(p.pid), 5) + " " +
                pad_left(to_s(p.syscpu, 2, "s"), 6) + " " +
                pad_left(to_s(p.usrcpu, 2, "s"), 6) + " " +
                pad_left(to_s(p.vgrow, "K"), 6) + " " +
                pad_left(to_s(p.rgrow, "K"), 6) + " " +
                pad_left(to_s(p.rddsk, "K"), 6) + " " +
                pad_left(to_s(p.wrdsk, "K"), 6) + " " +
                pad_left(to_s(p.cpu, "%"), 5) + " " +
                p.cmd;
            
            ftxui::Color c = ftxui::Color::White;
            if (p.cpu > 25) c = ftxui::Color::RGB(205, 92, 92); // High CPU is red
            else if (i < 3) c = ftxui::Color::RGB(60, 179, 113); // Top 3 green
            else c = ftxui::Color::GrayLight;
            
            lines.push_back(ftxui::text(row) | ftxui::color(c));
        }
        
        return (g_show_headers ? ftxui::window(ftxui::text(" atop "), ftxui::vbox(lines)) : ftxui::border(ftxui::vbox(lines))) | ftxui::flex;
    });
}
