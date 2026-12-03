if(LEDART_BUILD_TESTS)
    include(Catch)

    file(GLOB LEDART_UNIT_TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/unit/*.cpp")

    add_executable(ledart_unit_tests ${LEDART_UNIT_TEST_SOURCES})
    target_include_directories(ledart_unit_tests PRIVATE unit)
    target_link_libraries(ledart_unit_tests PRIVATE ledart::cli ledart::core Catch2::Catch2WithMain)
    catch_discover_tests(ledart_unit_tests)
endif()
