# Stable edition of the C++ overlay: the same engine as ../../complex/cpp with the
# interactive menu compiled out (TROY_SIMPLE_EDITION=ON).
cmake_minimum_required(VERSION 3.20)
project(troy_simple_stable LANGUAGES C CXX)

set(TROY_SIMPLE_EDITION ON CACHE BOOL "Build the stable edition (no in-game menu)" FORCE)
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../../complex/cpp" "${CMAKE_BINARY_DIR}/troy_engine")
