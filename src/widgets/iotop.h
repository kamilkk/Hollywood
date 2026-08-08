#pragma once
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
