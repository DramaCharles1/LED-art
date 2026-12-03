# Host-buildable part of the baseline hardware adapter: the runtime that connects the shared run
# pipeline to a Hub75Driver. The ESP32 driver (esp32_hub75_driver.cpp) and the firmware entry point
# (firmware_main.cpp) need the controller toolchain, so only the ESP-IDF build compiles them.
add_library(ledart_hw_esp32_hub75 STATIC src/hardware_runtime.cpp)

target_include_directories(ledart_hw_esp32_hub75 PUBLIC include)
target_link_libraries(ledart_hw_esp32_hub75 PUBLIC ledart::core)
add_library(ledart::hw_esp32_hub75 ALIAS ledart_hw_esp32_hub75)
