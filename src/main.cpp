#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <random>
#include <algorithm>
#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include "hollywood_engine.h"

#include "widgets/hexdump.h"
#include "widgets/htop.h"
#include "widgets/cmatrix.h"
#include "widgets/tree.h"
#include "widgets/ping.h"
#include "widgets/bmon.h"
#include "widgets/syslog.h"
#include "widgets/speedometer.h"
#include "widgets/atop.h"
#include "widgets/iotop.h"
#include "widgets/ss.h"
#include "widgets/dnstop.h"
#include "widgets/ccze.h"
#include "widgets/sha256.h"
#include "widgets/hackertyper.h"
#include "widgets/nmap.h"
#include "widgets/sysbench.h"
#include "widgets/tshark.h"
#include "widgets/geoip.h"
#include "widgets/cryptominer.h"

using namespace ftxui;

bool g_show_headers = false;
bool g_single_mode = false;

int main(int argc, char** argv) {
    // Inject Engine
    HollywoodEngine engine;

    std::map<std::string, std::function<Component()>> factory = {
        {"hexdump", create_hexdump_widget},
        {"htop", create_htop_widget},
        {"cmatrix", create_cmatrix_widget},
        {"tree", create_tree_widget},
        {"ping", create_ping_widget},
        {"bmon", create_bmon_widget},
        {"syslog", create_syslog_widget},
        {"speedometer", create_speedometer_widget},
        {"atop", create_atop_widget},
        {"iotop", create_iotop_widget},
        {"ss", create_ss_widget},
        {"dnstop", create_dnstop_widget},
        {"ccze", create_ccze_widget},
        {"sha256", create_sha256_widget},
        {"hackertyper", create_hackertyper_widget},
        {"nmap", create_nmap_widget},
        {"sysbench", create_sysbench_widget},
        {"tshark", create_tshark_widget},
        {"geoip", create_geoip_widget},
        {"cryptominer", create_cryptominer_widget}
    };

    std::vector<std::string> available_keys;
    for (const auto& pair : factory) available_keys.push_back(pair.first);

    // Rule: Help message
    if (argc > 1 && std::string(argv[1]) == "--help") {
        std::cout << "Usage: hollywood [--head] [--single] [widget1] [widget2] ... (max 4)\n\n";
        std::cout << "Options:\n";
        std::cout << "  --head      Display widget names in their window borders.\n";
        std::cout << "  --single    Fullscreen mode. Renders a single widget scaled to the entire terminal.\n";
        std::cout << "  --help      Show this help message.\n\n";
        std::cout << "Available widgets:\n";
        for (const auto& k : available_keys) std::cout << "  - " << k << "\n";
        return 0;
    }

    std::vector<std::string> args;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--head") g_show_headers = true;
        else if (arg == "--single") g_single_mode = true;
        else args.push_back(arg);
    }

    int max_widgets = g_single_mode ? 1 : 4;
    std::vector<Component> active_widgets;
    for (const auto& name : args) {
        if (active_widgets.size() >= max_widgets) break;
        if (factory.find(name) != factory.end()) {
            active_widgets.push_back(factory[name]());
            auto it = std::find(available_keys.begin(), available_keys.end(), name);
            if (it != available_keys.end()) available_keys.erase(it);
        } else {
            std::cerr << "Warning: Unknown widget '" << name << "'\n";
        }
    }

    // Fill the rest randomly
    std::random_device rd;
    std::mt19937 gen(rd());
    while (active_widgets.size() < max_widgets && !available_keys.empty()) {
        std::uniform_int_distribution<> dis(0, available_keys.size() - 1);
        int idx = dis(gen);
        active_widgets.push_back(factory[available_keys[idx]]());
        available_keys.erase(available_keys.begin() + idx);
    }

    auto main_container = Renderer([&] {
        if (g_single_mode) {
            return active_widgets[0]->Render();
        } else {
            int w = Terminal::Size().dimx / 2;
            int h = Terminal::Size().dimy / 2;
            return vbox({
                hbox({
                    active_widgets[0]->Render() | size(WIDTH, EQUAL, w) | size(HEIGHT, EQUAL, h),
                    active_widgets[1]->Render() | size(WIDTH, EQUAL, w) | size(HEIGHT, EQUAL, h)
                }),
                hbox({
                    active_widgets[2]->Render() | size(WIDTH, EQUAL, w) | size(HEIGHT, EQUAL, h),
                    active_widgets[3]->Render() | size(WIDTH, EQUAL, w) | size(HEIGHT, EQUAL, h)
                })
            });
        }
    });

    auto screen = ScreenInteractive::Fullscreen();
    
    // Add event handler for quitting
    auto renderer = CatchEvent(main_container, [&](Event event) {
        if (event == Event::Escape || event == Event::Character('q') || event == Event::Character('c')) {
            screen.Exit();
            return true;
        }
        return false;
    });

    // Background thread to constantly update the screen
    std::atomic<bool> refresh_ui_continue = true;
    std::thread refresh_ui([&] {
        while (refresh_ui_continue) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            screen.PostEvent(Event::Custom);
        }
    });

    screen.Loop(renderer);
    
    refresh_ui_continue = false;
    refresh_ui.join();

    // Rule: Terminal Output Formatting
    std::cout << "\n[System shutdown... connection terminated.]\n" << std::endl;

    return 0;
}