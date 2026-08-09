#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
extern bool g_show_headers;
extern bool g_single_mode;
#include <ftxui/screen/terminal.hpp>
#include <random>
#include <memory>
#include <vector>
#include <string>
#include <chrono>

struct NmapState {
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    std::vector<ftxui::Element> lines;
    
    int phase = 0;
    int port_count = 0;
    int pause_ticks = 0;
    
    std::string gen_ip() {
        if (gen() % 4 == 0) return "10.0.0." + std::to_string(gen()%255);
        if (gen() % 4 == 1) return "192.168." + std::to_string(gen()%255) + "." + std::to_string(gen()%255);
        return std::to_string(gen()%255) + "." + std::to_string(gen()%255) + "." + std::to_string(gen()%255) + "." + std::to_string(gen()%255);
    }
    
    std::string gen_host() {
        const char* hosts[] = {
            "gibson.ellingson.com", "acidburn.net", "crashoverride.org", "phantom.phreak.local", 
            "cereal.killer.lan", "lord.nikon.net", "plague.mainframe", "da_vinci_virus.bin",
            "oly.ssw.mainframe", "ny.telefonica.net", "fbi.gov.internal", "root.ellingson.local"
        };
        return hosts[gen() % 12];
    }
    
    void add_line(ftxui::Element el) {
        lines.push_back(el);
        int h = (g_single_mode ? ftxui::Terminal::Size().dimy : (ftxui::Terminal::Size().dimy / 2)) - 3;
        if (h < 5) h = 5;
        while(lines.size() > static_cast<size_t>(h)) {
            lines.erase(lines.begin());
        }
    }
    
    void tick() {
        if (pause_ticks > 0) {
            pause_ticks--;
            return;
        }
        
        if (phase == 0) {
            std::string ip = gen_ip();
            std::string host = gen_host();
            
            add_line(ftxui::text("")); // separator
            add_line(ftxui::hbox({
                ftxui::text("Nmap scan report for ") | ftxui::color(ftxui::Color::White),
                ftxui::text(host) | ftxui::color(ftxui::Color::Magenta) | ftxui::bold,
                ftxui::text(" (" + ip + ")") | ftxui::color(ftxui::Color::Cyan)
            }));
            
            add_line(ftxui::hbox({
                ftxui::text("Host is up (") | ftxui::color(ftxui::Color::GrayLight),
                ftxui::text(std::to_string((gen()%100) / 1000.0) + "s") | ftxui::color(ftxui::Color::Yellow),
                ftxui::text(" latency).") | ftxui::color(ftxui::Color::GrayLight)
            }));
            
            add_line(ftxui::text("PORT      STATE   SERVICE") | ftxui::color(ftxui::Color::BlueLight) | ftxui::bold);
            
            port_count = 3 + gen() % 12;
            phase = 1;
            pause_ticks = 5; // Initial scan delay
            
        } else if (phase == 1) {
            const char* ports[] = {"21/tcp", "22/tcp", "23/tcp", "25/tcp", "53/tcp", "80/tcp", "110/tcp", "139/tcp", "443/tcp", "445/tcp", "3306/tcp", "3389/tcp", "8080/tcp", "8443/tcp", "9000/tcp"};
            const char* services[] = {"ftp", "ssh", "telnet", "smtp", "domain", "http", "pop3", "netbios-ssn", "https", "microsoft-ds", "mysql", "ms-wbt-server", "http-proxy", "https-alt", "cslistener"};
            
            int idx = gen() % 15;
            std::string port = ports[idx];
            std::string srv = services[idx];
            
            while(port.size() < 10) port += " ";
            
            int state_rand = gen() % 100;
            std::string state_str = "open   ";
            ftxui::Color state_col = ftxui::Color::GreenLight;
            if (state_rand < 10) {
                state_str = "closed ";
                state_col = ftxui::Color::RedLight;
            } else if (state_rand < 25) {
                state_str = "filter ";
                state_col = ftxui::Color::Yellow;
            }
            
            ftxui::Color srv_colors[] = {ftxui::Color::White, ftxui::Color::Cyan, ftxui::Color::GrayLight, ftxui::Color::Magenta};
            ftxui::Color srv_col = srv_colors[gen() % 4];
            
            add_line(ftxui::hbox({
                ftxui::text(port) | ftxui::color(ftxui::Color::GreenLight),
                ftxui::text(state_str) | ftxui::color(state_col) | ftxui::bold,
                ftxui::text(srv) | ftxui::color(srv_col)
            }));
            
            port_count--;
            if (port_count <= 0) {
                phase = 2;
                pause_ticks = 3; // Pause before finishing
            } else {
                if (gen() % 3 == 0) pause_ticks = 1 + gen() % 4; // Network stutter
            }
            
        } else if (phase == 2) {
            add_line(ftxui::hbox({
                ftxui::text("Nmap done: 1 IP address scanned in ") | ftxui::color(ftxui::Color::GrayLight),
                ftxui::text(std::to_string(1 + gen()%5) + "." + std::to_string(gen()%99)) | ftxui::color(ftxui::Color::Yellow),
                ftxui::text(" seconds") | ftxui::color(ftxui::Color::GrayLight)
            }));
            
            phase = 0;
            pause_ticks = 8 + gen() % 10; // Pause before next IP
        }
    }
    
    NmapState() : gen(std::random_device{}()) {
        lines.push_back(ftxui::text("Starting Nmap 7.93 ( https://nmap.org )") | ftxui::color(ftxui::Color::GreenLight) | ftxui::bold);
        for(int i=0; i<30; ++i) tick(); // Pre-fill history
    }
};

inline ftxui::Component create_nmap_widget() {
    auto state = std::make_shared<NmapState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(80)) {
            state->last_update = now;
            state->tick();
        }
        
        ftxui::Elements dom;
        for(auto& el : state->lines) {
            dom.push_back(el);
        }
        
        return (g_show_headers ? ftxui::window(ftxui::text(" nmap "), ftxui::vbox(dom)) : ftxui::border(ftxui::vbox(dom))) | ftxui::flex;
    });
}
