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
    inline std::string dnstop_pad_left(std::string s, int width) {
        if (static_cast<int>(s.size()) >= width) return s.substr(0, width);
        return std::string(width - s.size(), ' ') + s;
    }

    inline std::string dnstop_pad_right(std::string s, int width) {
        if (static_cast<int>(s.size()) >= width) return s.substr(0, width);
        return s + std::string(width - s.size(), ' ');
    }
    
    inline std::string dnstop_to_s(float val, int precision, std::string suffix) {
        std::stringstream ss;
        ss << std::fixed << std::setprecision(precision) << val << suffix;
        return ss.str();
    }
    
    inline std::string dnstop_format_row(std::string src, std::string dom, std::string type, std::string cnt, std::string rate) {
        return 
            dnstop_pad_right(src, 16) + " " +
            dnstop_pad_right(dom, 20) + " " +
            dnstop_pad_right(type, 6) + " " +
            dnstop_pad_left(cnt, 8) + " " +
            dnstop_pad_left(rate, 10);
    }
}

struct DnstopEntry {
    std::string source;
    std::string domain;
    std::string qtype;
    int count;
    float rate;
};

struct DnstopState {
    std::mt19937 gen;
    int q_new = 0, q_tot = 0;
    std::vector<DnstopEntry> entries;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    
    DnstopState() : gen(std::random_device{}()) {
        const char* domains[] = {
            "ellingson.com", "gibson.net", "ocp.org", "cereal_killer.io", 
            "da_vinci.local", "acid_burn.proxy", "crash_override.fw", 
            "plague.sys", "razor.blade", "pool.ntp.org", "dns.google", "cloudflare.com"
        };
        const char* qtypes[] = {"A", "A", "AAAA", "MX", "TXT", "SRV", "CNAME"};
        
        for(int i=0; i<100; ++i) {
            auto rand_ip = [&]() {
                return std::to_string(gen() % 256) + "." + std::to_string(gen() % 256) + "." + std::to_string(gen() % 256) + "." + std::to_string(gen() % 256);
            };
            
            entries.push_back({
                rand_ip(),
                domains[gen() % 12],
                qtypes[gen() % 7],
                static_cast<int>(1 + gen() % 100),
                0.0f
            });
        }
    }
};

inline ftxui::Component create_dnstop_widget() {
    auto state = std::make_shared<DnstopState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(500)) {
            state->last_update = now;
            
            state->q_new = state->gen() % 500;
            state->q_tot += state->q_new;
            
            for (auto& e : state->entries) {
                if (state->gen() % 10 == 0) {
                    int burst = state->gen() % 50;
                    e.count += burst;
                    e.rate = burst / 0.5f; // over 500ms
                } else {
                    e.rate *= 0.5f; // decay
                }
            }
            
            std::sort(state->entries.begin(), state->entries.end(), [](const DnstopEntry& a, const DnstopEntry& b) {
                return a.count > b.count; // Sort by total count descending
            });
        }
        
        ftxui::Elements lines;
        
        // Summary Header
        lines.push_back(ftxui::hbox({
            ftxui::text(" DNS Queries | ") | ftxui::bold | ftxui::color(ftxui::Color::GrayLight),
            ftxui::text(dnstop_pad_left(std::to_string(state->q_new), 4) + " new/s ") | ftxui::color(ftxui::Color::Cyan) | ftxui::bold,
            ftxui::text(" | ") | ftxui::color(ftxui::Color::GrayDark),
            ftxui::text(dnstop_pad_left(std::to_string(state->q_tot), 7) + " total ") | ftxui::color(ftxui::Color::Cyan) | ftxui::bold
        }));
        
        lines.push_back(ftxui::separator());
        
        // Table Header
        std::string header = dnstop_format_row("Sources", "Domain", "Type", "Count", "Rate");
        lines.push_back(ftxui::text(" " + header) | ftxui::color(ftxui::Color::Black) | ftxui::bgcolor(ftxui::Color::GrayLight) | ftxui::bold);
        
        for (int i = 0; i < static_cast<int>(state->entries.size()); ++i) {
            const auto& e = state->entries[i];
            std::string row = dnstop_format_row(
                e.source,
                e.domain,
                e.qtype,
                std::to_string(e.count),
                dnstop_to_s(e.rate, 1, " q/s")
            );
            
            ftxui::Color col = ftxui::Color::GrayLight;
            if (e.rate > 60.0f) col = ftxui::Color::RGB(205, 92, 92); // red for high rate burst
            else if (i < 3) col = ftxui::Color::RGB(60, 179, 113); // green for top 3 total
            
            lines.push_back(ftxui::text(" " + row) | ftxui::color(col));
        }
        
        return (g_show_headers ? ftxui::window(ftxui::text(" dnstop "), ftxui::vbox(lines)) : ftxui::border(ftxui::vbox(lines))) | ftxui::flex;
    });
}
