# Planex CMakeLists.txt — works with MSVC, GCC, Clang
#
# Zero external dependencies required to build.
# FreeType + fontconfig are optional (auto-detected via find_package).
# If not found, Planex uses built-in 8x16 bitmap font (ASCII only).
#
# Usage:
#   cmake -B build
#   cmake --build build --config Release
#   build\Release\counter_x11.exe       (Windows)
#   ./build/counter_x11                  (Linux/macOS)
#
# To get CJK font support (optional):
#   vcpkg install freetype fontconfig
#   cmake -B build -DCMAKE_TOOLCHAIN_FILE=[vcpkg]/scripts/buildsystems/vcpkg.cmake

cmake_minimum_required(VERSION 3.16)
project(planex VERSION 0.10.9 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/W3 /utf-8)
    # _CRT_SECURE_NO_WARNINGS: strcpy/sscanf etc. (MSVC security nag)
    # _CRT_NONSTDC_NO_WARNINGS: strdup etc. (MSVC POSIX-name nag, C4996
    # — seen on tests/test_meaning_extensions.c in the first real Windows build)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ============================================================
# Core sources — zero external dependencies
# ============================================================

# ADR-0056 Stage 4 (the retirement): the shipping kernel IS the tape
# kernel now (mirrors the Makefile's CORE_SRCS swap — the build-sync
# gate's two-files rule). The nine retired files live on in git
# history; their semantics ship as planex_surface.c (the surface
# port) on tape_kernel.c (the band kernel). Platform faces unchanged.
set(CORE_SOURCES
    src/act/planex_surface.c   # the px_* public surface, band-native (ADR-0056);
                           # §1-§5+§8 remain here, §6/§7/§9 split out (ADR-0092)
    src/present/feedback.c         # §6 feedback loop (ADR-0092 split)
    src/act/interaction.c      # §7 interaction phase machine (ADR-0092 split)
    src/present/layout.c           # §9 layout + px_now_ms (ADR-0092 split)
    src/present/hit.c              # §8 hit/region/afford (ADR-0092 split)
    src/present/perception.c       # §4 perception registry (ADR-0092 split)
    src/meaning/undo.c             # §5 undo/redo (ADR-0092 split)
    src/meaning/estimate.c         # §2 estimate + derived (ADR-0092 split)
    src/meaning/closure.c          # §3 closure lifecycle (ADR-0092 split)
    src/meaning/relation.c         # §1 relation graph (ADR-0092 split)
    src/act/tape_kernel.c      # the tape kernel — the shipping kernel now
    src/present/fb.c
    src/present/font.c
    src/present/a11y.c
    src/act/actor.c        # v3 prototype (essence derivation v3 / Path B)
    src/meaning/breakdown.c    # v3 prototype (essence derivation v3 / Path B)
    src/present/a11y_bridge_atspi.c  # v0.7 L4: AT-SPI2 adapter behind the a11y query-side contract (PX_A11Y_ATSPI)
    src/present/text_wrap.c         # v0.10 (ADR-0072): measure + UAX#14-lite wrap
    src/present/edit_visual.c       # v0.10 (ADR-0074): caret + selection visuals
    src/present/solver.c            # v0.10.2 (ADR-0083): strength-weighted linear constraints
    src/present/font_shaping.c      # v0.10.1: ALWAYS in core — its no-HB rungs are honest
                           # degrades and font_ttf.c calls
                           # px_shaped_cache_clear_all unconditionally
    src/acta/core.c                 # v9 (ADR-0097): the Acta kernel — the essence-first
                           # face; self-contained (no px_/v6_ faces)
    src/acta/behavior.c             # Acta law L3: behaviors (sampled state)
    src/acta/present.c              # Acta laws L4/L5/L6: trace, presentations, act path
    src/acta/protocol.c             # Acta law L7: the commitment protocol
)

# ============================================================
# Optional: FreeType (CJK font rendering)
# ============================================================

find_package(Freetype QUIET)
if(Freetype_FOUND)
    message(STATUS "FreeType found — CJK font support enabled")
    list(APPEND CORE_SOURCES src/present/font_ttf.c)
    add_compile_definitions(PLANEX_HAVE_FREETYPE=1)
else()
    message(STATUS "FreeType NOT found — using built-in 8x16 bitmap font (ASCII only)")
endif()

# ============================================================
# Optional: fontconfig (font discovery by name)
# ============================================================

find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(FONTCONFIG QUIET fontconfig)
endif()
if(FONTCONFIG_FOUND)
    message(STATUS "fontconfig found — font discovery by name enabled")
    add_compile_definitions(PLANEX_HAVE_FONTCONFIG=1)
endif()

