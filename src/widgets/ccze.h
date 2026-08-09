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
    inline std::string ccze_pad_right(std::string s, int width) {
        if (static_cast<int>(s.size()) >= width) return s.substr(0, width);
        return s + std::string(width - s.size(), ' ');
    }
    
    inline std::string ccze_get_time() {
        auto now = std::chrono::system_clock::now();
        std::time_t now_c = std::chrono::system_clock::to_time_t(now);
        std::stringstream ss;
        ss << std::put_time(std::localtime(&now_c), "%H:%M:%S");
        return ss.str();
    }
}

struct CczeLog {
    std::string timestamp;
    std::string facility;
    std::string severity;
    std::string message;
    ftxui::Color color;
};

struct CczeState {
    std::mt19937 gen;
    std::vector<CczeLog> logs;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    
    void add_log() {
        const char* facilities[] = {"kernel", "systemd", "auth", "nginx", "sshd", "docker", "audit"};
        const char* severities[] = {"INFO", "WARN", "ERR", "DEBUG", "CRIT"};
        const char* messages[] = {
            "Connection established", "Invalid password for user root", 
            "Started Session 1337", "Failed to load module", 
            "Segfault at 0x0000000", "Out of memory", 
            "Accepted publickey for admin", "Request blocked by firewall"
        };
        
        ftxui::Color s_cols[] = {ftxui::Color::White, ftxui::Color::Yellow, ftxui::Color::RedLight, ftxui::Color::GrayLight, ftxui::Color::Red};
        
        int f_idx = gen() % 7;
        int s_idx = gen() % 5;
        int m_idx = gen() % 8;
        
        std::string msg = messages[m_idx];
        if (msg.find("user") != std::string::npos || msg.find("Request") != std::string::npos) {
            msg += " from " + std::to_string(gen()%256) + "." + std::to_string(gen()%256) + "." + std::to_string(gen()%256) + "." + std::to_string(gen()%256);
        }
        
        logs.insert(logs.begin(), {
            ccze_get_time(),
            facilities[f_idx],
            severities[s_idx],
            msg,
            s_cols[s_idx]
        });
        
        if (logs.size() > 100) logs.pop_back();
    }
    
    CczeState() : gen(std::random_device{}()) {
        for(int i=0; i<100; ++i) add_log();
    }
};

inline ftxui::Component create_ccze_widget() {
    auto state = std::make_shared<CczeState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(100)) {
            state->last_update = now;
            int burst = 1 + (state->gen() % 3);
            for(int i=0; i<burst; ++i) {
                state->add_log();
            }
        }
        
        ftxui::Elements lines;
        
        for (const auto& l : state->logs) {
            ftxui::Elements msg_elems;
            size_t ip_pos = l.message.find("from ");
            if (ip_pos != std::string::npos) {
                msg_elems.push_back(ftxui::text(l.message.substr(0, ip_pos + 5)) | ftxui::color(l.color));
                msg_elems.push_back(ftxui::text(l.message.substr(ip_pos + 5)) | ftxui::color(ftxui::Color::GreenLight) | ftxui::bold);
            } else {
                msg_elems.push_back(ftxui::text(l.message) | ftxui::color(l.color));
            }
            
            lines.push_back(
                ftxui::hbox({
                    ftxui::text(l.timestamp + " ") | ftxui::color(ftxui::Color::GrayLight),
                    ftxui::text(ccze_pad_right("[" + l.facility + "]", 10) + " ") | ftxui::color(ftxui::Color::Cyan),
                    ftxui::text(ccze_pad_right(l.severity, 6)) | ftxui::color(l.color) | ftxui::bold,
                    ftxui::hbox(msg_elems)
                })
            );
        }
        
        return (g_show_headers ? ftxui::window(ftxui::text(" ccze "), ftxui::vbox(lines)) : ftxui::border(ftxui::vbox(lines))) | ftxui::flex;
    });
}
