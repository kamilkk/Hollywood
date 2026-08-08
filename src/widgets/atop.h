#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <string>

struct AtopState {
    std::mt19937 gen;
    AtopState() : gen(std::random_device{}()) {}
};

inline ftxui::Component create_atop_widget() {
    auto state = std::make_shared<AtopState>();
    return ftxui::Renderer([state] {
        std::uniform_int_distribution<> d{1, 99};
        ftxui::Elements lines;
        lines.push_back(ftxui::text("PRC | sys " + std::to_string(d(state->gen)/10.0f) + "s | user " + std::to_string(d(state->gen)/10.0f) + "s"));
        lines.push_back(ftxui::text("CPU | sys  " + std::to_string(d(state->gen)) + "% | user  " + std::to_string(d(state->gen)) + "%"));
        lines.push_back(ftxui::text("CPL | avg1 " + std::to_string(d(state->gen)/10.0f) + " | avg5 " + std::to_string(d(state->gen)/15.0f)));
        lines.push_back(ftxui::text("MEM | tot 16G | free " + std::to_string(d(state->gen)/10.0f) + "G"));
        return ftxui::window(ftxui::text(" atop "), ftxui::vbox(lines)) | ftxui::flex;
    });
}
