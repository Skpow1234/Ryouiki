# Included from the top-level CMakeLists.txt (only when RYOUIKI_BUILD_TESTS=ON).
# Every test is labelled `unit`: deterministic, no terminal, no network.
# There are no `integration` tests yet (they arrive with the optional Chakai glue).

# Each test file is one executable holding several named cases. Cases are
# declared in the C file as `TEST(name)`; the lines are scanned here so every
# case becomes its own CTest entry `<file>.<name>`. A case missing from the
# table at the bottom of the file triggers an unused-function warning.
function(ryouiki_add_test_file test_name)
  add_executable(${test_name} ${CMAKE_CURRENT_SOURCE_DIR}/${test_name}.c)
  target_link_libraries(${test_name} PRIVATE ryouiki)
  ryouiki_set_standard(${test_name})
  ryouiki_set_warnings(${test_name})
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/${test_name}.c)
  file(STRINGS ${CMAKE_CURRENT_SOURCE_DIR}/${test_name}.c case_lines
    REGEX "^TEST\\([A-Za-z0-9_]+\\)")
  foreach(line IN LISTS case_lines)
    string(REGEX REPLACE "^TEST\\(([A-Za-z0-9_]+)\\).*" "\\1" case_name "${line}")
    add_test(NAME ${test_name}.${case_name} COMMAND ${test_name} ${case_name})
    set_tests_properties(${test_name}.${case_name} PROPERTIES LABELS unit)
  endforeach()
endfunction()

foreach(test_name
    registry_add registry_remove registry_errors hit_test overlap_policy
    edge_overflow property_hit focus_set focus_cycle focus_removal focus_signal
    property_focus mouse_focus_at mouse_event mouse_skip mouse_enabled mouse_signal focus_skip version)
  ryouiki_add_test_file(${test_name})
endforeach()

# Keep the version macros in include/ryouiki/ryouiki.h in sync with project().
target_compile_definitions(version PRIVATE
  RYOUIKI_EXPECTED_VERSION_MAJOR=${PROJECT_VERSION_MAJOR}
  RYOUIKI_EXPECTED_VERSION_MINOR=${PROJECT_VERSION_MINOR}
  RYOUIKI_EXPECTED_VERSION_PATCH=${PROJECT_VERSION_PATCH})
