#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <vector>

struct HtopState {
    std::mt19937 gen;
    HtopState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_htop_widget() {
    auto state = std::make_shared<HtopState>();
    return ftxui::Renderer([state] {
        std::uniform_real_distribution<float> cpu_dist{0.1f, 1.0f};
        std::uniform_int_distribution<> pid_dist{100, 99999};
        
        ftxui::Elements bars;
        for (int i = 0; i < 4; ++i) {
            bars.push_back(
                ftxui::hbox({
                    ftxui::text("CPU" + std::to_string(i) + " ["),
                    ftxui::gauge(cpu_dist(state->gen)) | ftxui::flex | ftxui::color(ftxui::Color::Cyan),
                    ftxui::text("]")
                })
            );
        }
        
        ftxui::Elements procs;
        procs.push_back(ftxui::text("PID   USER      PRI  NI  VIRT   RES S CPU% MEM%   TIME+  Command") | ftxui::bold);
        for(int i=0; i<15; ++i) {
            int pid = pid_dist(state->gen);
            procs.push_back(ftxui::text(std::to_string(pid) + " root      20   0  204M  40M R " + std::to_string((int)(cpu_dist(state->gen)*100)) + ".0  1.0  0:00.01 hollywood"));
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