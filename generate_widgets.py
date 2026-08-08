import os
import re

widgets = {}

widgets['hexdump'] = """#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <string>
#include <vector>
#include <iomanip>
#include <sstream>
#include <chrono>

struct HexState {
    std::vector<std::string> lines;
    uint32_t offset = 0;
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    HexState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_hexdump_widget() {
    auto state = std::make_shared<HexState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(100)) {
            state->last_update = now;
            std::uniform_int_distribution<> byte_dist{0, 255};
            std::stringstream ss;
            ss << std::setfill('0') << std::setw(8) << std::hex << state->offset << "  ";
            state->offset += 16;
            std::string ascii = "|";
            for (int i = 0; i < 16; ++i) {
                int b = byte_dist(state->gen);
                ss << std::setfill('0') << std::setw(2) << std::hex << b << " ";
                if (i == 7) ss << " ";
                ascii += (b >= 32 && b <= 126) ? (char)b : '.';
            }
            ascii += "|";
            ss << " " << ascii;
            state->lines.push_back(ss.str());
            if (state->lines.size() > 20) state->lines.erase(state->lines.begin());
        }

        ftxui::Elements dom_lines;
        for (const auto& line : state->lines) {
            dom_lines.push_back(ftxui::text(line) | ftxui::color(ftxui::Color::Green));
        }
        return ftxui::window(ftxui::text(" hexdump "), ftxui::vbox(dom_lines)) | ftxui::flex;
    });
}
"""

widgets['htop'] = """#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <vector>
#include <chrono>

struct HtopState {
    std::mt19937 gen;
    std::vector<float> cpus = {0,0,0,0};
    std::vector<int> pids;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    HtopState() : gen(std::random_device{}()) {
        std::uniform_int_distribution<> pid_dist{100, 99999};
        for(int i=0; i<15; ++i) pids.push_back(pid_dist(gen));
    }
};

inline ftxui::Component create_htop_widget() {
    auto state = std::make_shared<HtopState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(200)) {
            state->last_update = now;
            std::uniform_real_distribution<float> cpu_dist{0.1f, 1.0f};
            for(int i=0; i<4; ++i) state->cpus[i] = cpu_dist(state->gen);
        }
        
        ftxui::Elements bars;
        for (int i = 0; i < 4; ++i) {
            bars.push_back(
                ftxui::hbox({
                    ftxui::text("CPU" + std::to_string(i) + " ["),
                    ftxui::gauge(state->cpus[i]) | ftxui::flex | ftxui::color(ftxui::Color::Cyan),
                    ftxui::text("]")
                })
            );
        }
        
        ftxui::Elements procs;
        procs.push_back(ftxui::text("PID   USER      PRI  NI  VIRT   RES S CPU% MEM%   TIME+  Command") | ftxui::bold);
        for(int i=0; i<15; ++i) {
            procs.push_back(ftxui::text(std::to_string(state->pids[i]) + " root      20   0  204M  40M R " + std::to_string((int)(state->cpus[i%4]*100)) + ".0  1.0  0:00.01 hollywood"));
        }

        return ftxui::window(ftxui::text(" htop "), 
            ftxui::vbox({
                ftxui::vbox(bars),
                ftxui::separator(),
                ftxui::vbox(procs)
            })
        ) | ftxui::flex;
    });
}
"""

