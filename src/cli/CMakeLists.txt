add_library(ledart_cli STATIC command_dispatch.cpp)
target_include_directories(ledart_cli PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ledart_cli PUBLIC ledart::core)
add_library(ledart::cli ALIAS ledart_cli)

add_executable(ledart main.cpp)
target_link_libraries(ledart PRIVATE ledart::cli)
