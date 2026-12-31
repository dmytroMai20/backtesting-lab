include(GoogleTest)

add_executable(bt_smoke_test
    smoke_test.cpp
)

target_link_libraries(bt_smoke_test PRIVATE
    bt::backtesting_engine
    GTest::gtest_main
)

target_compile_features(bt_smoke_test PRIVATE cxx_std_23)

target_compile_options(bt_smoke_test PRIVATE
    -Wall -Wextra -Wpedantic -Werror
)

gtest_discover_tests(bt_smoke_test)

add_executable(bt_event_model_test
    event_model_test.cpp
)

target_link_libraries(bt_event_model_test PRIVATE
    bt::backtesting_engine
    GTest::gtest_main
)

target_compile_features(bt_event_model_test PRIVATE cxx_std_23)

target_compile_options(bt_event_model_test PRIVATE
    -Wall -Wextra -Wpedantic -Werror
)

gtest_discover_tests(bt_event_model_test)

add_executable(bt_byte_io_test
    byte_io_test.cpp
)

target_link_libraries(bt_byte_io_test PRIVATE
    bt::backtesting_engine
    GTest::gtest_main
)

target_compile_features(bt_byte_io_test PRIVATE cxx_std_23)

target_compile_options(bt_byte_io_test PRIVATE
    -Wall -Wextra -Wpedantic -Werror
)

gtest_discover_tests(bt_byte_io_test)

add_executable(bt_framer_test
    framer_test.cpp
)

target_link_libraries(bt_framer_test PRIVATE
    bt::backtesting_engine
    GTest::gtest_main
)

target_compile_features(bt_framer_test PRIVATE cxx_std_23)

target_compile_options(bt_framer_test PRIVATE
    -Wall -Wextra -Wpedantic -Werror
)

gtest_discover_tests(bt_framer_test)