# ============================================================
# Backend selection (auto-detect)
# ============================================================

if(WIN32)
    set(BACKEND_SOURCES src/present/win32.c src/present/app.c)
    set(BACKEND_LIBS gdi32 user32 imm32)
    set(BACKEND_DEF PLANEX_BACKEND_WIN32)
    message(STATUS "Backend: Win32 (GDI)")
elseif(APPLE)
    set(BACKEND_SOURCES src/present/cocoa.c src/present/app.c)
    set(BACKEND_LIBS "-framework Cocoa")
    set(BACKEND_DEF PLANEX_BACKEND_COCOA)
    message(STATUS "Backend: Cocoa")
else()
    find_package(X11 QUIET)
    # CI runners have libX11 installed but no $DISPLAY: the X11 backend
    # then fails every px_window_new at test time (clipboard/title/touch
    # legs, ADR-0064/0068/0069). Probe an actual connection the way the
    # tests do; no DISPLAY or refused connection -> headless, the same
    # degrade the make track's BACKEND=headless uses in CI.
    set(X11_PROBE_OK FALSE)
    if(X11_FOUND AND NOT DEFINED ENV{DISPLAY})
        message(STATUS "X11 libs found but \$DISPLAY unset -> headless for tests")
    elseif(X11_FOUND)
        set(X11_PROBE_OK TRUE)
    endif()
    if(X11_PROBE_OK)
        set(BACKEND_SOURCES src/present/x11.c src/present/app.c)
        find_library(X11_LIB_PATH X11)
        find_library(XEXT_LIB_PATH Xext)
        set(BACKEND_LIBS ${X11_LIB_PATH} ${XEXT_LIB_PATH})
        set(BACKEND_DEF PLANEX_BACKEND_X11)
        message(STATUS "Backend: X11 (libs: ${X11_LIB_PATH} ${XEXT_LIB_PATH})")
    else()
        set(BACKEND_SOURCES src/present/headless.c src/present/app.c)
        set(BACKEND_DEF PLANEX_BACKEND_HEADLESS)
        message(STATUS "Backend: headless (no X11 found)")
    endif()
endif()

add_compile_definitions(${BACKEND_DEF})

# ============================================================
# Library
# ============================================================

add_library(planex_lib STATIC ${CORE_SOURCES} ${BACKEND_SOURCES})
target_include_directories(planex_lib PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>            # ADR-0094 plane dirs
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src/act>       # flat "act_internal.h" includes
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src/meaning>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src/present>
    $<INSTALL_INTERFACE:include>)

if(Freetype_FOUND)
    # PRIVATE (was PUBLIC): a static lib's consumers must not inherit
    # Freetype::Freetype in the link interface (the export carried it
    # and every consumer's find_package(planex) failed on the missing
    # target). The headers do not expose FreeType types — the include
    # dirs of an optional dep are an implementation detail.
    target_link_libraries(planex_lib PRIVATE Freetype::Freetype)
endif()
if(FONTCONFIG_FOUND)
    target_link_libraries(planex_lib PRIVATE ${FONTCONFIG_LIBRARIES})
    target_include_directories(planex_lib PRIVATE ${FONTCONFIG_INCLUDE_DIRS})
endif()
if(BACKEND_LIBS)
    target_link_libraries(planex_lib PUBLIC ${BACKEND_LIBS})
endif()

# Link math library
if(NOT WIN32)
    target_link_libraries(planex_lib PUBLIC m)
endif()

# ============================================================
# Demos — post-ADR-0005 (4-abstraction era)
#
# Only demos using the new 4-abstraction API (Relation + Estimate +
# Closure + Perception) are listed. Old 3-abstraction demos were
# removed in commit c24bbcab57.
#
# See docs/concepts/why-four-abstractions.md (to be written) and
# ADR-0005 for the API change.
# ============================================================