widgets['cmatrix'] = """#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <string>
#include <vector>
#include <chrono>

struct MatrixState {
    std::vector<std::string> grid;
    std::mt19937 gen;
    std::uniform_int_distribution<> char_dist{33, 126};
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    int width = 80;
    int height = 25;
    MatrixState() : gen(std::random_device{}()) {
        grid.resize(height, std::string(width, ' '));
    }
};

inline ftxui::Component create_cmatrix_widget() {
    auto state = std::make_shared<MatrixState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(100)) {
            state->last_update = now;
            for(int y = state->height - 1; y > 0; --y) {
                state->grid[y] = state->grid[y-1];
            }
            std::string top(state->width, ' ');
            for(int x = 0; x < state->width; ++x) {
                if (state->gen() % 10 < 2) top[x] = (char)state->char_dist(state->gen);
            }
            state->grid[0] = top;
        }

        ftxui::Elements rows;
        for (const auto& row : state->grid) {
            rows.push_back(ftxui::text(row) | ftxui::color(ftxui::Color::Green));
        }
        return ftxui::window(ftxui::text(" cmatrix "), ftxui::vbox(rows)) | ftxui::flex;
    });
}
"""

widgets['tree'] = """#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <string>
#include <vector>
#include <chrono>

struct TreeState {
    std::vector<std::string> lines;
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    TreeState() : gen(std::random_device{}()) {
        lines.push_back(".");
    }
};

inline ftxui::Component create_tree_widget() {
    auto state = std::make_shared<TreeState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(100)) {
            state->last_update = now;
            const char* folders[] = {"src", "bin", "lib", "usr", "etc", "var", "opt", "tmp"};
            const char* files[] = {"main.cpp", "config.json", "data.bin", "index.html", "script.sh"};
            std::uniform_int_distribution<> f_dist{0, 7};
            std::uniform_int_distribution<> file_dist{0, 4};
            std::uniform_int_distribution<> depth_dist{0, 3};
            
            int depth = depth_dist(state->gen);
            std::string prefix = "";
            for (int i=0; i<depth; ++i) prefix += "│   ";
            
            bool is_dir = (state->gen() % 2 == 0);
            std::string name = is_dir ? folders[f_dist(state->gen)] : files[file_dist(state->gen)];
            
            std::string branch = (state->gen() % 4 == 0) ? "└── " : "├── ";
            
            state->lines.push_back(prefix + branch + name);
            if (state->lines.size() > 25) state->lines.erase(state->lines.begin() + 1);
        }

        ftxui::Elements dom_lines;
        for (int i = 0; i < state->lines.size(); ++i) {
            auto color = (state->lines[i].find(".") != std::string::npos && i > 0) ? ftxui::Color::Green : ftxui::Color::BlueLight;
            dom_lines.push_back(ftxui::text(state->lines[i]) | ftxui::color(color));
        }
        return ftxui::window(ftxui::text(" tree / "), ftxui::vbox(dom_lines)) | ftxui::flex;
    });
}
"""

widgets['ping'] = """#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <string>
#include <vector>
#include <chrono>

struct PingState {
    std::vector<std::string> lines;
    int seq = 1;
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    PingState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_ping_widget() {
    auto state = std::make_shared<PingState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(100)) {
            state->last_update = now;
            std::uniform_real_distribution<float> time_dist{1.0f, 50.0f};
            std::string line = "64 bytes from 8.8.8.8: icmp_seq=" + std::to_string(state->seq++) + 
                               " ttl=115 time=" + std::to_string((int)time_dist(state->gen)) + "." + std::to_string(state->gen()%10) + " ms";
            state->lines.push_back(line);
            if (state->lines.size() > 20) state->lines.erase(state->lines.begin());
        }

        ftxui::Elements dom_lines;
        for (const auto& l : state->lines) {
            dom_lines.push_back(ftxui::text(l) | ftxui::color(ftxui::Color::White));
        }
        return ftxui::window(ftxui::text(" ping 8.8.8.8 "), ftxui::vbox(dom_lines)) | ftxui::flex;
    });
}
"""

