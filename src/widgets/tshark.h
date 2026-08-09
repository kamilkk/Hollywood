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

struct TsharkState {
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    std::vector<ftxui::Element> lines;
    
    int packet_id = 1;
    float time_offset = 0.0f;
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
    
    void generate_packet() {
        time_offset += (gen() % 100) / 1000.0f;
        char time_buf[16];
        snprintf(time_buf, sizeof(time_buf), "%.3f", time_offset);
        
        std::string src = (gen() % 2 == 0) ? gen_host() : gen_ip();
        std::string dst = (gen() % 2 == 0) ? gen_host() : gen_ip();
        
        src = pad(src, 16);
        dst = pad(dst, 16);
        
        ftxui::Color src_col = isalpha(src[0]) ? ftxui::Color::Magenta : ftxui::Color::GreenLight;
        ftxui::Color dst_col = isalpha(dst[0]) ? ftxui::Color::Magenta : ftxui::Color::GreenLight;
        
        const char* protos[] = {"TCP", "UDP", "ICMP", "TLSv1.3", "DNS", "HTTP"};
        int proto_idx = gen() % 6;
        std::string proto = pad(protos[proto_idx], 8);
        
        ftxui::Color proto_col = ftxui::Color::White;
        if (proto_idx == 0) proto_col = ftxui::Color::Red;
        if (proto_idx == 1) proto_col = ftxui::Color::Yellow;
        if (proto_idx == 2) proto_col = ftxui::Color::Blue;
        if (proto_idx == 3) proto_col = ftxui::Color::Magenta;
        if (proto_idx == 4) proto_col = ftxui::Color::Cyan;
        if (proto_idx == 5) proto_col = ftxui::Color::Green;
        
        std::string len = std::to_string(64 + gen() % 1400);
        
        std::string info = "";
        if (proto_idx == 0) {
            const char* flags[] = {"[SYN]", "[SYN, ACK]", "[ACK]", "[FIN, ACK]", "[RST]"};
            info = std::to_string(1024 + gen()%60000) + " → " + std::to_string(1024 + gen()%60000) + " " +
                   std::string(flags[gen()%5]) + " Seq=" + std::to_string(gen()%1000000) + 
                   " Ack=" + std::to_string(gen()%1000000) + " Win=" + std::to_string(gen()%65535) + 
                   " Len=" + len + " MSS=1460 SACK_PERM=1 TSval=" + std::to_string(gen()%1000000);
        } else if (proto_idx == 1) {
            info = "SrcPort: " + std::to_string(1024 + gen()%60000) + "  DstPort: " + std::to_string(1024 + gen()%60000) + " Length: " + len + " Checksum: 0x" + std::to_string(1000 + gen()%8000) + " [correct]";
        } else if (proto_idx == 2) {
            info = (gen()%2 == 0) ? "Echo (ping) request  id=0x" + std::to_string(1000+gen()%8000) + ", seq=" + std::to_string(gen()%100) + ", ttl=64" 
                                  : "Echo (ping) reply    id=0x" + std::to_string(1000+gen()%8000) + ", seq=" + std::to_string(gen()%100) + ", ttl=64";
        } else if (proto_idx == 3) {
            info = "Application Data, Application Data, Encrypted Alert, Record Layer: Handshake Protocol: Client Hello";
        } else if (proto_idx == 4) {
            info = "Standard query 0x" + std::to_string(1000 + gen()%8000) + " A " + gen_host() + " OPT TSIG [Mac: 0x" + std::to_string(100+gen()%800) + "]";
        } else if (proto_idx == 5) {
            const char* methods[] = {"GET /v1/system/core HTTP/1.1", "POST /api/auth/login HTTP/1.1", "HTTP/1.1 200 OK  (text/html)", "PUT /gibson/upload HTTP/1.1"};
            info = std::string(methods[gen()%4]) + "  User-Agent: Mozilla/5.0  Host: " + gen_host();
        }
        
        std::string id_str = pad(std::to_string(packet_id++), 6);
        std::string time_str = pad(time_buf, 9);
        
        struct Token { std::string text; ftxui::Color color; bool bold = false; };
        std::vector<Token> tokens = {
            {id_str, ftxui::Color::GrayLight},
            {time_str, ftxui::Color::Cyan},
            {src, src_col},
            {" → ", ftxui::Color::GrayLight},
            {dst, dst_col},
            {" ", ftxui::Color::White},
            {proto, proto_col, true},
            {pad(len, 6), ftxui::Color::GrayLight},
            {info, ftxui::Color::White}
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
                pending_burst = 5 + gen() % 25;
                packets_to_gen = 0; 
                return;
            } else {
                pause_ticks = gen() % 2;
            }
        }
        
        for (int i = 0; i < packets_to_gen; ++i) {
            generate_packet();
        }
    }
    
    TsharkState() : gen(std::random_device{}()) {
        for(int i=0; i<30; ++i) generate_packet(); // Pre-fill history
    }
};

inline ftxui::Component create_tshark_widget() {
    auto state = std::make_shared<TsharkState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(50)) {
            state->last_update = now;
            state->tick();
        }
        
        ftxui::Elements dom;
        for(auto& l : state->lines) dom.push_back(l);
        return (g_show_headers ? ftxui::window(ftxui::text(" tshark "), ftxui::vbox(dom)) : ftxui::border(ftxui::vbox(dom))) | ftxui::flex;
    });
}
