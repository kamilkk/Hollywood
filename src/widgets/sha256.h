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

struct ShaState {
    std::mt19937 gen;
    std::vector<ftxui::Element> lines;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    int files_processed = 0;
    int speed = 0;
    std::string target_hash;
    
    std::string gen_hash() {
        static const char chars[] = "0123456789abcdef";
        std::string hash(64, '0');
        for(int i=0; i<64; ++i) hash[i] = chars[gen() % 16];
        return hash;
    }
    
    std::string gen_file() {
        const char* dirs[] = {"/usr/bin/", "/usr/lib/", "/etc/ssl/", "/var/log/", "/opt/da_vinci/", "/sys/firmware/"};
        const char* names[] = {"sudo", "libc.so.6", "shadow", "auth.log", "payload.bin", "vmlinuz", "sshd_config", "master.key"};
        const char* exts[] = {"", ".so", ".gz", ".pem", ".enc", ".bak"};
        
        return std::string(dirs[gen() % 6]) + names[gen() % 8] + exts[gen() % 6];
    }
    
    void tick() {
        int burst = 2 + gen() % 5;
        files_processed += burst;
        speed = burst * (1000 / 50); // 50ms tick
        
        for(int i = 0; i < burst; ++i) {
            bool match = (gen() % 150 == 0); // rare match
            std::string hash = match ? target_hash : gen_hash();
            
            lines.insert(lines.begin(), ftxui::hbox({
                ftxui::text(hash + "  ") | (match ? ftxui::color(ftxui::Color::RedLight) | ftxui::bold : ftxui::color(ftxui::Color::Green)),
                ftxui::text(gen_file()) | (match ? ftxui::color(ftxui::Color::RedLight) : ftxui::color(ftxui::Color::White))
            }));
        }
        
        if (lines.size() > 100) lines.resize(100);
    }
    
    ShaState() : gen(std::random_device{}()) {
        target_hash = gen_hash();
        for(int i=0; i<50; ++i) tick();
    }
};

inline ftxui::Component create_sha256_widget() {
    auto state = std::make_shared<ShaState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(50)) {
            state->last_update = now;
            state->tick();
        }
        
        ftxui::Elements dom;
        
        // Header
        dom.push_back(ftxui::hbox({
            ftxui::text(" TARGET: ") | ftxui::bold | ftxui::color(ftxui::Color::GrayLight),
            ftxui::text(state->target_hash.substr(0, 32) + "... ") | ftxui::color(ftxui::Color::RedLight) | ftxui::bold,
            ftxui::text(" | PROCESSED: ") | ftxui::bold | ftxui::color(ftxui::Color::GrayLight),
            ftxui::text(std::to_string(state->files_processed)) | ftxui::color(ftxui::Color::Cyan),
            ftxui::text(" | SPEED: ") | ftxui::bold | ftxui::color(ftxui::Color::GrayLight),
            ftxui::text(std::to_string(state->speed) + " H/s") | ftxui::color(ftxui::Color::Cyan)
        }));
        dom.push_back(ftxui::separator());
        
        // Lines
        for(auto& l : state->lines) dom.push_back(l);
        
        return (g_show_headers ? ftxui::window(ftxui::text(" sha256sum "), ftxui::vbox(dom)) : ftxui::border(ftxui::vbox(dom))) | ftxui::flex;
    });
}
