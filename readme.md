# C++ Hollywood Terminal Simulation

A complete C++20 port of the classic [hollywood](https://github.com/dustinkirkland/hollywood) terminal hacking simulation, built from scratch using the modern [FTXUI](https://github.com/ArthurSonzogni/FTXUI) terminal user interface library.

## Features

1. **20 Unique Widgets**: Includes faithful recreations of: 
- `htop`
- `cmatrix`
- `hexdump`
- `tree`
- `ping`
- `bmon`
- `syslog`
- `speedometer`
- `atop`
- `iotop`
- `ss` 
- `dnstop`
- `ccze`
- `sha256`
- `hackertyper`
- `nmap`
- `sysbench`
- `tshark`
- `geoip`
- `cryptominer`

2. **Dynamic 2x2 Layout**: Automatically adjusts sizes using `ftxui::flex` depending on your terminal dimensions.
3. **Asynchronous Engine**: Each widget maintains its own internal state, updated periodically on a background thread so that animations run smoothly and independently of mouse or keyboard input events.
4. **Argument Parsing**: You can specify up to 4 widgets via command line to run, and the system will randomly select from the remaining available widgets to populate the rest of the 4-pane grid.
5. **Fullscreen Mode**: Pass the `--single` flag to disable the 2x2 grid and render a single widget scaled to the entire terminal. 
6. **Title Toggling**: Pass the `--head` flag to display the names of the widgets in their window borders. 

![hollywood computer 1](./img/hollywood_1.gif)

![hollywood computer 1](./img/hollywood_2.gif)

## Building the Project

Ensure you have a modern C++ compiler (C++20 support) and `CMake` installed. The project uses CMake's `FetchContent` to pull FTXUI automatically.

```bash
# Configure the project
cmake -S . -B build

# Build the project
cmake --build build

# Run with standard 4-pane layout
./build/hollywood

# Run with widget names displayed
./build/hollywood --head

# Run a specific widget in fullscreen mode
./build/hollywood --single cryptominer

# View all available widgets
./build/hollywood --help
```