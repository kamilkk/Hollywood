#pragma once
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