widgets['bmon'] = """#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <chrono>

struct BmonState {
    std::mt19937 gen;
    float rx = 0, tx = 0;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    BmonState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_bmon_widget() {
    auto state = std::make_shared<BmonState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(100)) {
            state->last_update = now;
            std::uniform_real_distribution<float> net_dist{0.0f, 100.0f};
            state->rx = net_dist(state->gen);
            state->tx = net_dist(state->gen);
        }
        return ftxui::window(ftxui::text(" bmon "), 
            ftxui::vbox({
                ftxui::hbox({ftxui::text("RX: "), ftxui::gauge(state->rx/100.0f) | ftxui::flex | ftxui::color(ftxui::Color::Green), ftxui::text(" " + std::to_string((int)state->rx) + " MB/s")}),
                ftxui::hbox({ftxui::text("TX: "), ftxui::gauge(state->tx/100.0f) | ftxui::flex | ftxui::color(ftxui::Color::Red), ftxui::text(" " + std::to_string((int)state->tx) + " MB/s")})
            })
        ) | ftxui::flex;
    });
}
"""

widgets['syslog'] = """#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <vector>
#include <string>
#include <chrono>

struct SyslogState {
    std::vector<std::string> lines;
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    SyslogState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_syslog_widget() {
    auto state = std::make_shared<SyslogState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(100)) {
            state->last_update = now;
            const char* msgs[] = {"kernel: [ 0.000000] Linux version 5.15.0", "sshd: Accepted publickey for root", "systemd: Started Docker Application Container Engine.", "cron: (root) CMD ( /usr/local/bin/update.sh)"};
            std::uniform_int_distribution<> msg_dist{0, 3};
            state->lines.push_back(msgs[msg_dist(state->gen)]);
            if(state->lines.size() > 25) state->lines.erase(state->lines.begin());
        }
        
        ftxui::Elements dom;
        for(auto& l : state->lines) dom.push_back(ftxui::text(l));
        return ftxui::window(ftxui::text(" syslog "), ftxui::vbox(dom)) | ftxui::flex;
    });
}
"""

widgets['speedometer'] = """#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <vector>
#include <chrono>

struct SpeedometerState {
    std::vector<int> history;
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    SpeedometerState() : gen(std::random_device{}()) { history.resize(80, 0); }
};

inline ftxui::Component create_speedometer_widget() {
    auto state = std::make_shared<SpeedometerState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(100)) {
            state->last_update = now;
            std::uniform_int_distribution<> val_dist{10, 100};
            state->history.push_back(val_dist(state->gen));
            state->history.erase(state->history.begin());
        }
        
        return ftxui::window(ftxui::text(" speedometer "), 
            ftxui::vbox({
                ftxui::text("Network Traffic (eth0)"),
                ftxui::graph([&](int width, int height) {
                    std::vector<int> out(width, 0);
                    for(int i=0; i<width && i<state->history.size(); ++i) {
                        out[i] = state->history[state->history.size() - 1 - i];
                    }
                    return out;
                }) | ftxui::color(ftxui::Color::Yellow) | ftxui::flex
            }) | ftxui::flex
        ) | ftxui::flex;
    });
}
"""

widgets['atop'] = """#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <string>
#include <chrono>

struct AtopState {
    std::mt19937 gen;
    float s1, s2, s3, s4, s5, s6, s7;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    AtopState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_atop_widget() {
    auto state = std::make_shared<AtopState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(200)) {
            state->last_update = now;
            std::uniform_int_distribution<> d{1, 99};
            state->s1 = d(state->gen)/10.0f; state->s2 = d(state->gen)/10.0f;
            state->s3 = d(state->gen);       state->s4 = d(state->gen);
            state->s5 = d(state->gen)/10.0f; state->s6 = d(state->gen)/15.0f;
            state->s7 = d(state->gen)/10.0f;
        }
        
        ftxui::Elements lines;
        lines.push_back(ftxui::text("PRC | sys " + std::to_string(state->s1) + "s | user " + std::to_string(state->s2) + "s"));
        lines.push_back(ftxui::text("CPU | sys  " + std::to_string(state->s3) + "% | user  " + std::to_string(state->s4) + "%"));
        lines.push_back(ftxui::text("CPL | avg1 " + std::to_string(state->s5) + " | avg5 " + std::to_string(state->s6)));
        lines.push_back(ftxui::text("MEM | tot 16G | free " + std::to_string(state->s7) + "G"));
        return ftxui::window(ftxui::text(" atop "), ftxui::vbox(lines)) | ftxui::flex;
    });
}
"""

