cmake_minimum_required(VERSION 3.24)

project(backtesting-engine LANGUAGES CXX)

add_library(backtesting_engine STATIC
    src/version.cpp
)

# Namespaced alias so consumers link bt::backtesting_engine.
add_library(bt::backtesting_engine ALIAS backtesting_engine)

# C++23 required, no compiler extensions. Set as target properties / compile
# feature rather than globally so the standard travels with the target.
target_compile_features(backtesting_engine PUBLIC cxx_std_23)
set_target_properties(backtesting_engine PROPERTIES
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

# Public headers resolve as <bt/...>.
target_include_directories(backtesting_engine PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Warning level for our own translation units only (PRIVATE).
target_compile_options(backtesting_engine PRIVATE
    -Wall -Wextra -Wpedantic -Werror
)

include(FetchContent)

# GoogleTest, pinned to an exact release tag for reproducibility (ADR-0001 D2/D3).
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.17.0
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(googletest)

# Expose GoogleTest headers as SYSTEM includes so its headers never trip the
# strict -Werror warning set we apply to our own test translation units.
set_target_properties(gtest gtest_main gmock gmock_main PROPERTIES SYSTEM TRUE)

enable_testing()
add_subdirectory(tests)
