#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <string>
#include <vector>

struct MatrixState {
    std::vector<std::string> columns;
    std::mt19937 gen;
    std::uniform_int_distribution<> char_dist{33, 126};
    MatrixState() : gen(std::random_device{}()) {
        columns.resize(40, std::string(20, ' '));
    }
};

inline ftxui::Component create_cmatrix_widget() {
    auto state = std::make_shared<MatrixState>();
    return ftxui::Renderer([state] {
        ftxui::Elements cols;
        for (auto& col : state->columns) {
            col.erase(0, 1);
            if (state->gen() % 10 < 8) col += (char)state->char_dist(state->gen);
            else col += ' ';
            
            ftxui::Elements chars;
            for (int i = 0; i < col.size(); ++i) {
                auto color = (i == col.size() - 1) ? ftxui::Color::White : ftxui::Color::GreenLight;
                chars.push_back(ftxui::text(std::string(1, col[i])) | ftxui::color(color));
            }
            cols.push_back(ftxui::vbox(chars));
        }
        return ftxui::window(ftxui::text(" cmatrix "), ftxui::hbox(cols)) | ftxui::flex;
    });
}