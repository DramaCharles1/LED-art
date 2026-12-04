# Host-only generator library: converts a static image into a runnable LED display app.
# Sources are globbed so later tasks (image_loader, fit_transform, quantizer, project_writer)
# are picked up automatically on reconfigure.
file(GLOB LEDART_GENERATOR_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

add_library(ledart_generator STATIC ${LEDART_GENERATOR_SOURCES})
target_include_directories(ledart_generator PUBLIC include)
target_compile_features(ledart_generator PUBLIC cxx_std_17)
target_link_libraries(ledart_generator PUBLIC ledart::stb ledart::core)
add_library(ledart::generator ALIAS ledart_generator)