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

namespace {
    inline std::string iotop_pad_left(std::string s, int width) {
        if (static_cast<int>(s.size()) >= width) return s.substr(0, width);
        return std::string(width - s.size(), ' ') + s;
    }

    inline std::string iotop_pad_right(std::string s, int width) {
        if (static_cast<int>(s.size()) >= width) return s.substr(0, width);
        return s + std::string(width - s.size(), ' ');
    }

    inline std::string iotop_to_s(float val, int precision, std::string suffix) {
        std::stringstream ss;
        ss << std::fixed << std::setprecision(precision) << val << suffix;
        return ss.str();
    }
    
    inline std::string iotop_format_rate(float val) {
        if (val >= 1000.0f) return iotop_to_s(val / 1000.0f, 2, " G/s");
        if (val >= 1.0f) return iotop_to_s(val, 2, " M/s");
        return iotop_to_s(val * 1000.0f, 2, " K/s");
    }
    
    inline std::string iotop_format_row(std::string pid, std::string prio, std::string user, std::string read, std::string write, std::string swap, std::string io, std::string cmd) {
        return 
            iotop_pad_left(pid, 5) + " " + 
            iotop_pad_left(prio, 4) + " " + 
            iotop_pad_right(user, 9) + " " + 
            iotop_pad_left(read, 11) + " " + 
            iotop_pad_left(write, 11) + " " + 
            iotop_pad_left(swap, 8) + " " + 
            iotop_pad_left(io, 7) + " " + 
            cmd;
    }
}

struct IotopProc {
    int pid;
    std::string prio;
    std::string user;
    float disk_read;
    float disk_write;
    float swapin;
    float io_percent;
    std::string cmd;
};

struct IotopState {
    std::mt19937 gen;
    float total_read = 0.0f;
    float total_write = 0.0f;
    std::vector<IotopProc> procs;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    
    IotopState() : gen(std::random_device{}()) {
        const char* cmds[] = {
            "bruteforce_rsa", "dd if=/dev/urandom", "fsck /dev/sda1", 
            "tar -czvf exfil.tar", "shred -u syslog", "nc -lvp 4444", 
            "nmap -sS -p-", "hydra -l admin", "john --wordlist", 
            "kworker/u4:2", "jbd2/sda1-8", "auditd"
        };
        const char* users[] = {"root", "root", "root", "crash", "acid_burn", "phantom", "sys", "daemon"};
        const char* prios[] = {"be/4", "be/3", "rt/0", "idle", "be/7"};
        
        for(int i=0; i<100; ++i) {
            procs.push_back({
                static_cast<int>(100 + gen() % 30000),
                prios[gen() % 5],
                users[gen() % 8],
                0.0f, 0.0f, 0.0f, 0.0f,
                cmds[gen() % 12]
            });
        }
    }
};

inline ftxui::Component create_iotop_widget() {
    auto state = std::make_shared<IotopState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(300)) {
            state->last_update = now;
            
            std::uniform_real_distribution<float> fdist(0.0f, 1.0f);
            std::uniform_int_distribution<> spike(0, 20);

            // Wandering totals
            state->total_read += (fdist(state->gen) - 0.5f) * 10.0f;
            state->total_write += (fdist(state->gen) - 0.5f) * 10.0f;
            if(spike(state->gen) == 0) state->total_read += 150.0f;
            if(spike(state->gen) == 1) state->total_write += 150.0f;
            
            // Gravity to baseline
            state->total_read += (15.0f - state->total_read) * 0.1f;
            state->total_write += (15.0f - state->total_write) * 0.1f;
            if (state->total_read < 0) state->total_read = 0.0f;
            if (state->total_write < 0) state->total_write = 0.0f;
            
            for (auto& p : state->procs) {
                if (state->gen() % 10 == 0) {
                    p.disk_read = fdist(state->gen) * 50.0f;
                    p.disk_write = fdist(state->gen) * 50.0f;
                    if(spike(state->gen) == 0) p.disk_write += 200.0f; // Big IO burst
                    p.io_percent = (p.disk_read + p.disk_write) / 2.0f;
                    if(p.io_percent > 99.9f) p.io_percent = 99.9f;
                } else {
                    p.disk_read *= 0.8f; // fade out quickly
                    p.disk_write *= 0.8f;
                    p.io_percent *= 0.8f;
                }
                
                if (state->gen() % 50 == 0) p.swapin = fdist(state->gen) * 5.0f;
                else p.swapin *= 0.9f;
            }
            
            std::sort(state->procs.begin(), state->procs.end(), [](const IotopProc& a, const IotopProc& b) {
                return a.io_percent > b.io_percent;
            });
        }
        
        ftxui::Elements lines;
        
        // Summary Header
        lines.push_back(ftxui::hbox({
            ftxui::text(" Total DISK READ : ") | ftxui::bold | ftxui::color(ftxui::Color::GrayLight),
            ftxui::text(iotop_pad_left(iotop_format_rate(state->total_read), 11)) | ftxui::color(ftxui::Color::Cyan) | ftxui::bold,
            ftxui::text(" | ") | ftxui::color(ftxui::Color::GrayDark),
            ftxui::text("Total DISK WRITE : ") | ftxui::bold | ftxui::color(ftxui::Color::GrayLight),
            ftxui::text(iotop_pad_left(iotop_format_rate(state->total_write), 11)) | ftxui::color(ftxui::Color::Cyan) | ftxui::bold
        }));
        
        lines.push_back(ftxui::separator());
        
        // Table Header
        std::string header = iotop_format_row("PID", "PRIO", "USER", "DISK READ", "DISK WRITE", "SWAPIN", "IO>", "COMMAND");
        lines.push_back(ftxui::text(header) | ftxui::color(ftxui::Color::Black) | ftxui::bgcolor(ftxui::Color::GrayLight) | ftxui::bold);
        
        // Process List
        for (int i = 0; i < static_cast<int>(state->procs.size()); ++i) {
            const auto& p = state->procs[i];
            std::string row = iotop_format_row(
                std::to_string(p.pid),
                p.prio,
                p.user,
                iotop_format_rate(p.disk_read),
                iotop_format_rate(p.disk_write),
                iotop_to_s(p.swapin, 2, " %"),
                iotop_to_s(p.io_percent, 2, " %"),
                p.cmd
            );
            
            ftxui::Color c = ftxui::Color::White;
            if (p.io_percent > 80.0f) c = ftxui::Color::RGB(205, 92, 92); // High IO is red
            else if (i < 3) c = ftxui::Color::RGB(60, 179, 113); // Top 3 green
            else c = ftxui::Color::GrayLight;
            
            lines.push_back(ftxui::text(row) | ftxui::color(c));
        }
        
        return (g_show_headers ? ftxui::window(ftxui::text(" iotop "), ftxui::vbox(lines)) : ftxui::border(ftxui::vbox(lines))) | ftxui::flex;
    });
}
