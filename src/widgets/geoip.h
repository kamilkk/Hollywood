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

struct GeoIpState {
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    std::vector<ftxui::Element> lines;
    
    int pending_burst = 0;
    int pause_ticks = 0;
    
    std::string gen_ip() {
        return std::to_string(gen()%255) + "." + std::to_string(gen()%255) + "." + std::to_string(gen()%255) + "." + std::to_string(gen()%255);
    }
    
    std::string gen_host() {
        const char* hosts[] = {
            "gibson.ellingson", "acidburn.net", "crashoverride.org", "phantom.phreak", 
            "cereal.killer", "lord.nikon", "plague.main", "da_vinci.bin"
        };
        return hosts[gen() % 8];
    }
    
    std::string pad(std::string s, size_t w) {
        if (s.length() > w) return s.substr(0, w);
        return s + std::string(w - s.length(), ' ');
    }
    
    void generate_trace() {
        std::string ip = pad(gen_ip(), 15);
        std::string host = pad(gen_host(), 17);
        
        struct GeoInfo {
            std::string loc;
            std::string coords;
        };
        GeoInfo locations[] = {
            {"New York, USA", "40.71N 74.00W"},
            {"London, GBR", "51.50N 0.12W "},
            {"Tokyo, JPN", "35.67N 139.6E"},
            {"Moscow, RUS", "55.75N 37.61E"},
            {"Berlin, DEU", "52.52N 13.40E"},
            {"Beijing, CHN", "39.90N 116.4E"},
            {"Sydney, AUS", "33.86S 151.2E"},
            {"Paris, FRA", "48.85N 2.35E "},
            {"Dubai, ARE", "25.20N 55.27E"},
            {"Seoul, KOR", "37.56N 126.9E"}
        };
        
        int loc_idx = gen() % 10;
        std::string loc = pad(locations[loc_idx].loc, 15);
        std::string coords = pad(locations[loc_idx].coords, 14);
        
        const char* statuses[] = {"[ LOCK ]", "[ FAILED ]", "[ TRACING ]", "[ ROUTING ]", "[ BYPASS ]"};
        int stat_idx = gen() % 5;
        std::string stat = pad(statuses[stat_idx], 11);
        
        ftxui::Color stat_col = ftxui::Color::White;
        if (stat_idx == 0) stat_col = ftxui::Color::GreenLight;
        if (stat_idx == 1) stat_col = ftxui::Color::RedLight;
        if (stat_idx == 2) stat_col = ftxui::Color::YellowLight;
        if (stat_idx == 3) stat_col = ftxui::Color::BlueLight;
        if (stat_idx == 4) stat_col = ftxui::Color::Magenta;
        
        struct Token { std::string text; ftxui::Color color; bool bold = false; };
        std::vector<Token> tokens = {
            {ip, ftxui::Color::GreenLight, true},
            {" -> ", ftxui::Color::GrayLight},
            {host, ftxui::Color::Magenta},
            {" | ", ftxui::Color::GrayDark},
            {loc, ftxui::Color::Cyan},
            {" | ", ftxui::Color::GrayDark},
            {coords, ftxui::Color::Yellow},
            {" | ", ftxui::Color::GrayDark},
            {stat, stat_col, true}
        };
        
        int max_w = (g_single_mode ? ftxui::Terminal::Size().dimx : (ftxui::Terminal::Size().dimx / 2)) - 2;
        if (max_w < 20) max_w = 20;
        
        ftxui::Elements final_els;
        int current_len = 0;
        
        for (auto& tok : tokens) {
            if (current_len >= max_w) break;
            
            std::string s = tok.text;
            if (current_len + (int)s.length() > max_w) {
                s = s.substr(0, max_w - current_len);
            }
            
            auto el = ftxui::text(s) | ftxui::color(tok.color);
            if (tok.bold) el = el | ftxui::bold;
            
            final_els.push_back(el);
            current_len += s.length();
        }
        
        lines.push_back(ftxui::hbox(final_els));
        
        int h = (g_single_mode ? ftxui::Terminal::Size().dimy : (ftxui::Terminal::Size().dimy / 2)) - 2;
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
        
        int packets_to_gen = 1;
        if (pending_burst > 0) {
            packets_to_gen = pending_burst;
            pending_burst = 0;
            pause_ticks = 2 + gen() % 5;
        } else {
            if (gen() % 10 == 0) {
                pending_burst = 3 + gen() % 15;
                packets_to_gen = 0; 
                return;
            } else {
                pause_ticks = gen() % 2;
            }
        }
        
        for (int i = 0; i < packets_to_gen; ++i) {
            generate_trace();
        }
    }
    
    GeoIpState() : gen(std::random_device{}()) {
        for(int i=0; i<30; ++i) generate_trace(); // Pre-fill history
    }
};

inline ftxui::Component create_geoip_widget() {
    auto state = std::make_shared<GeoIpState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(100)) {
            state->last_update = now;
            state->tick();
        }
        
        ftxui::Elements dom;
        for(auto& l : state->lines) dom.push_back(l);
        return (g_show_headers ? ftxui::window(ftxui::text(" geoip "), ftxui::vbox(dom)) : ftxui::border(ftxui::vbox(dom))) | ftxui::flex;
    });
}
