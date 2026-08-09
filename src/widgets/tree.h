#pragma once
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
extern bool g_show_headers;
extern bool g_single_mode;
#include <random>
#include <memory>
#include <string>
#include <vector>
#include <chrono>

struct TreeItem {
    std::string prefix;
    std::string icon;
    std::string name;
    ftxui::Color color;
};

struct FileTypeInfo {
    std::string ext;
    std::string icon;
    ftxui::Color color;
};

struct TreeState {
    std::vector<TreeItem> lines;
    std::mt19937 gen;
    std::chrono::steady_clock::time_point last_update = std::chrono::steady_clock::now();
    
    TreeState() : gen(std::random_device{}()) {
        lines.push_back({"", "", ".", ftxui::Color::BlueLight});
    }
};

inline std::string gen_file_name(std::mt19937& gen) {
    const char* pre[] = {"core", "auth", "db", "api", "net", "crypto", "render", "ui", "test", "main", "config", "utils", "system", "worker", "job", "queue", "cache", "proxy", "router", "model", "view", "controller"};
    const char* mid[] = {"_handler", "_manager", "-service", "_pool", "-client", "_server", "-daemon", "_module", "-plugin", "_extension", "-interface", "_impl", "-mock", "_stub", "-test", "_factory", "-builder", "_strategy", "-state", "_observer"};
    const char* suf[] = {"_v1", "-v2", "_old", "-new", "_prod", "-dev", "_local", "-remote", "_temp", "-final", "_backup", "-copy"};
    
    std::uniform_int_distribution<> p_dist(0, std::size(pre) - 1);
    std::uniform_int_distribution<> m_dist(0, std::size(mid) - 1);
    std::uniform_int_distribution<> s_dist(0, std::size(suf) - 1);
    
    std::string name = pre[p_dist(gen)];
    name += mid[m_dist(gen)];
    if (gen() % 2 == 0) name += mid[m_dist(gen)];
    if (gen() % 4 != 0) name += suf[s_dist(gen)]; // 75% chance for suffix
    return name;
}

inline ftxui::Component create_tree_widget() {
    auto state = std::make_shared<TreeState>();
    return ftxui::Renderer([state] {
        int h = (g_single_mode ? ftxui::Terminal::Size().dimy : (ftxui::Terminal::Size().dimy / 2)) - 2;
        if (h < 5) h = 5;

        auto now = std::chrono::steady_clock::now();
        if (now - state->last_update > std::chrono::milliseconds(80)) {
            state->last_update = now;
            
            const char* hackers_folders[] = {
                "Gibson", "Ellingson", "Da_Vinci", "Crash_Override", "Acid_Burn", 
                "Cereal_Killer", "Phantom_Phreak", "Lord_Nikon", "Joey", "Plague", 
                "Babbage", "Razor", "Blade", "Othello", "Hal", "Garbage_File", 
                "Unix", "Mainframe", "Cyberdelia", "Dexter", "Eugene", "Belford"
            };
            
            const char* folder_suffixes[] = {
                "_System", "_Archive", "_Backups", "_Data", "_Root", 
                "_Access", "_Terminal", "_Network", "_Database", "_Vault"
            };
            
            std::vector<FileTypeInfo> file_types = {
                {".cpp", "", ftxui::Color::BlueLight},
                {".h", "", ftxui::Color::Blue},
                {".js", "", ftxui::Color::Yellow},
                {".py", "", ftxui::Color::Green},
                {".rs", "", ftxui::Color::Red},
                {".go", "", ftxui::Color::Cyan},
                {".sh", "", ftxui::Color::GreenLight},
                {".json", "", ftxui::Color::YellowLight},
                {".yml", "", ftxui::Color::Magenta},
                {".md", "", ftxui::Color::White},
                {".dat", "", ftxui::Color::GrayDark},
                {".bin", "", ftxui::Color::RedLight},
                {".exe", "", ftxui::Color::Red},
                {".dll", "", ftxui::Color::MagentaLight},
                {".so", "", ftxui::Color::MagentaLight}
            };
            
            std::uniform_int_distribution<> fold_dist(0, std::size(hackers_folders) - 1);
            std::uniform_int_distribution<> f_suf_dist(0, std::size(folder_suffixes) - 1);
            std::uniform_int_distribution<> ext_dist(0, file_types.size() - 1);
            std::uniform_int_distribution<> depth_dist(0, 4);
            
            int depth = depth_dist(state->gen);
            std::string prefix = "";
            for (int i = 0; i < depth; ++i) prefix += "│   ";
            std::string branch = (state->gen() % 4 == 0) ? "└── " : "├── ";
            
            bool is_dir = (state->gen() % 3 == 0); // 33% chance to be a folder
            TreeItem item;
            item.prefix = prefix + branch;
            
            if (is_dir) {
                item.icon = "";
                std::string folder_name = hackers_folders[fold_dist(state->gen)];
                if (state->gen() % 2 == 0) folder_name += folder_suffixes[f_suf_dist(state->gen)];
                item.name = folder_name;
                item.color = ftxui::Color::BlueLight;
            } else {
                auto& ft = file_types[ext_dist(state->gen)];
                item.icon = ft.icon;
                item.name = gen_file_name(state->gen) + ft.ext;
                item.color = ft.color;
            }
            
            state->lines.push_back(item);
        }
        
        while (state->lines.size() > static_cast<size_t>(h)) {
            state->lines.erase(state->lines.begin());
        }

        ftxui::Elements dom_lines;
        for (const auto& item : state->lines) {
            dom_lines.push_back(
                ftxui::hbox({
                    ftxui::text(item.prefix) | ftxui::color(ftxui::Color::GrayDark),
                    ftxui::text(item.icon + " ") | ftxui::color(item.color),
                    ftxui::text(item.name) | ftxui::color(item.color)
                })
            );
        }
        return (g_show_headers ? ftxui::window(ftxui::text(" tree / "), ftxui::vbox(dom_lines)) : ftxui::border(ftxui::vbox(dom_lines))) | ftxui::flex;
    });
}
