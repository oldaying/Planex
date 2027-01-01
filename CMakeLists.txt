# Planex — the world kernel tree (v9 architecture, ADR-0097/0098)
#
# One shipping kernel: include/planex/world.h + src/world/ (six files,
# zero external dependencies; ADR-0099 added the pixel channel — the
# raster + BMP writer; ADR-0103 added the persistence half — restore).
# The legacy band-kernel line is retired
# to the archive tag legacy-band-kernel-2026-12-28 (ADR-0098).
#
# The instruments (instruments/intentflow/*) build here too — the
# research arm keeps its CI verification (slice suites, the derivation
# battery, the v5c client and its goldens). The classic arm is retired
# with the legacy face it called (ADR-0098 Decision 1).
#
# Build:   cmake -B build && cmake --build build
# Verify:  ./build/test_world          # the 144-law battery
#          ctest --test-dir build     # the battery + the instruments

cmake_minimum_required(VERSION 3.16)
project(planex VERSION 0.23.2 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

if(MSVC)
    add_compile_options(/W3 /utf-8)
    # _CRT_SECURE_NO_WARNINGS: strcpy/sscanf etc. (MSVC security nag)
    # _CRT_NONSTDC_NO_WARNINGS: strdup etc. (MSVC POSIX-name nag, C4996)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ============================================================
# The world kernel library
# ============================================================
add_library(planex_lib STATIC
    src/world/core.c
    src/world/behavior.c
    src/world/present.c
    src/world/protocol.c
    src/world/raster.c
    src/world/semantics.c
    src/world/textpos.c
    src/world/restore.c
    src/world/world.c
    src/world/settle.c
)
target_include_directories(planex_lib PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

# ============================================================
# The canonical tour (examples/world_counter.c, ADR-0097) — the
# STDOUT_DEMOS list is check_build_sync's pairing contract (the
# variable name is the gate's, kept from the pre-removal tree).
# ============================================================
set(STDOUT_DEMOS
    world_counter
    world_pixels
    world_session
    board
)
# The window tour (ADR-0102): X11 only — built when # The cocoa tour (ADR-0113): the pixel channel's macOS consumer —
# the window leg's last platform. ObjC (.m): the platform wrapper
# needs NSWindow; the kernel stays pure C17. CI's macos runner
# builds it with clang -Werror and diffs its golden. This list
# pairs with the Makefile's EXAMPLES_COCOA (the sync gate's
# contract — the gate counts examples/*.m like examples/*.c).
set(COCOA_DEMOS
    world_window_cocoa
)
if(APPLE)
    enable_language(OBJC)
    foreach(demo ${COCOA_DEMOS})
        add_executable(${demo} examples/${demo}.m)
        target_link_libraries(${demo} PRIVATE planex_lib
                            "-framework Cocoa")
    endforeach()
    message(STATUS "apple: the cocoa window tour (ADR-0113) builds")
endif()

# The win32 tour (ADR-0112): the pixel channel's win32 consumer —
# built only on Windows (the same consumer pattern as the X11 leg,
# one platform over). CI's windows runner builds it with /WX and
# diffs its golden. This list pairs with the Makefile's
# EXAMPLES_WIN32 (the build-sync gate's contract).
set(WIN32_DEMOS
    world_window_win32
)
if(WIN32)
    foreach(demo ${WIN32_DEMOS})
        add_executable(${demo} examples/${demo}.c)
        target_link_libraries(${demo} PRIVATE planex_lib gdi32 user32)
    endforeach()
    message(STATUS "win32: the window tour (ADR-0112) builds")
endif()

find_package(X11)
# succeeds, skipped elsewhere (Windows/MSVC). check_build_sync pairs
# this list with the Makefile's EXAMPLES_WINDOWED; the entry exists
# on every platform, the BUILD is conditional.
set(WINDOWED_DEMOS
    world_window
    world_density
)
find_package(X11)
find_library(XEXT_LIBRARY Xext)   # ADR-0129: MIT-SHM for the density tour
if(X11_FOUND)
    foreach(demo ${WINDOWED_DEMOS})
        add_executable(${demo} examples/${demo}.c)
        target_link_libraries(${demo} planex_lib ${X11_LIBRARIES})
        target_include_directories(${demo} PRIVATE ${X11_INCLUDE_DIRS})
        if(XEXT_LIBRARY)
            target_link_libraries(${demo} ${XEXT_LIBRARY})
        endif()
    endforeach()
    message(STATUS "X11 found: the window tour (ADR-0102) and the density tour (ADR-0129) build")
else()
    message(STATUS "no X11: the window tour (ADR-0102) is skipped")
endif()

# The type tour (ADR-0128): the text engine contract's first real
# consumer — FreeType + HarfBuzz over the committed Spleen 8x16
# BDF. Built when both are found; skipped with a notice elsewhere.
# check_build_sync pairs TYPE_DEMOS with the Makefile's EXAMPLES_TYPE.
find_package(Freetype)
find_library(HARFBUZZ_LIBRARY harfbuzz)
set(TYPE_DEMOS
    world_type
)
if(Freetype_FOUND AND HARFBUZZ_LIBRARY)
    foreach(demo ${TYPE_DEMOS})
        add_executable(${demo} examples/${demo}.c)
        target_include_directories(${demo} PRIVATE ${FREETYPE_INCLUDE_DIRS})
        target_link_libraries(${demo} planex_lib ${FREETYPE_LIBRARIES} ${HARFBUZZ_LIBRARY})
    endforeach()
    message(STATUS "freetype+harfbuzz found: the type tour (ADR-0128) builds")
else()
    message(STATUS "no freetype/harfbuzz: the type tour (ADR-0128) is skipped")
endif()

# The access tour (ADR-0130): the semantics channel's AT-SPI2 bridge
# over GDBus. Built when pkg-config finds gio-2.0; the golden smoke
# additionally needs dbus-run-session at run time (CI installs dbus).
# check_build_sync pairs ACCESS_DEMOS with the Makefile's EXAMPLES_ACCESS.
find_package(PkgConfig)
if(PkgConfig_FOUND)
    pkg_check_modules(GIO gio-2.0)
endif()
set(ACCESS_DEMOS
    world_access
)
if(GIO_FOUND)
    foreach(demo ${ACCESS_DEMOS})
        add_executable(${demo} examples/${demo}.c)
        target_include_directories(${demo} PRIVATE ${GIO_INCLUDE_DIRS})
        target_link_libraries(${demo} planex_lib ${GIO_LIBRARIES})
    endforeach()
    message(STATUS "gio found: the access tour (ADR-0130) builds")
else()
    message(STATUS "no gio-2.0: the access tour (ADR-0130) is skipped")
endif()

foreach(demo ${STDOUT_DEMOS})
    add_executable(${demo} examples/${demo}.c)
    target_link_libraries(${demo} planex_lib)
endforeach()

# ============================================================
# The 144-law battery (ADR-0097/0099/0100/0103/0104/0105/0106): one law per kernel claim.
# ============================================================
enable_testing()
add_executable(test_world tests/test_world.c)
target_link_libraries(test_world planex_lib)
add_test(NAME world_law_tests COMMAND test_world)

# ============================================================
# The intent-flow vertical slice (ADR-0025) — the research arm.
# The ifl core, the slice arm, and the self-judging E2 harness.
# The CLASSIC ARM is retired (ADR-0098): it existed to call the
# px_* face as the differential's control, and the face is gone;
# the recorded differential data stays in observations/.
# ============================================================
add_library(planex_slice_lib STATIC
    instruments/intentflow/baseline/src/ifl_core.c
    instruments/intentflow/baseline/src/ifl_merge.c
    instruments/intentflow/baseline/src/ifl_budget.c
)
target_include_directories(planex_slice_lib PUBLIC instruments/intentflow/baseline/include)

add_executable(slice_app instruments/intentflow/baseline/app/slice_app.c)
target_link_libraries(slice_app planex_slice_lib)
target_include_directories(slice_app PRIVATE instruments/intentflow/baseline/app)

add_executable(e2_engineering_leg instruments/intentflow/baseline/app/e2_engineering_leg.c)
target_link_libraries(e2_engineering_leg planex_slice_lib)
target_include_directories(e2_engineering_leg PRIVATE instruments/intentflow/baseline/app)

add_executable(test_slice_calibration instruments/intentflow/baseline/tests/test_slice_calibration.c)
target_link_libraries(test_slice_calibration planex_slice_lib)
add_test(NAME slice_calibration COMMAND test_slice_calibration)

add_executable(test_slice_property instruments/intentflow/baseline/tests/test_slice_property.c)
target_link_libraries(test_slice_property planex_slice_lib)
add_test(NAME slice_property COMMAND test_slice_property)

add_test(NAME slice_app_scenario COMMAND slice_app)
add_test(NAME e2_engineering_leg COMMAND e2_engineering_leg)

# ============================================================
# The v5 derivation tree (ADR-0026/0027) + the presentation
# client (ADR-0028) — self-contained (if5_/if5c_ namespaces).
# ============================================================
add_library(planex_v5_lib STATIC
    instruments/intentflow/derivation/src/if5_core.c
    instruments/intentflow/derivation/src/if5_merge.c
    instruments/intentflow/derivation/src/if5_budget.c
    instruments/intentflow/derivation/src/if5_cut.c
    instruments/intentflow/derivation/src/if5_tree.c
    instruments/intentflow/derivation/src/if5_schedule.c
    instruments/intentflow/derivation/src/if5_estimate.c
    instruments/intentflow/derivation/src/if5_cause.c
    instruments/intentflow/derivation/src/if5_judge.c
    instruments/intentflow/derivation/src/if5_projection.c
    instruments/intentflow/derivation/src/if5_process.c
    instruments/intentflow/derivation/src/if5_route.c
    instruments/intentflow/derivation/src/if5_snapshot.c
)
target_include_directories(planex_v5_lib PUBLIC instruments/intentflow/derivation/include)

foreach(suite calibration property cut seats mech structure snapshot)
    add_executable(test_v5_${suite} instruments/intentflow/derivation/tests/test_v5_${suite}.c)
    target_link_libraries(test_v5_${suite} planex_v5_lib)
    add_test(NAME v5_${suite} COMMAND test_v5_${suite})
endforeach()

# The master gate: BOTH cores in one binary (the frozen slice is the
# reference arm; scenario.h drives them in lockstep).
add_executable(test_v5_differential instruments/intentflow/derivation/tests/test_v5_differential.c)
target_link_libraries(test_v5_differential planex_v5_lib planex_slice_lib)
target_include_directories(test_v5_differential PRIVATE
    instruments/intentflow/derivation/src instruments/intentflow/baseline/src instruments/intentflow/baseline/app)
add_test(NAME v5_differential COMMAND test_v5_differential)

# The R3 presentation client (ADR-0028): the if5c library.
add_library(planex_v5c_lib STATIC
    instruments/intentflow/derivation/client/src/if5c_fb.c
    instruments/intentflow/derivation/client/src/if5c_font.c
    instruments/intentflow/derivation/client/src/if5c_layout.c
    instruments/intentflow/derivation/client/src/if5c_hit.c
    instruments/intentflow/derivation/client/src/if5c_ease.c
    instruments/intentflow/derivation/client/src/if5c_annotate.c
)
target_include_directories(planex_v5c_lib PUBLIC instruments/intentflow/derivation/client/include)
target_link_libraries(planex_v5c_lib planex_v5_lib)

foreach(suite render hit persist)
    add_executable(test_v5c_${suite} instruments/intentflow/derivation/client/tests/test_v5c_${suite}.c)
    target_link_libraries(test_v5c_${suite} planex_v5c_lib)
    add_test(NAME v5c_${suite} COMMAND test_v5c_${suite})
endforeach()

# The calculator demo + its committed goldens (F2's public form).
add_executable(if5c_calc instruments/intentflow/derivation/client/apps/if5c_calc.c)
target_link_libraries(if5c_calc planex_v5c_lib)
add_test(NAME if5c_calc_golden COMMAND if5c_calc
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
add_test(NAME if5c_calc_golden_cmp COMMAND
    ${CMAKE_COMMAND} -E compare_files
    ${CMAKE_CURRENT_BINARY_DIR}/if5c_calc_session.bmp
    ${CMAKE_CURRENT_SOURCE_DIR}/instruments/intentflow/derivation/client/tests/golden/if5c_calc.golden)

# ============================================================
# Install (ADR-0065/0080): headers, the static lib, planex.pc, and
# the config-file mode (find_package(planex)). The world lib has no
# optional dependencies, so the config file carries no
# find_dependency calls — the dependency-free-ness is itself the
# consumer contract (ADR-0097 Decision 1).
# ============================================================
install(TARGETS planex_lib ARCHIVE DESTINATION lib)
install(DIRECTORY include/planex/ DESTINATION include/planex)
configure_file(misc/planex.pc.in planex.pc @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/planex.pc DESTINATION lib/pkgconfig)

set_target_properties(planex_lib PROPERTIES OUTPUT_NAME planex)
install(TARGETS planex_lib
        EXPORT planexTargets
        ARCHIVE DESTINATION lib)
install(EXPORT planexTargets
        NAMESPACE planex::
        DESTINATION lib/cmake/planex)
add_library(planex::planex ALIAS planex_lib)
add_library(planex::planex_lib ALIAS planex_lib)
include(CMakePackageConfigHelpers)
write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/planexConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion)
# Written directly (not configure_file'd): ${CMAKE_CURRENT_LIST_DIR} must
# survive verbatim — @ONLY would expand it HERE into a source-dir path.
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/planexConfig.cmake
"# planexConfig - consumers find_package(planex) and link planex::planex_lib.
# The world kernel is dependency-free (C17 libc only; ADR-0097): no
# find_dependency calls belong here.
if(NOT TARGET planex::planex_lib)
  include(\"\${CMAKE_CURRENT_LIST_DIR}/planexTargets.cmake\")
endif()
")
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/planexConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/planexConfigVersion.cmake
    DESTINATION lib/cmake/planex)
