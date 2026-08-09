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

namespace {
    inline std::string ss_pad_left(std::string s, int width) {
        if (static_cast<int>(s.size()) >= width) return s.substr(0, width);
        return std::string(width - s.size(), ' ') + s;
    }

    inline std::string ss_pad_right(std::string s, int width) {
        if (static_cast<int>(s.size()) >= width) return s.substr(0, width);
        return s + std::string(width - s.size(), ' ');
    }
    
    inline std::string ss_format_row(std::string netid, std::string state, std::string rq, std::string sq, std::string local, std::string peer, std::string process) {
        return 
            ss_pad_right(netid, 5) + " " +
            ss_pad_right(state, 10) + " " +
            ss_pad_left(rq, 6) + " " +
            ss_pad_left(sq, 6) + " " +
            ss_pad_right(local, 21) + " " +
            ss_pad_right(peer, 21) + " " +
            process;
    }
}

struct SsConn {
    std::string proto;
    std::string state;
    int recv_q;
    int send_q;
    std::string local_addr;
    int local_port;
    std::string peer_addr;
    int peer_port;
    std::string process;
    int pid;
    int fd;
};

struct SsState {
    std::mt19937 gen;
    std::vector<SsConn> conns;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    
    SsState() : gen(std::random_device{}()) {
        const char* protos[] = {"tcp", "tcp", "tcp", "udp", "raw"};
        const char* states[] = {"ESTAB", "ESTAB", "ESTAB", "TIME-WAIT", "LISTEN", "SYN-SENT", "SYN-RECV", "CLOSE-WAIT", "FIN-WAIT-1", "FIN-WAIT-2", "LAST-ACK"};
        const char* procs[] = {"gibson_os", "nginx", "sshd", "da_vinci", "acid_proxy", "kernel_task", "systemd", "nmap", "nc", "hydra", "ruby", "node"};
        
        for(int i=0; i<100; ++i) {
            std::string proto = protos[gen() % 5];
            std::string state = proto == "udp" ? "UNCONN" : states[gen() % 11];
            
            auto rand_ip = [&]() {
                if (gen() % 3 == 0) return "10.0." + std::to_string(gen() % 256) + "." + std::to_string(gen() % 256);
                if (gen() % 3 == 1) return "192.168." + std::to_string(gen() % 256) + "." + std::to_string(gen() % 256);
                return std::to_string(gen() % 256) + "." + std::to_string(gen() % 256) + "." + std::to_string(gen() % 256) + "." + std::to_string(gen() % 256);
            };
            
            int l_port = gen() % 3 == 0 ? (gen() % 1024) : (1024 + gen() % 64000);
            int p_port = gen() % 3 == 0 ? (gen() % 1024) : (1024 + gen() % 64000);
            if (state == "LISTEN") p_port = 0;
            
            conns.push_back({
                proto,
                state,
                state == "ESTAB" && gen() % 5 == 0 ? static_cast<int>(gen() % 1000) : 0,
                state == "ESTAB" && gen() % 5 == 0 ? static_cast<int>(gen() % 1000) : 0,
                state == "LISTEN" ? "0.0.0.0" : rand_ip(),
                l_port,
                state == "LISTEN" ? "0.0.0.0" : rand_ip(),
                p_port,
                procs[gen() % 12],
                static_cast<int>(1000 + gen() % 9000),
                static_cast<int>(3 + gen() % 20)
            });
        }
        
        // Sort so LISTEN and ESTAB are near top
        std::sort(conns.begin(), conns.end(), [](const SsConn& a, const SsConn& b) {
            if (a.state == "LISTEN" && b.state != "LISTEN") return true;
            if (b.state == "LISTEN" && a.state != "LISTEN") return false;
            if (a.state == "ESTAB" && b.state != "ESTAB") return true;
            if (b.state == "ESTAB" && a.state != "ESTAB") return false;
            return a.local_port < b.local_port;
        });
    }
};

inline ftxui::Component create_ss_widget() {
    auto state = std::make_shared<SsState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(500)) {
            state->last_update = now;
            
            // Randomly update socket states
            for (auto& c : state->conns) {
                if (c.state == "ESTAB") {
                    c.recv_q = state->gen() % 10 == 0 ? static_cast<int>(state->gen() % 1000) : 0;
                    c.send_q = state->gen() % 10 == 0 ? static_cast<int>(state->gen() % 1000) : 0;
                    if (state->gen() % 40 == 0) c.state = "TIME-WAIT";
                    else if (state->gen() % 60 == 0) c.state = "CLOSE-WAIT";
                } else if (c.state == "TIME-WAIT" || c.state == "CLOSE-WAIT" || c.state == "SYN-SENT" || c.state == "SYN-RECV") {
                    if (state->gen() % 5 == 0) c.state = "ESTAB";
                    else if (state->gen() % 20 == 0) c.state = "SYN-SENT";
                    else if (state->gen() % 20 == 0) c.state = "SYN-RECV";
                }
            }
            
            // Re-sort dynamically so inactive connections sink to the bottom
            std::sort(state->conns.begin(), state->conns.end(), [](const SsConn& a, const SsConn& b) {
                if (a.state == "LISTEN" && b.state != "LISTEN") return true;
                if (b.state == "LISTEN" && a.state != "LISTEN") return false;
                if (a.state == "ESTAB" && b.state != "ESTAB") return true;
                if (b.state == "ESTAB" && a.state != "ESTAB") return false;
                return a.local_port < b.local_port;
            });
        }
        
        ftxui::Elements lines;
        
        // Header
        std::string header = ss_format_row("Netid", "State", "Recv-Q", "Send-Q", "Local Address:Port", "Peer Address:Port", "Process");
        lines.push_back(ftxui::text(header) | ftxui::color(ftxui::Color::Black) | ftxui::bgcolor(ftxui::Color::GrayLight) | ftxui::bold);
        
        for (const auto& c : state->conns) {
            std::string local = c.local_addr + ":" + (c.local_port == 0 ? "*" : std::to_string(c.local_port));
            std::string peer = c.peer_addr + ":" + (c.peer_port == 0 ? "*" : std::to_string(c.peer_port));
            std::string proc = "users:((\"" + c.process + "\",pid=" + std::to_string(c.pid) + ",fd=" + std::to_string(c.fd) + "))";
            
            std::string row = ss_format_row(
                c.proto,
                c.state,
                std::to_string(c.recv_q),
                std::to_string(c.send_q),
                local,
                peer,
                proc
            );
            
            ftxui::Color col = ftxui::Color::White;
            if (c.state == "ESTAB") col = ftxui::Color::Cyan;
            else if (c.state == "LISTEN") col = ftxui::Color::Green;
            else if (c.state == "SYN-SENT" || c.state == "SYN-RECV") col = ftxui::Color::RedLight;
            else col = ftxui::Color::GrayLight;
            
            lines.push_back(ftxui::text(row) | ftxui::color(col));
        }
        
        return (g_show_headers ? ftxui::window(ftxui::text(" ss "), ftxui::vbox(lines)) : ftxui::border(ftxui::vbox(lines))) | ftxui::flex;
    });
}
