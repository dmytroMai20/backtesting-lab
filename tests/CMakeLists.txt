include(GoogleTest)

add_executable(bt_smoke_test
    smoke_test.cpp
)

target_link_libraries(bt_smoke_test PRIVATE
    bt::backtesting_engine
    GTest::gtest_main
)

target_compile_features(bt_smoke_test PRIVATE cxx_std_20)

target_compile_options(bt_smoke_test PRIVATE
    -Wall -Wextra -Wpedantic -Werror
)

gtest_discover_tests(bt_smoke_test)
