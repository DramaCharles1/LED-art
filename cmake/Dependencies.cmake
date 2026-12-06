# Third-party dependencies for the host (simulator + tests) build.
# Justification and alternatives are recorded in specs/001-hub75-cpp-visualizer/research.md
# (Decision 3: SDL2, Decision 6: Catch2).

# --- SDL2: desktop simulator rendering -------------------------------------------------
# Exposes the imported target ledart::sdl2 regardless of how SDL2 was found.
if(LEDART_BUILD_SIMULATOR)
    find_package(SDL2 CONFIG QUIET)
    if(TARGET SDL2::SDL2)
        add_library(ledart_sdl2 INTERFACE)
        target_link_libraries(ledart_sdl2 INTERFACE SDL2::SDL2)
    else()
        find_package(PkgConfig QUIET)
        if(PkgConfig_FOUND)
            pkg_check_modules(SDL2_PKG IMPORTED_TARGET sdl2)
        endif()
        if(TARGET PkgConfig::SDL2_PKG)
            add_library(ledart_sdl2 INTERFACE)
            target_link_libraries(ledart_sdl2 INTERFACE PkgConfig::SDL2_PKG)
        else()
            message(FATAL_ERROR
                "SDL2 development libraries were not found. Install them "
                "(for example: sudo apt install libsdl2-dev) or configure with "
                "-DLEDART_BUILD_SIMULATOR=OFF.")
        endif()
    endif()
    add_library(ledart::sdl2 ALIAS ledart_sdl2)
endif()

# --- stb: single-header image decode and resize (host-only generator) --------------------
# Justification, maintenance assessment, and target-compatibility notes are recorded in
# specs/002-image-to-app/research.md (Decision 1, spec FR-013). Vendored pins are documented
# in third_party/stb/README.md.
add_library(ledart_stb INTERFACE)
target_include_directories(ledart_stb INTERFACE "${CMAKE_SOURCE_DIR}/third_party/stb")
add_library(ledart::stb ALIAS ledart_stb)

# --- Catch2: unit and parity tests -------------------------------------------------------
if(LEDART_BUILD_TESTS)
    find_package(Catch2 3 QUIET)
    if(NOT Catch2_FOUND)
        message(STATUS "Catch2 v3 not found on the system; fetching a pinned release.")
        include(FetchContent)
        FetchContent_Declare(
            Catch2
            GIT_REPOSITORY https://github.com/catchorg/Catch2.git
            GIT_TAG v3.5.2)
        FetchContent_MakeAvailable(Catch2)
        list(APPEND CMAKE_MODULE_PATH "${catch2_SOURCE_DIR}/extras")
    endif()
endif()
