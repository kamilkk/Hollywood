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

struct SyslogMsg {
    std::string timestamp;
    std::string daemon;
    std::string level;
    std::string message;
    ftxui::Color color;
};

struct SyslogState {
    std::vector<SyslogMsg> lines;
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    SyslogState() : gen(std::random_device{}()) {}
};

inline std::string get_current_timestamp() {
    auto now = std::chrono::system_clock::now();
    std::time_t now_c = std::chrono::system_clock::to_time_t(now);
    std::tm* now_tm = std::localtime(&now_c);
    std::stringstream ss;
    ss << std::put_time(now_tm, "%b %d %H:%M:%S");
    return ss.str();
}

inline ftxui::Component create_syslog_widget() {
    auto state = std::make_shared<SyslogState>();
    return ftxui::Renderer([state] {
        int h = (g_single_mode ? ftxui::Terminal::Size().dimy : (ftxui::Terminal::Size().dimy / 2)) - 2;
        if (h < 5) h = 5;

        auto now = std::chrono::steady_clock::now();
        // Randomize the update rate so the logs feel natural and bursty
        std::uniform_int_distribution<> delay_dist{20, 400};
        
        static int next_delay = 100;
        if (std::chrono::duration_cast<std::chrono::milliseconds>(now - state->last_update).count() > next_delay) {
            state->last_update = now;
            next_delay = delay_dist(state->gen); // Pick next delay
            
            const char* daemons[] = {
                "kernel", "sshd", "nginx", "gibson_os", "da_vinci_monitor", 
                "crash_override_fw", "acid_burn_proxy", "cereal_killer_net"
            };

            const char* levels[] = {"INFO", "WARN", "ERROR", "CRIT", "DEBUG"};
            ftxui::Color level_colors[] = {
                ftxui::Color::GrayLight,          // INFO
                ftxui::Color::RGB(218, 165, 32),  // WARN (Goldenrod)
                ftxui::Color::RGB(205, 92, 92),   // ERROR (Indian Red)
                ftxui::Color::RGB(255, 0, 100),   // CRIT (Hot Pink)
                ftxui::Color::RGB(95, 158, 160)   // DEBUG (Cadet Blue)
            };

            const char* messages[] = {
                "Unauthorized access attempt detected from 192.168.0.104",
                "Bypassing firewall protocols on port 22...",
                "Garbage file expanding, disk space critical",
                "Connection established with Cyberdelia_LAN",
                "Decryption of RSA-4096 key started (ETA: 2h)",
                "Kernel panic: da-vinci virus detected in memory",
                "User 'root' logged in from 10.0.0.5",
                "Failed password for user 'admin' from 172.16.0.4",
                "System memory corrupted at 0x0000FA34",
                "Network interface eth0 link down",
                "Routing table updated: default gateway unreachable",
                "Compiling payload in /tmp/.hidden...",
                "Executing backdoor script",
                "Session opened for user 'crash_override'",
                "Data exfiltration started (Rate: 45 MB/s)",
                "Initializing neural net handshake",
                "Accessing mainframe via backdoor port 443"
            };

            std::uniform_int_distribution<> d_dist(0, std::size(daemons) - 1);
            std::uniform_int_distribution<> l_dist(0, std::size(levels) - 1);
            std::uniform_int_distribution<> m_dist(0, std::size(messages) - 1);
            
            int lvl_idx = l_dist(state->gen);
            // Bias towards INFO and DEBUG, less errors
            if (lvl_idx >= 2 && state->gen() % 3 != 0) lvl_idx = 0; 
            
            state->lines.push_back({
                get_current_timestamp(),
                daemons[d_dist(state->gen)],
                levels[lvl_idx],
                messages[m_dist(state->gen)],
                level_colors[lvl_idx]
            });
        }
        
        while (state->lines.size() > static_cast<size_t>(h)) {
            state->lines.erase(state->lines.begin());
        }

        ftxui::Elements dom;
        for(const auto& l : state->lines) {
            std::string ts = l.timestamp + " ";
            
            std::string daemon = l.daemon;
            if (daemon.size() < 17) daemon.append(17 - daemon.size(), ' ');
            daemon += ": ";
            
            std::string lvl = l.level;
            if (lvl.size() < 5) lvl.append(5 - lvl.size(), ' ');
            lvl = "[" + lvl + "] ";
            
            int w = (g_single_mode ? ftxui::Terminal::Size().dimx : (ftxui::Terminal::Size().dimx / 2)) - 2;
            int max_msg = w - 43; // ts(16) + daemon(19) + lvl(8) = 43
            if (max_msg < 0) max_msg = 0;
            
            std::string msg = l.message;
            if (msg.size() > static_cast<size_t>(max_msg)) {
                msg = msg.substr(0, max_msg);
            }
            
            dom.push_back(
                ftxui::hbox({
                    ftxui::text(ts) | ftxui::color(ftxui::Color::GrayLight),
                    ftxui::text(daemon) | ftxui::color(ftxui::Color::RGB(70, 130, 180)), // Steel Blue
                    ftxui::text(lvl) | ftxui::color(l.color) | ftxui::bold,
                    ftxui::text(msg) | ftxui::color(ftxui::Color::White)
                })
            );
        }
        return (g_show_headers ? ftxui::window(ftxui::text(" syslog "), ftxui::vbox(dom)) : ftxui::border(ftxui::vbox(dom))) | ftxui::flex;
    });
}
