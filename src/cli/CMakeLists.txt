add_library(ledart_cli STATIC
    command_dispatch.cpp
    generate_command.cpp
    parity_signoff_command.cpp
    run_hardware_command.cpp
    run_lifecycle.cpp
    run_output_formatter.cpp
    run_simulator_command.cpp
    validate_profile_command.cpp)
target_include_directories(ledart_cli PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ledart_cli PUBLIC ledart::core ledart::generator ledart::hw_esp32_hub75)
if(TARGET ledart::sim_sdl2)
    target_link_libraries(ledart_cli PUBLIC ledart::sim_sdl2)
    target_compile_definitions(ledart_cli PRIVATE LEDART_HAS_SIMULATOR)
endif()
add_library(ledart::cli ALIAS ledart_cli)

add_executable(ledart main.cpp)
target_link_libraries(ledart PRIVATE ledart::cli)
