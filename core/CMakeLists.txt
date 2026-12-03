add_library(ledart_core STATIC
    src/application_source_package.cpp
    src/board_profile.cpp
    src/build_runner.cpp
    src/diagnostics.cpp
    src/error_translator.cpp
    src/parity_result.cpp
    src/parity_store.cpp
    src/profile_validator.cpp
    src/reference_scenarios.cpp
    src/release_pr_gate.cpp
    src/release_pr_gate_evaluator.cpp
    src/run_session.cpp
    src/run_session_manager.cpp)

target_include_directories(ledart_core PUBLIC include)
target_compile_features(ledart_core PUBLIC cxx_std_17)
# build_runner dlopen()s compiled applications.
target_link_libraries(ledart_core PUBLIC ${CMAKE_DL_LIBS})
# Defaults for compiling application sources at run time (see default_build_config()).
target_compile_definitions(ledart_core PRIVATE
    LEDART_CXX_COMPILER="${CMAKE_CXX_COMPILER}"
    LEDART_CORE_INCLUDE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/include")
add_library(ledart::core ALIAS ledart_core)
