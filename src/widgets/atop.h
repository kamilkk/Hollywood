#pragma once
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
