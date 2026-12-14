cmake_minimum_required(VERSION 3.20)

project(Ryouiki VERSION 0.3.0 LANGUAGES C)

include(GNUInstallDirs)

# Tests and examples default to ON only when Ryouiki is the top-level project.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(RYOUIKI_IS_TOP_LEVEL ON)
else()
  set(RYOUIKI_IS_TOP_LEVEL OFF)
endif()

option(RYOUIKI_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(RYOUIKI_BUILD_TESTS "Build the Ryouiki unit tests" ${RYOUIKI_IS_TOP_LEVEL})
option(RYOUIKI_BUILD_EXAMPLES "Build the Ryouiki examples" ${RYOUIKI_IS_TOP_LEVEL})

# C17 where CMake knows it (3.21+); CMake 3.20 only knows up to C11.
if(CMAKE_VERSION VERSION_LESS 3.21)
  set(RYOUIKI_C_STANDARD 11)
else()
  set(RYOUIKI_C_STANDARD 17)
endif()

# Compiler warnings, applied per target (never leaked to consumers).
function(ryouiki_set_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4)
    if(RYOUIKI_WARNINGS_AS_ERRORS)
      target_compile_options(${target} PRIVATE /WX)
    endif()
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    if(RYOUIKI_WARNINGS_AS_ERRORS)
      target_compile_options(${target} PRIVATE -Werror)
    endif()
  endif()
endfunction()

function(ryouiki_set_standard target)
  set_target_properties(${target} PROPERTIES
    C_STANDARD ${RYOUIKI_C_STANDARD}
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF)
endfunction()

# ---------------------------------------------------------------------------
# Library (static, no dependencies: nothing is fetched)
# ---------------------------------------------------------------------------
add_library(ryouiki STATIC
  src/ryouiki_registry.c
  src/ryouiki_hit.c
  src/ryouiki_focus.c
  src/ryouiki_mouse.c)
add_library(Ryouiki::ryouiki ALIAS ryouiki)

target_include_directories(ryouiki
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
ryouiki_set_standard(ryouiki)
ryouiki_set_warnings(ryouiki)

# ---------------------------------------------------------------------------
# Tests (all labelled `unit`; no terminal, no network; see tests/CMakeLists.txt)
# ---------------------------------------------------------------------------
if(RYOUIKI_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

# ---------------------------------------------------------------------------
# Examples (headless stdout demos; no terminal needed)
# ---------------------------------------------------------------------------
if(RYOUIKI_BUILD_EXAMPLES)
  add_executable(hit_table examples/hit_table.c)
  target_link_libraries(hit_table PRIVATE ryouiki)
  ryouiki_set_standard(hit_table)
  ryouiki_set_warnings(hit_table)

  # The demo checks its own expectations and prints a final verdict line.
  if(RYOUIKI_BUILD_TESTS)
    add_test(NAME example.hit_table COMMAND hit_table)
    set_tests_properties(example.hit_table PROPERTIES
      LABELS unit
      PASS_REGULAR_EXPRESSION "all probes match")
  endif()

  # Scripted Tab / Shift+Tab focus cycle (no terminal, no mouse).
  add_executable(focus_two_widgets examples/focus_two_widgets.c)
  target_link_libraries(focus_two_widgets PRIVATE ryouiki)
  ryouiki_set_standard(focus_two_widgets)
  ryouiki_set_warnings(focus_two_widgets)

  if(RYOUIKI_BUILD_TESTS)
    add_test(NAME example.focus_two_widgets COMMAND focus_two_widgets)
    set_tests_properties(example.focus_two_widgets PROPERTIES
      LABELS unit
      PASS_REGULAR_EXPRESSION "focus sequence matches")
  endif()

  # Scripted click-to-focus with the mouse path (no terminal, own event struct).
  add_executable(click_to_focus examples/click_to_focus.c)
  target_link_libraries(click_to_focus PRIVATE ryouiki)
  ryouiki_set_standard(click_to_focus)
  ryouiki_set_warnings(click_to_focus)

  if(RYOUIKI_BUILD_TESTS)
    add_test(NAME example.click_to_focus COMMAND click_to_focus)
    set_tests_properties(example.click_to_focus PROPERTIES
      LABELS unit
      PASS_REGULAR_EXPRESSION "click-to-focus sequence matches")
  endif()
endif()

# ---------------------------------------------------------------------------
# Install: static library + public headers (+ exported targets)
# ---------------------------------------------------------------------------
install(TARGETS ryouiki
  EXPORT RyouikiTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT RyouikiTargets
  NAMESPACE Ryouiki::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Ryouiki)
