#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/terminal.hpp>
#include <random>
#include <memory>
#include <string>
#include <vector>
#include <chrono>

struct HackerState {
    std::string code = 
        "#include <stdio.h>\n"
        "int main() {\n"
        "    void *ptr = malloc(0x1000);\n"
        "    if (!ptr) return -1;\n"
        "    for(int i=0; i<100; ++i) {\n"
        "        ((char*)ptr)[i] = i ^ 0xAA;\n"
        "    }\n"
        "    printf(\"Decrypted sequence: %s\\n\", (char*)ptr);\n"
        "    free(ptr);\n"
        "    return 0;\n"
        "}\n"
        "// connecting to mainframe...\n"
        "// bypassing security...\n"
        "// root access granted.\n";
    size_t pos = 0;
    std::vector<std::string> lines;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    HackerState() { lines.push_back(""); }
};

inline ftxui::Component create_hackertyper_widget() {
    auto state = std::make_shared<HackerState>();
    return ftxui::Renderer([state] {
        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(30)) {
            state->last_update = now;
            for(int i=0; i<3; ++i) {
                if (state->pos >= state->code.size()) {
                    state->pos = 0;
                    state->lines.clear();
                    state->lines.push_back("");
                }
                char c = state->code[state->pos++];
                if (c == '\n') {
                    state->lines.push_back("");
                    int h = ftxui::Terminal::Size().dimy / 2 - 4;
                    if (h < 5) h = 5;
                    if (state->lines.size() > h) state->lines.erase(state->lines.begin());
                } else {
                    state->lines.back() += c;
                }
            }
        }
        
        ftxui::Elements dom;
        for (const auto& l : state->lines) {
            dom.push_back(ftxui::text(l) | ftxui::color(ftxui::Color::GreenLight));
        }
        return ftxui::window(ftxui::text(" hackertyper "), ftxui::vbox(dom)) | ftxui::flex;
    });
}
