# CMake generated Testfile for 
# Source directory: /home/dante/CPP/Projects/MiniSE
# Build directory: /home/dante/CPP/Projects/MiniSE/build
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test([=[exchange_smoke_test]=] "/home/dante/CPP/Projects/MiniSE/build/exchange_tests")
set_tests_properties([=[exchange_smoke_test]=] PROPERTIES  _BACKTRACE_TRIPLES "/home/dante/CPP/Projects/MiniSE/CMakeLists.txt;38;add_test;/home/dante/CPP/Projects/MiniSE/CMakeLists.txt;0;")
add_test([=[exchange_cli_starts]=] "/home/dante/CPP/Projects/MiniSE/build/exchange_cli")
set_tests_properties([=[exchange_cli_starts]=] PROPERTIES  PASS_REGULAR_EXPRESSION "Mini Stock Exchange" _BACKTRACE_TRIPLES "/home/dante/CPP/Projects/MiniSE/CMakeLists.txt;43;add_test;/home/dante/CPP/Projects/MiniSE/CMakeLists.txt;0;")
