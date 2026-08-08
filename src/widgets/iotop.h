#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <string>

struct IotopState {
    std::mt19937 gen;
    IotopState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_iotop_widget() {
    auto state = std::make_shared<IotopState>();
    return ftxui::Renderer([state] {
        std::uniform_real_distribution<float> io_dist{0.0f, 50.0f};
        ftxui::Elements lines;
        lines.push_back(ftxui::text("Total DISK READ: " + std::to_string(io_dist(state->gen)) + " M/s | WRITE: " + std::to_string(io_dist(state->gen)) + " M/s") | ftxui::bold);
        lines.push_back(ftxui::separator());
        for(int i=0; i<10; ++i) {
            lines.push_back(ftxui::text("  PID  PRIO  USER  DISK READ  DISK WRITE  SWAPIN  IO>    COMMAND"));
            lines.push_back(ftxui::text(" 1337  be/4  root    " + std::to_string(io_dist(state->gen)) + " M/s    0.00 B/s  0.00 %  " + std::to_string(io_dist(state->gen)) + " % hollywood"));
        }
        return ftxui::window(ftxui::text(" iotop "), ftxui::vbox(lines)) | ftxui::flex;
    });
}
