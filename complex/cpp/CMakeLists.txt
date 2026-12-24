cmake_minimum_required(VERSION 3.20)
project(troy_plus VERSION 1.0.0 LANGUAGES C CXX)

if(NOT WIN32)
  message(FATAL_ERROR "troy-plus targets Windows (Win32/x86) only")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

if(MINGW)
  add_compile_options(-Wall -Wextra -Wno-unused-parameter -Wno-cast-function-type)
  add_link_options(-static -static-libgcc -static-libstdc++)
elseif(MSVC)
  add_compile_options(/W3 /utf-8 /permissive-)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS NOMINMAX)
endif()

# Stable edition = same engine with the interactive menu and extra-feature rows compiled out.
# simple/cpp/CMakeLists.txt turns this ON; complex/cpp builds the full TROY+ overlay.
option(TROY_SIMPLE_EDITION "Build the stable edition (no in-game menu)" OFF)
message(STATUS "TROY_SIMPLE_EDITION = ${TROY_SIMPLE_EDITION}")

set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui)

# ---------------------------------------------------------------- third_party / imgui
add_library(imgui STATIC
  ${IMGUI_DIR}/imgui.cpp
  ${IMGUI_DIR}/imgui_draw.cpp
  ${IMGUI_DIR}/imgui_tables.cpp
  ${IMGUI_DIR}/imgui_widgets.cpp
  ${IMGUI_DIR}/backends/imgui_impl_dx9.cpp)
target_include_directories(imgui PUBLIC ${IMGUI_DIR} ${IMGUI_DIR}/backends)
target_link_libraries(imgui PUBLIC d3d9)

# ---------------------------------------------------------------- third_party / minhook (inline x86 hooks)
add_library(minhook STATIC
  third_party/minhook/src/buffer.c
  third_party/minhook/src/hook.c
  third_party/minhook/src/trampoline.c
  third_party/minhook/src/hde/hde32.c
  third_party/minhook/src/hde/hde64.c)
target_include_directories(minhook PUBLIC third_party/minhook/include third_party/minhook/src)

# ---------------------------------------------------------------- common (logging, math, protocol)
add_library(troy_common STATIC
  src/common/log.cpp
  src/common/math.cpp)
target_include_directories(troy_common PUBLIC src)
target_link_libraries(troy_common PUBLIC ws2_32)

# ---------------------------------------------------------------- core (settings, bridge protocol, dumper)
add_library(troy_core STATIC
  src/overlay/config/settings.cpp
  src/overlay/config/defaults.cpp
  src/overlay/config/settings_io.cpp
  src/overlay/config/settings_schema.cpp
  src/overlay/bridge/snapshot.cpp
  src/overlay/bridge/command.cpp
  src/overlay/bridge/bridge_server.cpp
  src/dumper/schema_registry.cpp
  src/dumper/dumper.cpp
  src/dumper/entity_dumper.cpp
  src/dumper/weapon_dumper.cpp
  src/dumper/socket_dumper.cpp
  src/dumper/camera_dumper.cpp)
target_include_directories(troy_core PUBLIC src third_party)
target_link_libraries(troy_core PUBLIC troy_common)

# ---------------------------------------------------------------- UI (overlay frame, menu, features, hooks)
add_library(troy_ui STATIC
  src/overlay/state.cpp
  src/overlay/overlay_frame.cpp
  src/overlay/render/style.cpp
  src/overlay/render/draw_list.cpp
  src/overlay/render/renderer.cpp
  src/overlay/input/hotkeys.cpp
  src/overlay/hooks/d3d9_hook.cpp
  src/overlay/menu/widgets.cpp
  src/overlay/menu/menu.cpp
  src/overlay/menu/kryon_menu.cpp
  src/overlay/menu/tab_aimbot.cpp
  src/overlay/menu/tab_visuals.cpp
  src/overlay/menu/tab_radar.cpp
  src/overlay/menu/tab_misc.cpp
  src/overlay/features/esp/esp.cpp
  src/overlay/features/esp/box_esp.cpp
  src/overlay/features/esp/skeleton_esp.cpp
  src/overlay/features/esp/health_bar.cpp
  src/overlay/features/esp/labels.cpp
  src/overlay/features/esp/edge_markers.cpp
  src/overlay/features/esp/world_items.cpp
  src/overlay/features/esp/hit_feed.cpp
  src/overlay/features/radar/radar.cpp
  src/overlay/features/radar/radar_math.cpp
  src/overlay/features/aimbot/fov_circle.cpp
  src/overlay/features/aimbot/aim_status.cpp
  src/overlay/features/misc/status_bar.cpp)
target_include_directories(troy_ui PUBLIC src third_party)
target_link_libraries(troy_ui PUBLIC troy_core imgui minhook d3d9 gdi32 user32)
if(TROY_SIMPLE_EDITION)
  target_compile_definitions(troy_ui PUBLIC TROY_SIMPLE=1)
endif()

# ---------------------------------------------------------------- overlay DLL
add_library(troy_overlay SHARED
  src/overlay/dllmain.cpp
  src/overlay/overlay.cpp)
target_link_libraries(troy_overlay PRIVATE troy_ui)
set_target_properties(troy_overlay PROPERTIES OUTPUT_NAME "troy_overlay" PREFIX "")

# ---------------------------------------------------------------- loader EXE
add_executable(troy_loader
  src/loader/main.cpp
  src/loader/options.cpp
  src/loader/game_config.cpp
  src/loader/game_process.cpp
  src/loader/console_client.cpp
  src/loader/agent_package.cpp
  src/loader/injector.cpp)
target_include_directories(troy_loader PRIVATE src third_party)
target_link_libraries(troy_loader PRIVATE troy_common)
set_target_properties(troy_loader PROPERTIES OUTPUT_NAME "troy-loader")

# ship the agent package next to the loader binary for convenience
add_custom_command(TARGET troy_loader POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/agent $<TARGET_FILE_DIR:troy_loader>/agent)

# ---------------------------------------------------------------- tests & selftest
enable_testing()

add_executable(troy_tests tests/test_main.cpp)
target_include_directories(troy_tests PRIVATE src third_party tests)
target_link_libraries(troy_tests PRIVATE troy_core)
target_compile_definitions(troy_tests PRIVATE TROY_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/data")
add_test(NAME troy_tests COMMAND troy_tests)

add_executable(troy_selftest tests/selftest_main.cpp tests/mock_agent.cpp)
target_include_directories(troy_selftest PRIVATE src third_party tests)
target_link_libraries(troy_selftest PRIVATE troy_ui d3d9 gdi32 user32)
set_target_properties(troy_selftest PROPERTIES OUTPUT_NAME "troy-selftest")