widgets['iotop'] = """#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <string>
#include <chrono>

struct IotopState {
    std::mt19937 gen;
    float read, write;
    std::vector<float> p_read, p_io;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    IotopState() : gen(std::random_device{}()) {
        p_read.resize(10); p_io.resize(10);
    }
};

inline ftxui::Component create_iotop_widget() {
    auto state = std::make_shared<IotopState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(200)) {
            state->last_update = now;
            std::uniform_real_distribution<float> io_dist{0.0f, 50.0f};
            state->read = io_dist(state->gen);
            state->write = io_dist(state->gen);
            for(int i=0; i<10; ++i) {
                state->p_read[i] = io_dist(state->gen);
                state->p_io[i] = io_dist(state->gen);
            }
        }
        
        ftxui::Elements lines;
        lines.push_back(ftxui::text("Total DISK READ: " + std::to_string(state->read) + " M/s | WRITE: " + std::to_string(state->write) + " M/s") | ftxui::bold);
        lines.push_back(ftxui::separator());
        lines.push_back(ftxui::text("  PID  PRIO  USER  DISK READ  DISK WRITE  SWAPIN  IO>    COMMAND"));
        for(int i=0; i<10; ++i) {
            lines.push_back(ftxui::text(" 1337  be/4  root    " + std::to_string(state->p_read[i]) + " M/s    0.00 B/s  0.00 %  " + std::to_string(state->p_io[i]) + " % hollywood"));
        }
        return ftxui::window(ftxui::text(" iotop "), ftxui::vbox(lines)) | ftxui::flex;
    });
}
"""

widgets['ss'] = """#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <string>
#include <chrono>

struct SsState {
    std::mt19937 gen;
    std::vector<int> ports1, ports2;
    std::vector<bool> estab;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    SsState() : gen(std::random_device{}()) {
        ports1.resize(15); ports2.resize(15); estab.resize(15);
    }
};

inline ftxui::Component create_ss_widget() {
    auto state = std::make_shared<SsState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(200)) {
            state->last_update = now;
            std::uniform_int_distribution<> p_dist{1024, 65535};
            for(int i=0; i<15; ++i) {
                state->ports1[i] = p_dist(state->gen);
                state->ports2[i] = p_dist(state->gen);
                state->estab[i] = (state->gen()%10 < 8);
            }
        }
        
        ftxui::Elements lines;
        lines.push_back(ftxui::text("State      Recv-Q Send-Q Local Address:Port Peer Address:Port"));
        for(int i=0; i<15; ++i) {
            std::string st = state->estab[i] ? "ESTAB    " : "TIME-WAIT";
            lines.push_back(ftxui::text(st + "  0      0      10.0.0.1:" + std::to_string(state->ports1[i]) + "    192.168.1.1:" + std::to_string(state->ports2[i])));
        }
        return ftxui::window(ftxui::text(" ss "), ftxui::vbox(lines)) | ftxui::flex;
    });
}
"""

