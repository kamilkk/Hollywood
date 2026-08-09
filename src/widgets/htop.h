#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
extern bool g_show_headers;
extern bool g_single_mode;
#include <random>
#include <memory>
#include <vector>
#include <string>
#include <iomanip>
#include <sstream>
#include <chrono>

struct HtopProc {
    int pid;
    std::string user;
    std::string cmd;
    float cpu;
    float mem;
    int time_s;
};

struct HtopState {
    std::mt19937 gen;
    std::vector<float> cpus = {0,0,0,0};
    std::vector<ftxui::Color> cpu_colors;
    std::vector<HtopProc> procs;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    
    HtopState() : gen(std::random_device{}()) {
        std::vector<ftxui::Color> palette = {
            ftxui::Color::Cyan, ftxui::Color::Magenta, 
            ftxui::Color::GreenLight, ftxui::Color::BlueLight,
            ftxui::Color::Yellow, ftxui::Color::RedLight
        };
        std::uniform_int_distribution<> c_dist{0, (int)palette.size()-1};
        for(int i=0; i<4; ++i) cpu_colors.push_back(palette[c_dist(gen)]);

        std::vector<std::string> users = {"root", "user", "www-data", "syslog", "mail", "zero-cool", "acid-burn"};
        std::vector<std::string> cmds = {"gibson", "nginx", "docker", "python3", "ssh", "bash", "kworker/0:1", "da-vinci", "hack-the-planet"};
        
        std::uniform_int_distribution<> pid_dist{100, 99999};
        std::uniform_int_distribution<> usr_dist{0, (int)users.size()-1};
        std::uniform_int_distribution<> cmd_dist{0, (int)cmds.size()-1};
        std::uniform_real_distribution<float> cpu_dist{0.0f, 100.0f};
        std::uniform_real_distribution<float> mem_dist{0.1f, 15.0f};
        std::uniform_int_distribution<> time_dist{0, 3600};

        for(int i=0; i<100; ++i) {
            procs.push_back({
                pid_dist(gen), users[usr_dist(gen)], cmds[cmd_dist(gen)],
                cpu_dist(gen), mem_dist(gen), time_dist(gen)
            });
        }
    }
};

inline ftxui::Color get_usage_color(float usage) {
    if (usage >= 80.0f) return ftxui::Color::Red;
    if (usage >= 50.0f) return ftxui::Color::Yellow;
    if (usage >= 20.0f) return ftxui::Color::Green;
    return ftxui::Color::White;
}

inline std::string format_time(int seconds) {
    int m = seconds / 60;
    int s = seconds % 60;
    std::stringstream ss;
    ss << m << ":" << std::setfill('0') << std::setw(2) << s << ".00";
    return ss.str();
}

inline ftxui::Component create_htop_widget() {
    auto state = std::make_shared<HtopState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(200)) {
            state->last_update = now;
            std::uniform_real_distribution<float> cpu_dist{0.1f, 1.0f};
            for(int i=0; i<4; ++i) state->cpus[i] = cpu_dist(state->gen);
            
            // Sort CPUs as well (Heatmap Sorting)
            std::sort(state->cpus.begin(), state->cpus.end(), std::greater<float>());
            
            // Randomly jiggle proc usages
            std::uniform_real_distribution<float> jiggle{-5.0f, 5.0f};
            for(auto& p : state->procs) {
                p.cpu += jiggle(state->gen);
                if(p.cpu < 0.0f) p.cpu = 0.0f;
                if(p.cpu > 100.0f) p.cpu = 100.0f;
                p.time_s += 1; // Increase simulated time
            }
            
            // Sort by CPU
            std::sort(state->procs.begin(), state->procs.end(), 
                [](const HtopProc& a, const HtopProc& b) { return a.cpu > b.cpu; });
        }
        
        ftxui::Elements bars;
        for (int i = 0; i < 4; ++i) {
            float usage_pct = state->cpus[i] * 100.0f;
            ftxui::Color c = get_usage_color(usage_pct);
            
            // Patterned bar (Norton Utilities DOS style)
            int bar_width = 50;
            int filled = (int)(state->cpus[i] * bar_width);
            std::string pattern = "";
            for(int j=0; j<bar_width; ++j) {
                pattern += (j < filled) ? "█" : "░";
            }
            
            bars.push_back(
                ftxui::hbox({
                    ftxui::text("CPU" + std::to_string(i) + " ["),
                    ftxui::text(pattern) | ftxui::color(c),
                    ftxui::text(std::string("] ") + std::to_string((int)usage_pct) + "%")
                })
            );
        }
        
        int max_h = (g_single_mode ? ftxui::Terminal::Size().dimy : (ftxui::Terminal::Size().dimy / 2)) - 2;
        int proc_count = max_h - 6; // 4 CPUs + 1 separator + 1 header = 6 lines overhead
        if (proc_count < 1) proc_count = 1;
        
        ftxui::Elements procs;
        procs.push_back(ftxui::text("  PID USER       PRI  NI  VIRT   RES S  CPU%  MEM%   TIME+  Command") | ftxui::bold);
        for(int i = 0; i < proc_count && i < state->procs.size(); ++i) {
            const auto& p = state->procs[i];
            
            std::stringstream ss;
            ss << std::setw(5) << p.pid << " " 
               << std::left << std::setw(10) << p.user << std::right
               << "  20   0  204M  40M R " 
               << std::setw(5) << std::fixed << std::setprecision(1) << p.cpu << " "
               << std::setw(5) << std::fixed << std::setprecision(1) << p.mem << " "
               << std::setw(9) << format_time(p.time_s) << " " 
               << p.cmd;
               
            ftxui::Color c = get_usage_color(p.cpu);
            procs.push_back(ftxui::text(ss.str()) | ftxui::color(c));
        }

        return (g_show_headers ? ftxui::window(ftxui::text(" htop "), ftxui::vbox({
                ftxui::vbox(bars),
                ftxui::separator(),
                ftxui::vbox(procs)
            })) : ftxui::border(ftxui::vbox({
                ftxui::vbox(bars),
                ftxui::separator(),
                ftxui::vbox(procs)
            }))) | ftxui::flex;
    });
}
