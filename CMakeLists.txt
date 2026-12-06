cmake_minimum_required(VERSION 3.16)

project(LEDArt
    VERSION 0.1.0
    DESCRIPTION "HUB75 C++ LED visualizer: one app codebase for simulator and baseline hardware"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Binaries land in build/bin so documented commands (./build/bin/ledart ...) are stable.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

option(LEDART_BUILD_SIMULATOR "Build the SDL2 desktop simulator target" ON)
option(LEDART_BUILD_TESTS "Build the Catch2 unit and parity tests" ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")
include(Dependencies)

if(LEDART_BUILD_TESTS)
    enable_testing()
endif()

# Each component contributes its own CMakeLists.txt as later tasks add sources.
# From the ESP32 hardware adapter (platform/hw_esp32_hub75) the host build compiles only the
# toolchain-independent runtime; the ESP32 driver and firmware entry need the controller toolchain.
foreach(component core platform/sim_sdl2 platform/hw_esp32_hub75 src/generator src/cli tests)
    if(EXISTS "${CMAKE_SOURCE_DIR}/${component}/CMakeLists.txt")
        add_subdirectory(${component})
    endif()
endforeach()