widgets['dnstop'] = """#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <vector>
#include <chrono>

struct DnstopState {
    std::mt19937 gen;
    int q_new = 0, q_tot = 0;
    std::vector<int> counts, pct;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    DnstopState() : gen(std::random_device{}()) {
        counts.resize(10); pct.resize(10);
    }
};

inline ftxui::Component create_dnstop_widget() {
    auto state = std::make_shared<DnstopState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(200)) {
            state->last_update = now;
            std::uniform_int_distribution<> q_dist{100, 5000};
            state->q_new = q_dist(state->gen);
            state->q_tot = q_dist(state->gen)*10;
            for(int i=0; i<10; ++i) {
                state->counts[i] = q_dist(state->gen)/10;
                state->pct[i] = state->gen()%100;
            }
        }
        
        ftxui::Elements lines;
        lines.push_back(ftxui::text("Queries: " + std::to_string(state->q_new) + " new, " + std::to_string(state->q_tot) + " total"));
        lines.push_back(ftxui::separator());
        lines.push_back(ftxui::text("Sources          Count      %"));
        for(int i=0; i<10; ++i) {
            lines.push_back(ftxui::text("10.0.0." + std::to_string(i+1) + "         " + std::to_string(state->counts[i]) + "      " + std::to_string(state->pct[i]) + "%"));
        }
        return ftxui::window(ftxui::text(" dnstop "), ftxui::vbox(lines)) | ftxui::flex;
    });
}
"""

widgets['ccze'] = """#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <vector>
#include <string>
#include <chrono>

struct CczeState {
    std::vector<ftxui::Element> lines;
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    CczeState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_ccze_widget() {
    auto state = std::make_shared<CczeState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(100)) {
            state->last_update = now;
            const char* msgs[] = {"WARN Disk space low", "ERROR Segmentation fault", "INFO Starting service", "DEBUG Loaded plugin"};
            ftxui::Color colors[] = {ftxui::Color::Yellow, ftxui::Color::Red, ftxui::Color::BlueLight, ftxui::Color::GrayDark};
            std::uniform_int_distribution<> m_dist{0, 3};
            
            int idx = m_dist(state->gen);
            state->lines.push_back(ftxui::text(msgs[idx]) | ftxui::color(colors[idx]));
            if(state->lines.size() > 25) state->lines.erase(state->lines.begin());
        }
        
        return ftxui::window(ftxui::text(" ccze "), ftxui::vbox(state->lines)) | ftxui::flex;
    });
}
"""

widgets['sha256'] = """#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <vector>
#include <string>
#include <chrono>

struct ShaState {
    std::vector<std::string> lines;
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    ShaState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_sha256_widget() {
    auto state = std::make_shared<ShaState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(50)) {
            state->last_update = now;
            static const char chars[] = "0123456789abcdef";
            std::uniform_int_distribution<> c_dist{0, 15};
            std::string hash = "";
            for(int i=0; i<64; ++i) hash += chars[c_dist(state->gen)];
            
            state->lines.push_back(hash + "  file_" + std::to_string(state->gen()%1000) + ".bin");
            if(state->lines.size() > 25) state->lines.erase(state->lines.begin());
        }
        
        ftxui::Elements dom;
        for(auto& l : state->lines) dom.push_back(ftxui::text(l) | ftxui::color(ftxui::Color::Cyan));
        return ftxui::window(ftxui::text(" sha256sum "), ftxui::vbox(dom)) | ftxui::flex;
    });
}
"""

widgets['jp2a'] = """#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <chrono>

struct Jp2aState {
    std::mt19937 gen;
    int frame = 0;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    Jp2aState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_jp2a_widget() {
    auto state = std::make_shared<Jp2aState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(150)) {
            state->last_update = now;
            state->frame = (state->frame + 1) % 4;
        }
        
        ftxui::Color col = (state->frame % 2 == 0) ? ftxui::Color::White : ftxui::Color::GrayLight;
        ftxui::Elements art;
        if (state->frame == 0 || state->frame == 2) {
            art = {
                ftxui::text("      .---.") | ftxui::color(col),
                ftxui::text("     / | | \\") | ftxui::color(col),
                ftxui::text("    |  | |  |") | ftxui::color(col),
                ftxui::text("    |  | |  |") | ftxui::color(col),
                ftxui::text("    |__|_|__|") | ftxui::color(col),
                ftxui::text("    (_______)") | ftxui::color(col)
            };
        } else if (state->frame == 1) {
            art = {
                ftxui::text("      .---.") | ftxui::color(col),
                ftxui::text("    -( | | )-") | ftxui::color(col),
                ftxui::text("    |  | |  |") | ftxui::color(col),
                ftxui::text("    |  | |  |") | ftxui::color(col),
                ftxui::text("    |__|_|__|") | ftxui::color(col),
                ftxui::text("    (_______)") | ftxui::color(col)
            };
        } else {
            art = {
                ftxui::text("      .---.") | ftxui::color(col),
                ftxui::text("     / | | \\") | ftxui::color(col),
                ftxui::text("   -(  | |  )-") | ftxui::color(col),
                ftxui::text("    |  | |  |") | ftxui::color(col),
                ftxui::text("    |__|_|__|") | ftxui::color(col),
                ftxui::text("    (_______)") | ftxui::color(col)
            };
        }
        return ftxui::window(ftxui::text(" jp2a "), ftxui::vbox(art) | ftxui::center) | ftxui::flex;
    });
}
"""

