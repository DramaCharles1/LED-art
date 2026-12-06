if(LEDART_BUILD_TESTS)
    include(Catch)

    file(GLOB LEDART_UNIT_TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/unit/*.cpp")
    file(GLOB LEDART_PARITY_TEST_SOURCES CONFIGURE_DEPENDS
         "${CMAKE_CURRENT_SOURCE_DIR}/parity/*.cpp")

    add_executable(ledart_unit_tests ${LEDART_UNIT_TEST_SOURCES})
    target_include_directories(ledart_unit_tests PRIVATE unit)
    target_link_libraries(ledart_unit_tests PRIVATE ledart::cli ledart::core Catch2::Catch2WithMain)
    catch_discover_tests(ledart_unit_tests)
    set(LEDART_TEST_TARGETS ledart_unit_tests)

    # Simulator integration and example acceptance tests (parity checks live here too).
    if(LEDART_PARITY_TEST_SOURCES)
        add_executable(ledart_parity_tests ${LEDART_PARITY_TEST_SOURCES})
        target_include_directories(ledart_parity_tests PRIVATE unit)
        target_compile_definitions(ledart_parity_tests PRIVATE
            LEDART_EXAMPLES_DIR="${CMAKE_SOURCE_DIR}/apps/examples"
            LEDART_DOCS_DIR="${CMAKE_SOURCE_DIR}/docs"
            LEDART_FIXTURES_DIR="${CMAKE_SOURCE_DIR}/tests/fixtures")
        target_link_libraries(ledart_parity_tests PRIVATE
            ledart::cli ledart::core Catch2::Catch2WithMain)
        catch_discover_tests(ledart_parity_tests TEST_PREFIX "parity: ")
        list(APPEND LEDART_TEST_TARGETS ledart_parity_tests)
    endif()

    # Generator unit and integration tests (populated by feature 002 tasks).
    file(GLOB LEDART_GENERATOR_UNIT_TEST_SOURCES CONFIGURE_DEPENDS
         "${CMAKE_CURRENT_SOURCE_DIR}/unit/generator/*.cpp")
    file(GLOB LEDART_GENERATOR_INTEGRATION_TEST_SOURCES CONFIGURE_DEPENDS
         "${CMAKE_CURRENT_SOURCE_DIR}/integration/generator/*.cpp")

    if(LEDART_GENERATOR_UNIT_TEST_SOURCES)
        add_executable(ledart_generator_unit_tests ${LEDART_GENERATOR_UNIT_TEST_SOURCES})
        target_include_directories(ledart_generator_unit_tests PRIVATE unit unit/generator)
        target_compile_definitions(ledart_generator_unit_tests PRIVATE
            LEDART_FIXTURES_DIR="${CMAKE_SOURCE_DIR}/tests/fixtures")
        target_link_libraries(ledart_generator_unit_tests PRIVATE
            ledart::cli ledart::core ledart::generator Catch2::Catch2WithMain)
        catch_discover_tests(ledart_generator_unit_tests TEST_PREFIX "generator-unit: ")
        list(APPEND LEDART_TEST_TARGETS ledart_generator_unit_tests)
    endif()

    if(LEDART_GENERATOR_INTEGRATION_TEST_SOURCES)
        add_executable(ledart_generator_integration_tests ${LEDART_GENERATOR_INTEGRATION_TEST_SOURCES})
        target_include_directories(ledart_generator_integration_tests PRIVATE
            unit integration/generator)
        target_compile_definitions(ledart_generator_integration_tests PRIVATE
            LEDART_FIXTURES_DIR="${CMAKE_SOURCE_DIR}/tests/fixtures")
        target_link_libraries(ledart_generator_integration_tests PRIVATE
            ledart::cli ledart::core ledart::generator Catch2::Catch2WithMain)
        catch_discover_tests(ledart_generator_integration_tests TEST_PREFIX "generator-integration: ")
        list(APPEND LEDART_TEST_TARGETS ledart_generator_integration_tests)
    endif()

    # Tests that exercise the SDL2 simulator are compiled only when it is built.
    if(TARGET ledart::sim_sdl2)
        foreach(test_target IN LISTS LEDART_TEST_TARGETS)
            target_link_libraries(${test_target} PRIVATE ledart::sim_sdl2)
            target_compile_definitions(${test_target} PRIVATE LEDART_HAS_SIMULATOR)
        endforeach()
    endif()
endif()
