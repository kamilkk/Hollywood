cmake_minimum_required(VERSION 3.14)
project(HollywoodComputer CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Rule: Prevent deeply nested executables
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

# Rule: CTest discovery (must be before FetchContent)
enable_testing()

# Fetch FTXUI
include(FetchContent)
FetchContent_Declare(
  ftxui
  GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI
  GIT_TAG v5.0.0
)
FetchContent_MakeAvailable(ftxui)

# Add our source files
add_executable(hollywood 
    src/main.cpp 
    src/hollywood_engine.cpp
)
target_link_libraries(hollywood PRIVATE ftxui::screen ftxui::dom ftxui::component)