widgets['nmap'] = """#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <vector>
#include <string>
#include <chrono>

struct NmapState {
    std::vector<std::string> lines;
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    NmapState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_nmap_widget() {
    auto state = std::make_shared<NmapState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(100)) {
            state->last_update = now;
            const char* ports[] = {"22/tcp open ssh", "80/tcp open http", "443/tcp open https", "3306/tcp open mysql"};
            std::uniform_int_distribution<> p_dist{0, 3};
            
            state->lines.push_back(ports[p_dist(state->gen)]);
            if(state->lines.size() > 25) state->lines.erase(state->lines.begin());
        }
        
        ftxui::Elements dom;
        for(auto& l : state->lines) dom.push_back(ftxui::text(l) | ftxui::color(ftxui::Color::White));
        return ftxui::window(ftxui::text(" nmap "), ftxui::vbox(dom)) | ftxui::flex;
    });
}
"""

widgets['sysbench'] = """#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <vector>
#include <chrono>

struct SysbenchState {
    std::vector<int> history;
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    SysbenchState() : gen(std::random_device{}()) { history.resize(80, 0); }
};

inline ftxui::Component create_sysbench_widget() {
    auto state = std::make_shared<SysbenchState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(100)) {
            state->last_update = now;
            std::uniform_int_distribution<> val_dist{1000, 5000};
            state->history.push_back(val_dist(state->gen));
            state->history.erase(state->history.begin());
        }
        
        return ftxui::window(ftxui::text(" sysbench "), 
            ftxui::vbox({
                ftxui::text("CPU stress test (events/sec)"),
                ftxui::graph([&](int width, int height) {
                    std::vector<int> out(width, 0);
                    for(int i=0; i<width && i<state->history.size(); ++i) {
                        out[i] = state->history[state->history.size() - 1 - i] / 100;
                    }
                    return out;
                }) | ftxui::color(ftxui::Color::Magenta) | ftxui::flex
            }) | ftxui::flex
        ) | ftxui::flex;
    });
}
"""

widgets['tshark'] = """#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <vector>
#include <string>
#include <chrono>

struct TsharkState {
    std::vector<std::string> lines;
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    TsharkState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_tshark_widget() {
    auto state = std::make_shared<TsharkState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(50)) {
            state->last_update = now;
            std::uniform_int_distribution<> ip_dist{1, 254};
            std::uniform_int_distribution<> port_dist{1024, 65535};
            
            std::string ip1 = "10.0.0." + std::to_string(ip_dist(state->gen));
            std::string ip2 = "192.168.1." + std::to_string(ip_dist(state->gen));
            std::string line = ip1 + " -> " + ip2 + " TCP 74 " + std::to_string(port_dist(state->gen)) + " > 443 [ACK]";
            
            state->lines.push_back(line);
            if(state->lines.size() > 25) state->lines.erase(state->lines.begin());
        }
        
        ftxui::Elements dom;
        for(auto& l : state->lines) dom.push_back(ftxui::text(l) | ftxui::color(ftxui::Color::CyanLight));
        return ftxui::window(ftxui::text(" tshark "), ftxui::vbox(dom)) | ftxui::flex;
    });
}
"""

