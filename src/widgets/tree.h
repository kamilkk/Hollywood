#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <random>
#include <memory>
#include <string>
#include <vector>
#include <chrono>

struct TreeState {
    std::vector<std::string> lines;
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    TreeState() : gen(std::random_device{}()) {
        lines.push_back(".");
    }
};

inline ftxui::Component create_tree_widget() {
    auto state = std::make_shared<TreeState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(100)) {
            state->last_update = now;
            const char* folders[] = {"src", "bin", "lib", "usr", "etc", "var", "opt", "tmp"};
            const char* files[] = {"main.cpp", "config.json", "data.bin", "index.html", "script.sh"};
            std::uniform_int_distribution<> f_dist{0, 7};
            std::uniform_int_distribution<> file_dist{0, 4};
            std::uniform_int_distribution<> depth_dist{0, 3};
            
            int depth = depth_dist(state->gen);
            std::string prefix = "";
            for (int i=0; i<depth; ++i) prefix += "│   ";
            
            bool is_dir = (state->gen() % 2 == 0);
            std::string name = is_dir ? folders[f_dist(state->gen)] : files[file_dist(state->gen)];
            
            std::string branch = (state->gen() % 4 == 0) ? "└── " : "├── ";
            
            state->lines.push_back(prefix + branch + name);
            if (state->lines.size() > 25) state->lines.erase(state->lines.begin() + 1);
        }

        ftxui::Elements dom_lines;
        for (int i = 0; i < state->lines.size(); ++i) {
            auto color = (state->lines[i].find(".") != std::string::npos && i > 0) ? ftxui::Color::Green : ftxui::Color::BlueLight;
            dom_lines.push_back(ftxui::text(state->lines[i]) | ftxui::color(color));
        }
        return ftxui::window(ftxui::text(" tree / "), ftxui::vbox(dom_lines)) | ftxui::flex;
    });
}
