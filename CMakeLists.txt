cmake_minimum_required(VERSION 3.20)

project(MiniStockExchange VERSION 0.1.0 LANGUAGES CXX)

# Core exchange library
add_library(exchange_core STATIC
    src/OrderBook.cpp
    src/Order.cpp
    src/Exchange.cpp
)

# Make headers accessible to the library and its consumers
target_include_directories(exchange_core PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)

# Require C++20
target_compile_features(exchange_core PUBLIC cxx_std_20)

# Main application
add_executable(exchange_cli
    app/main.cpp
)

# Link our application against the exchange library
target_link_libraries(exchange_cli PRIVATE exchange_core)

# Benchmark executable
add_executable(exchange_benchmark
    benchmarks/exchange_benchmark.cpp
)
# Link benchmark against exchange library
target_link_libraries(exchange_benchmark PRIVATE exchange_core)

include(CTest)

if(BUILD_TESTING)
    add_executable(exchange_tests
        tests/test_order_book.cpp
    )

    add_executable(exchange_trades
        tests/test_matching.cpp
    )

    add_executable(exchange_partial
        tests/test_partial_fills.cpp
    )

    add_executable(exchange_pt
        tests/test_price_time.cpp
    )

    add_executable(comprehensive_tests
        tests/test_comprehensive.cpp
    )

    add_executable(exchange_multi_book
        tests/test_exchange.cpp
    )

    target_link_libraries(exchange_tests
        PRIVATE exchange_core
    )

    target_link_libraries(exchange_trades
        PRIVATE exchange_core
    )

    target_link_libraries(exchange_partial
        PRIVATE exchange_core
    )

    target_link_libraries(exchange_pt
        PRIVATE exchange_core
    )

    target_link_libraries(comprehensive_tests
        PRIVATE exchange_core
    )

    target_link_libraries(exchange_multi_book
        PRIVATE exchange_core
    )

    add_test(
        NAME exchange_smoke_test
        COMMAND exchange_tests
    )

    add_test(
        NAME exchange_cli_starts
        COMMAND ${CMAKE_COMMAND}
            "-DEXECUTABLE=$<TARGET_FILE:exchange_cli>"
            "-DSCENARIO=${CMAKE_CURRENT_SOURCE_DIR}/tests/scenarios/startup.txt"
            "-DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/tests/scenarios/startup_output.txt"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/run_scenario.cmake"
    )

    add_test(
        NAME exchange_trades_match
        COMMAND exchange_trades
    )

    add_test(
        NAME exchange_partial_fills
        COMMAND exchange_partial
    )

    add_test(
        NAME exchange_price_time
        COMMAND exchange_pt
    )

    add_test(
        NAME comprehensive_tests
        COMMAND comprehensive_tests
    )

    add_test(
        NAME exchange_multi_book
        COMMAND exchange_multi_book
    )

endif()