widgets['geoip'] = """#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <vector>
#include <string>
#include <chrono>

struct GeoIpState {
    std::vector<std::string> lines;
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    GeoIpState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_geoip_widget() {
    auto state = std::make_shared<GeoIpState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(100)) {
            state->last_update = now;
            const char* countries[] = {"United States (US)", "Germany (DE)", "Japan (JP)", "Brazil (BR)", "Australia (AU)"};
            std::uniform_int_distribution<> ip_dist{1, 254};
            std::uniform_int_distribution<> c_dist{0, 4};
            
            std::string ip = std::to_string(ip_dist(state->gen)) + "." + std::to_string(ip_dist(state->gen)) + ".0.1";
            std::string line = ip + " : " + countries[c_dist(state->gen)];
            
            state->lines.push_back(line);
            if(state->lines.size() > 25) state->lines.erase(state->lines.begin());
        }
        
        ftxui::Elements dom;
        for(auto& l : state->lines) dom.push_back(ftxui::text(l) | ftxui::color(ftxui::Color::BlueLight));
        return ftxui::window(ftxui::text(" geoip "), ftxui::vbox(dom)) | ftxui::flex;
    });
}
"""

widgets['virustracker'] = """#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <vector>
#include <string>
#include <chrono>

struct VirusState {
    std::mt19937 gen;
    int x=0, y=0;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    VirusState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_virustracker_widget() {
    auto state = std::make_shared<VirusState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        constexpr int W = 40, H = 20;
        char grid[H][W];
        for(int y=0;y<H;++y) for(int x=0;x<W;++x) grid[y][x] = '.';
        grid[2][2] = '#'; grid[2][3] = '#'; grid[5][8] = '#';
        grid[10][15] = '#'; grid[11][15] = '#'; grid[15][30] = '#';

        if (now - state->last_update > std::chrono::milliseconds(50)) {
            state->last_update = now;
            std::uniform_int_distribution<> move_dist{-1, 1};
            int nx, ny;
            do {
                nx = state->x + move_dist(state->gen);
                ny = state->y + move_dist(state->gen);
                if(nx < 0) nx = 0; if(nx >= W) nx = W-1;
                if(ny < 0) ny = 0; if(ny >= H) ny = H-1;
            } while (grid[ny][nx] == '#'); // Validation Loop
            state->x = nx; state->y = ny;
        }
        
        grid[state->y][state->x] = 'V';

        ftxui::Elements lines;
        for(int y=0;y<H;++y) {
            std::string l; for(int x=0;x<W;++x) l += grid[y][x];
            lines.push_back(ftxui::text(l) | ftxui::color(ftxui::Color::Red));
        }
        return ftxui::window(ftxui::text(" virustracker "), ftxui::vbox(std::move(lines)) | ftxui::center) | ftxui::flex;
    });
}
"""

def update_tutorial():
    tut_path = "/Users/kamilko/.gemini/antigravity/brain/a9f76e91-5975-45ac-b6ea-d12579206375/hollywood_tutorial.md"
    with open(tut_path, "r") as f:
        content = f.read()

    for w_name, w_code in widgets.items():
        pattern = r"(### \d+\. [^\n]+\(`src/widgets/" + w_name + r"\.h`\)\n```cpp\n).*?(```)"
        
        def replacer(match):
            return match.group(1) + w_code + "\n" + match.group(2)
            
        content = re.sub(pattern, replacer, content, flags=re.DOTALL)
        
    with open(tut_path, "w") as f:
        f.write(content)

if __name__ == "__main__":
    for name, code in widgets.items():
        with open(f"/Users/kamilko/Developer/_train/hollywood/src/widgets/{name}.h", "w") as f:
            f.write(code)
    update_tutorial()