# Demos that build + run on the new API
set(STDOUT_DEMOS
    counter_4abs         # canonical 4-abstraction hello world
    multi_perception     # why Perception is a 4th abstraction
    perception_smoke     # Phase 1 API validation (9 tests)
    perception_phase2    # Phase 2 runtime validation (7 tests)
    undo_via_graph       # ADR-0002 Relation necessity proof (7+2 tests)
    afford_hints_demo    # ADR-0030 the presentation half of the afford query
    antipattern_estimate  # why Estimate is necessary (3 anti-patterns)
    antipattern_closure   # why Closure is necessary (5 anti-patterns)
    antipattern_perception # why Perception is necessary (4 anti-patterns)
    counter_denotative    # (c) route single-state prototype (4 tests)
    calculator_denotative # (c) route multi-state prototype (4 tests)
    editor_meaning        # phenomenological school prototype
    hover_drag_interaction  # px_interaction regression demo (was Makefile-only — build-sync gate 13 catch)
    semantic_drift_probe    # ADR-0023: mid-flight semantic reinterpretation probe
    integration_4abs      # 4 abstractions working simultaneously
    confidence_demo       # confidence field in real use
    animation_demo        # time as first-class dimension
    palette_afford        # v0.7 L1: afford-routed app, zero raw-coordinate clicks
    designer_tools        # v0.8 L2: drag-begin afford — drags decided by the graph
    async_demo            # PROMISE/DECLARE/FAIL lifecycle
    relation_three_place          # v3: 3-place Relation (actor parameter)
    closure_perlocution    # v3: Searle level 3 effect-of-utterance
    perception_interpretant  # v3: Peirce interpretant gap
    meaning_breakdown     # v3: Zuhandenheit/breakdown (prototype, not admitted)
    scroll_list               # v0.9 ADR-0031: the wheel form + label defense + P34/P38
    resize_panel              # v0.10.4 (ADR-0085): P35 — declared-constraint resize
    flex_grid                # v0.10.5 (ADR-0086): P41 — flexbox/grid as solver declarations
    knob                     # v0.10.6 (ADR-0087): P37 — the rotary knob: drag process + the named angle math
    acta_counter             # v9 (ADR-0097): the Acta kernel's canonical tour — eight laws, one counter
)

foreach(demo ${STDOUT_DEMOS})
    add_executable(${demo} examples/${demo}.c)
    target_link_libraries(${demo} planex_lib)
endforeach()

# ============================================================
# Windowed demos (need backend)
# ============================================================

set(WINDOWED_DEMOS
    counter_perception_window  # Phase 2 capstone — perception-driven window
    counter_interactive       # (c) route prototype with real window (2 tests)
    hover_drag_4abs          # boundary demo: hover+drag with 7 hacks (ADR-0006)
    a11y_orca_demo           # v0.8 Cross-cutting A: orca end-to-end evidence app
    dock_struts              # v0.10.1 (ADR-0082): struts + fullscreen — the dock
)

foreach(demo ${WINDOWED_DEMOS})
    add_executable(${demo} examples/${demo}.c)
    target_link_libraries(${demo} planex_lib)
endforeach()

# ============================================================
# All demos now use the post-ADR-0005 4-abstraction API.
# (Prototype demos above were migrated in commits 46a94386, f0c81fd3,
#  915996d8, 22605ec0.)

# ============================================================
# Tests
# ============================================================

