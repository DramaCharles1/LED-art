# Simulator adapter; needs SDL2, so it is skipped with -DLEDART_BUILD_SIMULATOR=OFF.
if(NOT LEDART_BUILD_SIMULATOR)
    return()
endif()

add_library(ledart_sim_sdl2 STATIC src/simulator_runtime.cpp)

target_include_directories(ledart_sim_sdl2 PUBLIC include)
target_link_libraries(ledart_sim_sdl2 PUBLIC ledart::core PRIVATE ledart::sdl2)
add_library(ledart::sim_sdl2 ALIAS ledart_sim_sdl2)
