#pragma once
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