enable_testing()
add_executable(test_core tests/test_core.c)
target_link_libraries(test_core planex_lib)
add_test(NAME core_tests COMMAND test_core)
    # test_core writes/reads relative "build/..." paths (its golden-bmp
    # round-trip, tests/test_core.c:851) — ctest's cwd is the build
    # dir, so give the test the repo's build/ layout it expects.
    set_tests_properties(core_tests PROPERTIES
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

# Essence orthogonality test suite — proves the 4 abstractions are
# truly orthogonal (not implicitly coupled). See tests/test_orthogonality.c
# for the full design and documented essence gaps.
add_executable(test_orthogonality tests/test_orthogonality.c)
target_link_libraries(test_orthogonality planex_lib)
add_test(NAME orthogonality_tests COMMAND test_orthogonality)

# Feedback (v0.4) test suite — validates the 5th essence category.
# Per essence-derivation-v2.md and ADR-0008, Feedback is closed-loop
# coupling: intent → action → state → perception → next intent.
add_executable(test_feedback tests/test_feedback.c)
target_link_libraries(test_feedback planex_lib)
add_test(NAME feedback_tests COMMAND test_feedback)

# v0.5 leak-budget retire test suite — validates that the 7 L2 leaks
# retired in v0.5 (4 Estimate + 3 Perception) are actually closed.
# Per ADR-0013 (v0.5 leak-budget retire) + canonical/leak-budgets.md
# §2 (Estimate) + §4 (Perception). Without this test in CI, the
# ADR-0013 falsifiability contract is silent — the test existed in
# the Makefile as `make test_leak_retirement` but no CI job invoked it, so a
# regression that re-introduced an L2 leak would not break the build.
# Wired into all 4 ci.yml jobs in the same commit.
add_executable(test_leak_retirement tests/test_leak_retirement.c)
target_link_libraries(test_leak_retirement planex_lib)
add_test(NAME leak_retirement_tests COMMAND test_leak_retirement)

# Interaction + leak-retire test suite — validates the 7th canonical
# abstraction (px_interaction: inert hot path, transitions-only bridges;
# section D is THE INVARIANT's normative enforcement per ADR-0018) + the
# v0.6 retires (confidence predictive loop, representamen free_fn,
# a11y query side, loop feedback budget).
# Per ADR-0016 (stays proposed as protocol record) + canonical/leak-budgets.md v0.6 retire summary.
add_executable(test_interaction_process tests/test_interaction_process.c)
target_link_libraries(test_interaction_process planex_lib)
add_test(NAME interaction_process_tests COMMAND test_interaction_process)

# v0.7 line-by-line verification suite — one section per v0.7-roadmap
# line as it ships. Section A (Line 1): intent compilation routing —
# px_afford_compile as the window-free compile step behind the app's
# opt-in intent_graph path, the px_pointer_intent value contract
# (embedded region label survives capture + replay), and the routing
# semantics (afforded → closure trigger, unresolved → raw fallback).
add_executable(test_intent_compilation tests/test_intent_compilation.c)
target_link_libraries(test_intent_compilation planex_lib)
add_test(NAME intent_compilation_tests COMMAND test_intent_compilation)

# v0.8 line verification suite — validates the keyboard channel:
# the derived focus ring (regions that afford closures, in creation
# order), px_afford_compile_focus and the px_key_intent value
# contract, the app-level key routing decision, and channel
# orthogonality (one graph, two channels, one closure).
add_executable(test_keyboard_channel tests/test_keyboard_channel.c)
target_link_libraries(test_keyboard_channel planex_lib)
add_test(NAME keyboard_channel_tests COMMAND test_keyboard_channel)

# Redo suite — ADR-0029: the reverse stack the corpus P20 verdict
# named. Verifies undo/redo toggle idempotence, linear-history
# invalidation, multi-entry snapshots, and lifetime safety.
add_executable(test_redo tests/test_redo.c)
target_link_libraries(test_redo planex_lib)
add_test(NAME redo_tests COMMAND test_redo)

# Affordance hint suite — ADR-0030: the presentation half of the
# affordance query. Verifies hints derive from AFFORDS edges, the
# dual-form precedence rule, render purity, and registry enumeration.
add_executable(test_afford_hints tests/test_afford_hints.c)
target_link_libraries(test_afford_hints planex_lib)
add_test(NAME afford_hint_tests COMMAND test_afford_hints)

# Wheel suite — ADR-0031: the estimate-target compile form + the
# label defense (ADR-0033). Verifies the compile, the value
# contract, the z-scan-down bubbling, the miss/fallback contract,
# lifetime filtering, the three projections, and the exact
# app-level routing decision.
add_executable(test_wheel tests/test_wheel.c)
target_link_libraries(test_wheel planex_lib)
add_test(NAME wheel_tests COMMAND test_wheel)

# Forms-scan suite — ADR-0032: the batch afford-forms scan.
# Verifies equivalence with the per-region path (randomized),
# registry report order, forms OR, bidirectional matching,
# lifetime safety, and single-pass edge accounting.
add_executable(test_forms_scan tests/test_forms_scan.c)
target_link_libraries(test_forms_scan planex_lib)
add_test(NAME forms_scan_tests COMMAND test_forms_scan)

# The lens-laws suite (ADR-0045, the T-W4 landing — the web excavation's
# registered base/protocol-boundary arm): GetPut/PutGet as property tests
# over Perception (the get) and affordance-driven input (the putback).
add_executable(test_lens tests/test_lens.c)
target_link_libraries(test_lens planex_lib)
add_test(NAME lens_laws_tests COMMAND test_lens)

# The clipboard surface suite (v0.10, ADR-0064 — the audit gap A1
# closed: set/get round-trip, empty-clear, ownership handover,
# UTF-8, NULL guards; headless in CI exercises the in-process box,
# x11 under Xvfb exercises the ICCCM selection path).
add_executable(test_clipboard tests/test_clipboard.c)
target_link_libraries(test_clipboard planex_lib)
add_test(NAME clipboard_tests COMMAND test_clipboard)

# The PRIMARY-selection suite (v0.10.1, ADR-0076 — the successor
# ADR-0064 registered). Same gate as the clipboard suite.
add_executable(test_primary tests/test_primary.c)
target_link_libraries(test_primary planex_lib)
add_test(NAME primary_tests COMMAND test_primary)

# The shape-cache suite (v0.10.1, ADR-0077 — ADR-0070's registered
# successor). Full rung only; the file self-degrades to SKIP.
add_executable(test_shape_cache tests/test_shape_cache.c)
target_link_libraries(test_shape_cache planex_lib)
add_test(NAME shape_cache_tests COMMAND test_shape_cache)

# The hit-cache suite (v0.10.1, ADR-0078 — ADR-0075's registered
# successor). Full rung only; the file self-degrades to SKIP.
add_executable(test_hit_cache tests/test_hit_cache.c)
target_link_libraries(test_hit_cache planex_lib)
add_test(NAME hit_cache_tests COMMAND test_hit_cache)

# The IME-preedit suite (v0.10.1, ADR-0081 — the text-input layer's
# registration from ADR-0075). Runs everywhere (the headless rung).
add_executable(test_preedit tests/test_preedit.c)
target_link_libraries(test_preedit planex_lib)
add_test(NAME preedit_tests COMMAND test_preedit)

# The WM-state suite (v0.10.1, ADR-0082 — ADR-0066's two halves).
add_executable(test_wm_state tests/test_wm_state.c)
target_link_libraries(test_wm_state planex_lib)
add_test(NAME wm_state_tests COMMAND test_wm_state)

# The constraint-solver suite (v0.10.2, ADR-0083 — the foundation
# math leg; backend-free).
add_executable(test_solver tests/test_solver.c)
target_link_libraries(test_solver planex_lib)
add_test(NAME solver_tests COMMAND test_solver)

# The layout-solver surface suite (v0.10, ADR-0067 — the C6 leg's
# S1-S5 contract on the public px_layout_solve).
add_executable(test_layout_solver tests/test_layout_solver.c)
target_link_libraries(test_layout_solver planex_lib)
add_test(NAME layout_solver_tests COMMAND test_layout_solver)

# The runtime-title surface suite (v0.10, ADR-0068).
add_executable(test_window_title tests/test_window_title.c)
target_link_libraries(test_window_title planex_lib)
add_test(NAME window_title_tests COMMAND test_window_title)

# The touch surface suite (v0.10, ADR-0069).
add_executable(test_touch tests/test_touch.c)
target_link_libraries(test_touch planex_lib)
add_test(NAME touch_tests COMMAND test_touch)

# The text-shaping surface suite (v0.10, ADR-0070). Requires the
# optional HarfBuzz/FriBidi the planex_lib build found (present on
# the CI runners); a bare environment degrades the legs accordingly.
# HarfBuzz/FriBidi detection: pkg-config first (single source with the
# Makefile track; CMake 4.x dropped several built-in Find modules and
# harfbuzz/fribidi ship no CMake config files), find_package fallback.
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(HB QUIET IMPORTED_TARGET harfbuzz)
    pkg_check_modules(FRIBIDI QUIET IMPORTED_TARGET fribidi)
endif()
if(NOT HB_FOUND)
    # vcpkg ships a CONFIG package whose imported target is
    # harfbuzz::harfbuzz; the Find-module variable form
    # (${harfbuzz_LIBRARIES}) is empty for CONFIG packages and the
    # link would dangle — link the imported target directly.
    find_package(harfbuzz QUIET CONFIG)
    if(NOT HB_FOUND AND harfbuzz_FOUND)
        set(HB_FOUND TRUE)
        set(HB_TARGET harfbuzz::harfbuzz)
    endif()
endif()
if(NOT FRIBIDI_FOUND)
    find_package(FriBidi QUIET CONFIG)
    if(NOT FRIBIDI_FOUND AND FriBidi_FOUND)
        set(FRIBIDI_FOUND TRUE)
        set(FRIBIDI_TARGET FriBidi::FriBidi)
    endif()
endif()
if(HB_FOUND)
    target_compile_definitions(planex_lib PRIVATE PLANEX_HAVE_HB=1)
    if(TARGET PkgConfig::HB)
        target_link_libraries(planex_lib PRIVATE PkgConfig::HB)
    elseif(DEFINED HB_TARGET AND TARGET ${HB_TARGET})
        target_link_libraries(planex_lib PRIVATE ${HB_TARGET})
    else()
        target_include_directories(planex_lib PRIVATE ${harfbuzz_INCLUDE_DIRS})
        target_link_libraries(planex_lib PRIVATE ${harfbuzz_LIBRARIES})
    endif()
endif()
if(FRIBIDI_FOUND)
    target_compile_definitions(planex_lib PRIVATE PLANEX_HAVE_FRIBIDI=1)
    if(TARGET PkgConfig::FRIBIDI)
        target_link_libraries(planex_lib PRIVATE PkgConfig::FRIBIDI)
    elseif(DEFINED FRIBIDI_TARGET AND TARGET ${FRIBIDI_TARGET})
        target_link_libraries(planex_lib PRIVATE ${FRIBIDI_TARGET})
    else()
        target_include_directories(planex_lib PRIVATE ${FriBidi_INCLUDE_DIRS})
        target_link_libraries(planex_lib PRIVATE ${FriBidi_LIBRARIES})
    endif()
endif()
# ---- The text-family suites (v0.10.x): gates keyed on what the
# TESTS need, not on what happens to coexist on the runner.
#   - wrap/hit/edit-visual/shaping (ADR-0072/0073/0074/0070): a REAL
#     TTF face — Freetype_FOUND. fontconfig was wrong (it is the
#     name-resolution layer; the tests fall back DejaVu->Noto, so
#     they need the rasterizer, not the name service — and Windows
#     has Freetype but never fontconfig, which starved its 5 targets).
#   - test_text_hit_shaped (ADR-0075): + the full HB rung (its HS4
#     divergence leg fails by design on the degraded codepoint rung).
if(Freetype_FOUND)
    add_executable(test_text_shaping tests/test_text_shaping.c)
    target_link_libraries(test_text_shaping planex_lib)
    add_test(NAME text_shaping_tests COMMAND test_text_shaping)
    add_executable(test_text_wrap tests/test_text_wrap.c)
    target_link_libraries(test_text_wrap planex_lib)
    add_test(NAME text_wrap_tests COMMAND test_text_wrap)
    add_executable(test_text_hit tests/test_text_hit.c)
    target_link_libraries(test_text_hit planex_lib)
    add_test(NAME text_hit_tests COMMAND test_text_hit)
    add_executable(test_edit_visual tests/test_edit_visual.c)
    target_link_libraries(test_edit_visual planex_lib)
    add_test(NAME edit_visual_tests COMMAND test_edit_visual)
    # Unconditional within Freetype (7da337e's lesson): the TARGET
    # must exist wherever the suite can run — the precheck walks the
    # full MANIFEST and Windows (the degraded rung) was left without
    # the binary. HS4 skips itself there; the rest of the legs
    # (HS1/2/3/5/6/7) assert the degrade contract, which IS the
    # honest thing to test on that rung.
    add_executable(test_text_hit_shaped tests/test_text_hit_shaped.c)
    target_link_libraries(test_text_hit_shaped planex_lib)
    add_test(NAME text_hit_shaped_tests COMMAND test_text_hit_shaped)

# v9 (ADR-0097): the Acta law battery — 53 laws, one per kernel claim.
add_executable(test_acta tests/test_acta.c)
target_link_libraries(test_acta planex_lib)
add_test(NAME acta_law_tests COMMAND test_acta)
endif()

# v3 prototype test suite — validates that the 4 new essence
# categories (Interpretant, Perlocution, Breakdown, 3-place Relation)
# are expressible in Planex's C17 zero-dependency API surface, and
# that the v3 prototype does not break v0.4's existing API.
# Per essence-derivation-v3.md Part V and ADR-0009 (Proposed).
add_executable(test_meaning_extensions tests/test_meaning_extensions.c)
target_link_libraries(test_meaning_extensions planex_lib)
add_test(NAME meaning_extensions_tests COMMAND test_meaning_extensions)

# RETIRED (ADR-0057): the v4/ clean-room stratum and its
# orthogonality pressure test (test_v4_orthogonality) are deleted
# from the tree — 19/19 verdicts and the four ADR-0012 findings are
# preserved in the ADR corpus and in git history (the stratum's last
# commit: fe79822, 2026-08-31; zero activity since). The
# Interpretant/Perlocution/Breakdown essence claims it verified
# ship today through src/act/actor.c + src/meaning/breakdown.c (the v3 Path B
# forms) and the conversation-role mapping (ADR-0048).

# ============================================================
# The intent-flow vertical slice (ADR-0025) — Program I's
# falsification instrument. A parallel ontology tree in the v4/
# precedent's shape: its own namespace (ifl_), its own library
# (planex_slice_lib), NOT linked into planex_lib — except the
# CONTROL arm, which deliberately links the frozen shipping body
# (classic_arm -> planex_lib), because the frozen body IS the
# control (vol. 6 §6.3).
#
# The E2 harness is a SELF-JUDGING test: the registered memory
# boundaries (residency <= 3x at n=2000, R^2 >= 0.99, incremental
# within +/-15%) re-verify on every clean checkout (vol. 6 §2.4's
# recomputation rule).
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

add_executable(classic_arm instruments/intentflow/baseline/app/classic_arm.c)
target_link_libraries(classic_arm planex_lib)
target_include_directories(classic_arm PRIVATE instruments/intentflow/baseline/app instruments/intentflow/baseline/include)

add_executable(e2_engineering_leg instruments/intentflow/baseline/app/e2_engineering_leg.c)
target_link_libraries(e2_engineering_leg planex_slice_lib)
target_include_directories(e2_engineering_leg PRIVATE instruments/intentflow/baseline/app)

add_executable(test_slice_calibration instruments/intentflow/baseline/tests/test_slice_calibration.c)
target_link_libraries(test_slice_calibration planex_slice_lib)
add_test(NAME slice_calibration COMMAND test_slice_calibration)

add_executable(test_slice_property instruments/intentflow/baseline/tests/test_slice_property.c)
target_link_libraries(test_slice_property planex_slice_lib)
add_test(NAME slice_property COMMAND test_slice_property)

# The arms and the self-judging E2 leg are tests too (C9's
# comparison surface; C8's boundaries).
add_test(NAME slice_app_scenario COMMAND slice_app)
add_test(NAME classic_arm_control COMMAND classic_arm)
add_test(NAME e2_engineering_leg COMMAND e2_engineering_leg)

# ============================================================
# The v5 derivation tree (ADR-0026 + ADR-0027) — the full
# rewrite, stages R1 and R2, as a PARALLEL tree in the v4/
# precedent's shape. R1: the ifl core PROMOTED to library grade
# (if5_*), the global cut algebra (discharging ADR-0025's
# registered Phase-4-scale known issue) and the S15/S17/S24
# seats. R2 (ADR-0027): the mechanism layer — the seven shipping
# abstractions re-derived as projections, queries, and judgments
# (estimate/cause/judgment/projection/process/route), plus the
# two Known-issue discharges (containment as content, the
# per-source knowledge cut). The DIFFERENTIAL links both cores:
# v5 must stay observationally equivalent to the frozen slice on
# the registered surface — the rewrite may extend, never alter.
# Like planex_v4_lib and planex_slice_lib, planex_v5_lib is
# NEVER linked into planex_lib: the shipping API stays frozen as
# the E-series control arm (vol. 6 6.3), and v5 is a derivation,
# not a shipping direction, until the promotion gate opens.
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

add_executable(test_v5_calibration instruments/intentflow/derivation/tests/test_v5_calibration.c)
target_link_libraries(test_v5_calibration planex_v5_lib)
add_test(NAME v5_calibration COMMAND test_v5_calibration)

add_executable(test_v5_property instruments/intentflow/derivation/tests/test_v5_property.c)
target_link_libraries(test_v5_property planex_v5_lib)
add_test(NAME v5_property COMMAND test_v5_property)

add_executable(test_v5_cut instruments/intentflow/derivation/tests/test_v5_cut.c)
target_link_libraries(test_v5_cut planex_v5_lib)
add_test(NAME v5_cut COMMAND test_v5_cut)

add_executable(test_v5_seats instruments/intentflow/derivation/tests/test_v5_seats.c)
target_link_libraries(test_v5_seats planex_v5_lib)
add_test(NAME v5_seats COMMAND test_v5_seats)

# The master gate: BOTH cores in one binary. The frozen slice is
# the reference arm; scenario.h (TRIP-17) drives them in lockstep.
add_executable(test_v5_differential instruments/intentflow/derivation/tests/test_v5_differential.c)
target_link_libraries(test_v5_differential planex_v5_lib planex_slice_lib)
target_include_directories(test_v5_differential PRIVATE
    instruments/intentflow/derivation/src instruments/intentflow/baseline/src instruments/intentflow/baseline/app)
add_test(NAME v5_differential COMMAND test_v5_differential)

# The R2 mechanism suites (ADR-0027): M1-M7 (the seven mappings)
# and M8-M9 (the two Known-issue discharges).
add_executable(test_v5_mech instruments/intentflow/derivation/tests/test_v5_mech.c)
target_link_libraries(test_v5_mech planex_v5_lib)
add_test(NAME v5_mech COMMAND test_v5_mech)

add_executable(test_v5_structure instruments/intentflow/derivation/tests/test_v5_structure.c)
target_link_libraries(test_v5_structure planex_v5_lib)
add_test(NAME v5_structure COMMAND test_v5_structure)

# The R3 snapshot suite (ADR-0028): F6-F9 — the named-address
# round trip, the fidelity of a save/load, the format's
# canonicity, and the exactness of the one-pass rebuild.
add_executable(test_v5_snapshot instruments/intentflow/derivation/tests/test_v5_snapshot.c)
target_link_libraries(test_v5_snapshot planex_v5_lib)
add_test(NAME v5_snapshot COMMAND test_v5_snapshot)

# The R3 presentation client (ADR-0028): the if5c library —
# framebuffer, font, layout, hit, ease, annotate. Like
# planex_v5_lib it never links into planex_lib: the client is a
# CLIENT of the core, and the dependency-direction ban
# (scripts/check_slice_rebound.sh) is the static half of that
# sentence while this is the build half.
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

add_executable(test_v5c_render instruments/intentflow/derivation/client/tests/test_v5c_render.c)
target_link_libraries(test_v5c_render planex_v5c_lib)
add_test(NAME v5c_render COMMAND test_v5c_render)

add_executable(test_v5c_hit instruments/intentflow/derivation/client/tests/test_v5c_hit.c)
target_link_libraries(test_v5c_hit planex_v5c_lib)
add_test(NAME v5c_hit COMMAND test_v5c_hit)

add_executable(test_v5c_persist instruments/intentflow/derivation/client/tests/test_v5c_persist.c)
target_link_libraries(test_v5c_persist planex_v5c_lib)
add_test(NAME v5c_persist COMMAND test_v5c_persist)

# The calculator demo (an APPLICATION: it may submit; the client
# modules it links may not). The golden check runs it against the
# committed goldens (F2's public form).
add_executable(if5c_calc instruments/intentflow/derivation/client/apps/if5c_calc.c)
target_link_libraries(if5c_calc planex_v5c_lib)
add_test(NAME if5c_calc_golden COMMAND if5c_calc
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
add_test(NAME if5c_calc_golden_cmp COMMAND
    ${CMAKE_COMMAND} -E compare_files
    ${CMAKE_CURRENT_BINARY_DIR}/if5c_calc_session.bmp
    ${CMAKE_CURRENT_SOURCE_DIR}/instruments/intentflow/derivation/client/tests/golden/if5c_calc.golden)

# ============================================================
# Install (v0.10, ADR-0065 — the packaging surface, audit gap A5)
# cmake --install build --prefix <prefix> installs headers, the
# static lib, and the generated planex.pc. Layout matches the make
# track exactly: include/planex/*.h, lib/libplanex.a,
# lib/pkgconfig/planex.pc.
# ============================================================
install(TARGETS planex_lib ARCHIVE DESTINATION lib)
install(DIRECTORY include/planex/ DESTINATION include/planex)
configure_file(misc/planex.pc.in planex.pc @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/planex.pc DESTINATION lib/pkgconfig)

# ============================================================
# v0.10.1 (ADR-0080): the CMake config-file mode — ADR-0065's
# registered successor. Consumers do find_package(planex) instead of
# pkgconfig/raw headers. Exports: planexConfig.cmake + the version
# file, plus the target export planex::planex (the namespaced alias;
# plain planex_lib stays for in-tree users).
# ============================================================
set_target_properties(planex_lib PROPERTIES OUTPUT_NAME planex)
# ^ the make track installs lib/libplanex.a; the CMake track was
# lib/libplanex_lib.a (the target name) — the lockstep layout contract
# (ADR-0065: both tracks byte-for-byte modulo mtime) broke. Fixed.
install(TARGETS planex_lib
        EXPORT planexTargets
        ARCHIVE DESTINATION lib)
install(EXPORT planexTargets
        NAMESPACE planex::
        DESTINATION lib/cmake/planex)
add_library(planex::planex ALIAS planex_lib)      # short form, in-tree
add_library(planex::planex_lib ALIAS planex_lib)  # matches the export name
include(CMakePackageConfigHelpers)
write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/planexConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion)
# Written directly (not configure_file'd): ${CMAKE_CURRENT_LIST_DIR} must
# survive verbatim — @ONLY would expand it HERE into a source-dir path
# (the bug this note replaces). The consumer's CMake expands it at
# find_package(planex) time against ITS install prefix.
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/planexConfig.cmake
"include(CMakeFindDependencyMacro)
# planexConfig - consumers find_package(planex) and link planex::planex_lib.
# The static lib's link interface carries its optional deps as
# \\$<LINK_ONLY:...> (CMake's static-PRIVATE propagation); the
# consumer's environment must provide those targets, so every
# optional dep is a find_dependency HERE (quiet: absent deps were
# absent at build time too and the lib degrades without them).
find_dependency(Freetype QUIET)
find_dependency(PkgConfig QUIET)
if(PkgConfig_FOUND)
  pkg_check_modules(HB QUIET IMPORTED_TARGET harfbuzz)
  pkg_check_modules(FRIBIDI QUIET IMPORTED_TARGET fribidi)
  pkg_check_modules(FONTCONFIG QUIET IMPORTED_TARGET fontconfig)
endif()
if(NOT TARGET planex::planex_lib)
  include(\"\${CMAKE_CURRENT_LIST_DIR}/planexTargets.cmake\")
endif()
")
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/planexConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/planexConfigVersion.cmake
    DESTINATION lib/cmake/planex)