add_library(ledart_core STATIC
    src/application_source_package.cpp
    src/board_profile.cpp
    src/diagnostics.cpp
    src/parity_result.cpp
    src/profile_validator.cpp
    src/release_pr_gate.cpp
    src/run_session.cpp)

target_include_directories(ledart_core PUBLIC include)
target_compile_features(ledart_core PUBLIC cxx_std_17)
add_library(ledart::core ALIAS ledart_core)
