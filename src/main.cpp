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
#include "widgets/jp2a.h"
#include "widgets/nmap.h"
#include "widgets/sysbench.h"
#include "widgets/tshark.h"
#include "widgets/geoip.h"
#include "widgets/virustracker.h"

using namespace ftxui;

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
        {"jp2a", create_jp2a_widget}, 
        {"nmap", create_nmap_widget},
        {"sysbench", create_sysbench_widget}, 
        {"tshark", create_tshark_widget},
        {"geoip", create_geoip_widget}, 
        {"virustracker", create_virustracker_widget}
    };

    std::vector<std::string> available_keys;
    for (const auto& pair : factory) available_keys.push_back(pair.first);

    // Help Option
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            std::cout << "Hollywood Computer - Available Widgets:\n";
            for (const auto& key : available_keys) {
                std::cout << "  - " << key << "\n";
            }
            std::cout << "\nUsage: ./hollywood [widget1] [widget2] ... (max 4)\n";
            return 0;
        }
    }

    std::vector<Component> active_widgets;

    // Parse up to 4 arguments
    for (int i = 1; i < argc && active_widgets.size() < 4; ++i) {
        std::string arg = argv[i];
        if (factory.count(arg)) {
            active_widgets.push_back(factory[arg]());
            auto it = std::find(available_keys.begin(), available_keys.end(), arg);
            if (it != available_keys.end()) available_keys.erase(it);
        } else {
            std::cerr << "Unknown widget: " << arg << "\n";
        }
    }

    // Fill the rest randomly
    std::random_device rd;
    std::mt19937 gen(rd());
    while (active_widgets.size() < 4 && !available_keys.empty()) {
        std::uniform_int_distribution<> dis(0, available_keys.size() - 1);
        int idx = dis(gen);
        active_widgets.push_back(factory[available_keys[idx]]());
        available_keys.erase(available_keys.begin() + idx);
    }

    // 4-Pane Layout (2x2)
    int top_split = 50, bottom_split = 50, main_split = 50;
    auto top_row = ResizableSplitLeft(active_widgets[0], active_widgets[1], &top_split);
    auto bottom_row = ResizableSplitLeft(active_widgets[2], active_widgets[3], &bottom_split);
    auto main_container = ResizableSplitTop(top_row, bottom_row, &main_split);

    auto screen = ScreenInteractive::Fullscreen();
    screen.Loop(main_container);

    // Rule: Terminal Output Formatting
    std::cout << "\n[System shutdown... connection terminated.]\n" << std::endl;

    return 0;
}