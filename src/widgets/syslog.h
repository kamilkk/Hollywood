#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <vector>
#include <string>

struct SyslogState {
    std::vector<std::string> lines;
    std::mt19937 gen;
    SyslogState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_syslog_widget() {
    auto state = std::make_shared<SyslogState>();
    return ftxui::Renderer([state] {
        const char* msgs[] = {"kernel: [ 0.000000] Linux version 5.15.0", "sshd: Accepted publickey for root", "systemd: Started Docker Application Container Engine.", "cron: (root) CMD ( /usr/local/bin/update.sh)"};
        std::uniform_int_distribution<> msg_dist{0, 3};
        
        state->lines.push_back(msgs[msg_dist(state->gen)]);
        if(state->lines.size() > 20) state->lines.erase(state->lines.begin());
        
        ftxui::Elements dom;
        for(auto& l : state->lines) dom.push_back(ftxui::text(l));
        return ftxui::window(ftxui::text(" syslog "), ftxui::vbox(dom)) | ftxui::flex;
    });
}
