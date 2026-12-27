# Planex Makefile — Stage 10 (multi-backend: X11 / Win32 / Cocoa / Headless + TTF)
#
# Backends are selected at compile time. The Makefile auto-detects
# the platform; you can override with: make BACKEND=headless

INC_DIR  = include
SRC_DIR  = src
TST_DIR  = tests
EX_DIR   = examples
BUILD    = build

# FreeType for TTF font support (Stage 10) — optional, gracefully
# degrades to built-in 8x16 bitmap font if not available.
# NOTE the := (immediate) probes: with recursive `=` the ifdef below
# sees the unexpanded "$(shell ...)" text (never empty) and the gate
# is ALWAYS true — the exact silent-failure class this repo's gate
# culture exists to catch; found via the CI no-pkg-config reproduction.
FREETYPE_CFLAGS := $(shell pkg-config --cflags freetype2 2>/dev/null)
FREETYPE_LIBS   := $(shell pkg-config --libs   freetype2 2>/dev/null)
ifneq ($(FREETYPE_LIBS),)
  CFLAGS  += -DPLANEX_HAVE_FREETYPE=1
endif

# Fontconfig for font discovery by name (Stage 13) — optional
FONTCONFIG_CFLAGS := $(shell pkg-config --cflags fontconfig 2>/dev/null)
FONTCONFIG_LIBS   := $(shell pkg-config --libs   fontconfig 2>/dev/null)
ifneq ($(FONTCONFIG_LIBS),)
  CFLAGS  += -DPLANEX_HAVE_FONTCONFIG=1
endif

CC      ?= cc
CFLAGS  ?= -std=c17 -Wall -Wextra -Wpedantic -g -O0
CFLAGS  += $(CFLAGS_EXTRA)
CFLAGS  += $(FREETYPE_CFLAGS) $(FONTCONFIG_CFLAGS)
LDFLAGS ?= -lm
LDFLAGS += $(FREETYPE_LIBS) $(FONTCONFIG_LIBS)
# v0.10 (ADR-0070): shaped-text optional libs — same LDFLAGS route as
# FreeType (the only link line the build consumes for optional deps).
LDFLAGS += $(shell pkg-config --libs harfbuzz 2>/dev/null)
LDFLAGS += $(shell pkg-config --libs fribidi 2>/dev/null)

# Core sources (no backend dependency)
# ADR-0056 Stage 4 (the retirement): the shipping kernel IS the tape
# kernel now. The nine retired files (relation/estimate/closure/
# perception/undo/feedback/interaction/hit/layout) live on in git
# history; their semantics ship as the surface port (planex_surface.c)
# on the band kernel (tape_kernel.c). The platform faces unchanged.
CORE_SRCS = $(SRC_DIR)/act/planex_surface.c $(SRC_DIR)/act/tape_kernel.c \
	    $(SRC_DIR)/present/feedback.c $(SRC_DIR)/act/interaction.c $(SRC_DIR)/present/layout.c \
	    $(SRC_DIR)/present/hit.c $(SRC_DIR)/present/perception.c $(SRC_DIR)/meaning/undo.c \
	    $(SRC_DIR)/meaning/estimate.c $(SRC_DIR)/meaning/closure.c $(SRC_DIR)/meaning/relation.c \
	    $(SRC_DIR)/present/fb.c $(SRC_DIR)/present/font.c $(SRC_DIR)/present/a11y.c \
	    $(SRC_DIR)/present/a11y_bridge_atspi.c \
	    $(SRC_DIR)/act/actor.c $(SRC_DIR)/meaning/breakdown.c \
	    $(SRC_DIR)/present/text_wrap.c \
	    $(SRC_DIR)/present/edit_visual.c \
	    $(SRC_DIR)/present/solver.c \
	    $(SRC_DIR)/acta/core.c $(SRC_DIR)/acta/behavior.c \
	    $(SRC_DIR)/acta/present.c $(SRC_DIR)/acta/protocol.c
CORE_OBJS = $(patsubst $(SRC_DIR)/%.c,$(BUILD)/%.o,$(CORE_SRCS))  # % spans slashes: src/act/x.c -> build/act/x.o (ADR-0094 plane dirs)

# ============================================================
# Optional: FreeType (CJK font rendering)
# ============================================================
FREETYPE_FLAGS := $(shell pkg-config --cflags freetype2 2>/dev/null)
FREETYPE_LIBS := $(shell pkg-config --libs freetype2 2>/dev/null)
ifneq ($(FREETYPE_LIBS),)
  CORE_SRCS += $(SRC_DIR)/present/font_ttf.c
  CFLAGS += $(FREETYPE_FLAGS) -DPLANEX_HAVE_FREETYPE=1
  LIBS += $(FREETYPE_LIBS)
endif
# ============================================================
# Optional: HarfBuzz + FriBidi (v0.10, ADR-0070 — shaped text:
# complex-script shaping + bidi reorder). The FreeType precedent:
# absent → px_fb_draw_text_shaped degrades to the codepoint path
# (rendering is never deferred, only simplified).
# ============================================================
HARFBUZZ_CFLAGS := $(shell pkg-config --cflags harfbuzz 2>/dev/null)
HARFBUZZ_LIBS   := $(shell pkg-config --libs   harfbuzz 2>/dev/null)
FRIBIDI_CFLAGS  := $(shell pkg-config --cflags fribidi 2>/dev/null)
FRIBIDI_LIBS    := $(shell pkg-config --libs   fribidi 2>/dev/null)
# font_shaping.c is ALWAYS compiled (v0.10.1): its no-FT/no-HB rungs
# are honest degrades (px_text_hit_shaped → the codepoint hit;
# px_shaped_cache_clear_all → no-op) and font_ttf.c calls
# px_shaped_cache_clear_all unconditionally — the "compile only with
# HB" gate left that reference dangling on FT-without-HB runners
# (CI's strict-warnings leg, ADR-0075 follow-up).
CORE_SRCS += $(SRC_DIR)/present/font_shaping.c
ifneq ($(HARFBUZZ_LIBS)$(FRIBIDI_LIBS),)
  CFLAGS += $(HARFBUZZ_CFLAGS) $(FRIBIDI_CFLAGS)
  ifneq ($(HARFBUZZ_LIBS),)
    CFLAGS += -DPLANEX_HAVE_HB=1
    LIBS += $(HARFBUZZ_LIBS)
  endif
  ifneq ($(FRIBIDI_LIBS),)
    CFLAGS += -DPLANEX_HAVE_FRIBIDI=1
    LIBS += $(FRIBIDI_LIBS)
  endif
endif

# ============================================================
# Backend auto-detection
# ============================================================

ifndef BACKEND
  ifeq ($(OS),Windows_NT)
    BACKEND = win32
  else
    UNAME_S := $(shell uname -s)
    ifeq ($(UNAME_S),Darwin)
      BACKEND = cocoa
    else
      BACKEND = x11
    endif
  endif
endif

# Backend sources and libs
ifeq ($(BACKEND),x11)
  BACKEND_SRCS = $(SRC_DIR)/present/x11.c $(SRC_DIR)/present/app.c
  BACKEND_OBJS = $(BUILD)/present/x11.o $(BUILD)/present/app.o
  BACKEND_LIBS = -lX11 -lXext
  BACKEND_DEFS = -DPLANEX_BACKEND_X11
else ifeq ($(BACKEND),win32)
  BACKEND_SRCS = $(SRC_DIR)/present/win32.c $(SRC_DIR)/present/app.c
  BACKEND_OBJS = $(BUILD)/present/win32.o $(BUILD)/present/app.o
  BACKEND_LIBS = -lgdi32 -luser32 -limm32
  BACKEND_DEFS = -DPLANEX_BACKEND_WIN32
  EXE_SUFFIX = .exe
else ifeq ($(BACKEND),cocoa)
  BACKEND_SRCS = $(SRC_DIR)/present/cocoa.c $(SRC_DIR)/present/app.c
  BACKEND_OBJS = $(BUILD)/present/cocoa.o $(BUILD)/present/app.o
  BACKEND_LIBS = -framework Cocoa -framework Foundation
  BACKEND_DEFS = -DPLANEX_BACKEND_COCOA
  # Note: cocoa.c must be compiled as Objective-C
  CC_OBJC = clang -x objective-c
else ifeq ($(BACKEND),headless)
  BACKEND_SRCS = $(SRC_DIR)/present/headless.c $(SRC_DIR)/present/app.c
  BACKEND_OBJS = $(BUILD)/present/headless.o $(BUILD)/present/app.o
  BACKEND_LIBS =
  BACKEND_DEFS = -DPLANEX_BACKEND_HEADLESS
else
  $(error Unknown BACKEND '$(BACKEND)'. Use: x11 / win32 / cocoa / headless)
endif

# Backend objects — ensure headless.o / x11.o / win32.o / cocoa.o comes before app.o
BACKEND_OBJS := $(patsubst $(SRC_DIR)/%.c,$(BUILD)/%.o,$(filter-out $(SRC_DIR)/present/app.c,$(BACKEND_SRCS))) $(BUILD)/present/app.o

# ============================================================
# Examples
# ============================================================

EXAMPLES_NO_X11 = counter_4abs multi_perception perception_smoke perception_phase2 \
	          undo_via_graph afford_hints_demo antipattern_estimate antipattern_closure antipattern_perception \
	          counter_denotative calculator_denotative editor_meaning hover_drag_interaction \
	          palette_afford designer_tools animation_demo async_demo confidence_demo \
	          integration_4abs semantic_drift_probe relation_three_place closure_perlocution \
	          perception_interpretant meaning_breakdown scroll_list resize_panel flex_grid knob acta_counter

# All X11 demos work on all backends (public API is identical)
EXAMPLES_WINDOWED = counter_perception_window counter_interactive hover_drag_4abs a11y_orca_demo dock_struts

ifeq ($(BACKEND),headless)
  EXAMPLES = $(EXAMPLES_NO_X11)
else
  EXAMPLES = $(EXAMPLES_NO_X11) $(EXAMPLES_WINDOWED)
endif

TEST_SRC       = $(TST_DIR)/test_core.c
TEST_BIN       = $(BUILD)/test_core
TEST_ORTHO     = $(BUILD)/test_orthogonality
TEST_ORTHO_SRC = $(TST_DIR)/test_orthogonality.c
TEST_FEEDBACK  = $(BUILD)/test_feedback
TEST_FEEDBACK_SRC = $(TST_DIR)/test_feedback.c
TEST_LEAK      = $(BUILD)/test_leak_retirement
TEST_LEAK_SRC   = $(TST_DIR)/test_leak_retirement.c
TEST_INTERACT    = $(BUILD)/test_interaction_process
TEST_INTERACT_SRC   = $(TST_DIR)/test_interaction_process.c
TEST_COMPILE     = $(BUILD)/test_intent_compilation
TEST_COMPILE_SRC   = $(TST_DIR)/test_intent_compilation.c
TEST_KEYBOARD    = $(BUILD)/test_keyboard_channel
TEST_KEYBOARD_SRC   = $(TST_DIR)/test_keyboard_channel.c
TEST_MEANING     = $(BUILD)/test_meaning_extensions
TEST_MEANING_SRC = $(TST_DIR)/test_meaning_extensions.c
TEST_REDO      = $(BUILD)/test_redo
TEST_REDO_SRC  = $(TST_DIR)/test_redo.c
TEST_HINTS     = $(BUILD)/test_afford_hints
TEST_HINTS_SRC = $(TST_DIR)/test_afford_hints.c
TEST_WHEEL     = $(BUILD)/test_wheel
TEST_WHEEL_SRC = $(TST_DIR)/test_wheel.c
TEST_FORMS     = $(BUILD)/test_forms_scan
TEST_FORMS_SRC = $(TST_DIR)/test_forms_scan.c
TEST_LENS      = $(BUILD)/test_lens
TEST_LENS_SRC  = $(TST_DIR)/test_lens.c
TEST_COMP      = $(BUILD)/test_completeness
TEST_COMP_SRC = $(TST_DIR)/test_completeness.c
TEST_CLIP      = $(BUILD)/test_clipboard
TEST_CLIP_SRC  = $(TST_DIR)/test_clipboard.c
TEST_PRIM      = $(BUILD)/test_primary      # v0.10.1 (ADR-0076)
TEST_PRIM_SRC  = $(TST_DIR)/test_primary.c
TEST_SHCACHE   = $(BUILD)/test_shape_cache   # v0.10.1 (ADR-0077)
TEST_SHCACHE_SRC = $(TST_DIR)/test_shape_cache.c
TEST_HITCACHE  = $(BUILD)/test_hit_cache    # v0.10.1 (ADR-0078)
TEST_HITCACHE_SRC = $(TST_DIR)/test_hit_cache.c
TEST_PREEDIT   = $(BUILD)/test_preedit      # v0.10.1 (ADR-0081)
TEST_PREEDIT_SRC = $(TST_DIR)/test_preedit.c
TEST_WMSTATE   = $(BUILD)/test_wm_state      # v0.10.1 (ADR-0082)
TEST_WMSTATE_SRC = $(TST_DIR)/test_wm_state.c
TEST_SOLVER    = $(BUILD)/test_solver       # v0.10.2 (ADR-0083)
TEST_SOLVER_SRC = $(TST_DIR)/test_solver.c
TEST_LYSLV     = $(BUILD)/test_layout_solver
TEST_LYSLV_SRC = $(TST_DIR)/test_layout_solver.c
TEST_TITLE     = $(BUILD)/test_window_title
TEST_TITLE_SRC = $(TST_DIR)/test_window_title.c
TEST_TOUCH     = $(BUILD)/test_touch
TEST_TOUCH_SRC = $(TST_DIR)/test_touch.c
TEST_SHAPE     = $(BUILD)/test_text_shaping
TEST_SHAPE_SRC = $(TST_DIR)/test_text_shaping.c
TEST_WRAP      = $(BUILD)/test_text_wrap
TEST_WRAP_SRC  = $(TST_DIR)/test_text_wrap.c
TEST_HIT       = $(BUILD)/test_text_hit
TEST_HIT_SRC   = $(TST_DIR)/test_text_hit.c
TEST_EDIT      = $(BUILD)/test_edit_visual
TEST_EDIT_SRC  = $(TST_DIR)/test_edit_visual.c
TEST_HITS      = $(BUILD)/test_text_hit_shaped
TEST_HITS_SRC  = $(TST_DIR)/test_text_hit_shaped.c
TEST_ACTA      = $(BUILD)/test_acta
TEST_ACTA_SRC  = $(TST_DIR)/test_acta.c

# Fuzz harness (ADR-0090, the nightly campaign's first surface).
# NOT in tests/MANIFEST by design: the manifest is the per-push
# assertion battery; the fuzz campaign is a nightly bounded walk.
# Dual-driver: FUZZ_LIBFUZZER builds the libFuzzer entry (clang,
# CI); default builds the standalone bounded main (gcc, local).
FUZZ_EV        = $(BUILD)/fuzz_edit_visual
FUZZ_EV_SRC    = $(TST_DIR)/fuzz_edit_visual.c

.PHONY: all clean test test_core test_orthogonality perception_smoke perception_phase2 undo_via_graph antipattern_estimate antipattern_closure antipattern_perception test_ortho test_feedback test_leak_retirement test_interaction_process test_intent_compilation test_keyboard_channel test_meaning_extensions test_redo test_afford_hints test_wheel test_forms_scan test_lens test_clipboard test_primary test_shape_cache test_hit_cache test_preedit test_wm_state test_solver test_layout_solver test_window_title test_touch test_text_shaping test_text_wrap test_text_hit test_edit_visual test_text_hit_shaped check-completeness check-compression check-examples check-essence check-deprecation check-plane-deps check-build-sync check-docs examples backends-info lib install uninstall fuzz-edit-visual test_acta

all: examples test

# ============================================================
# Library + install (v0.10, ADR-0065 — the packaging surface,
# audit gap A5): make lib builds libplanex.a; make install puts
# headers + the static lib + planex.pc under PREFIX (default
# /usr/local). Freedesktop/pkg-config convention.
# ============================================================
PLANEX_VERSION_PKG = $(shell sed -n 's/^#define PLANEX_VERSION "\(.*\)"$$/\1/p' $(INC_DIR)/planex/planex.h)
PREFIX  ?= /usr/local
LIB_DIR  = $(PREFIX)/lib
INC_INSTALL_DIR = $(PREFIX)/include
PC_DIR    = $(PREFIX)/lib/pkgconfig

lib: $(BUILD)/libplanex.a

$(BUILD)/libplanex.a: $(CORE_OBJS) $(BACKEND_OBJS) | $(BUILD)
	$(AR) rcs $@ $(CORE_OBJS) $(BACKEND_OBJS)

install: $(BUILD)/libplanex.a
	install -d $(INC_INSTALL_DIR)/planex $(LIB_DIR) $(PC_DIR)
	install -m 644 $(INC_DIR)/planex/*.h $(INC_INSTALL_DIR)/planex/
	install -m 644 $(BUILD)/libplanex.a $(LIB_DIR)/libplanex.a
	@sed -e 's|@VERSION@|$(PLANEX_VERSION_PKG)|g' \
	     misc/planex.pc.in > $(PC_DIR)/planex.pc
	@echo "installed: headers -> $(INC_INSTALL_DIR)/planex/, lib -> $(LIB_DIR)/libplanex.a, pkg-config -> $(PC_DIR)/planex.pc"
	@echo "verify:    pkg-config --cflags --libs planex"

uninstall:
	rm -f $(LIB_DIR)/libplanex.a $(PC_DIR)/planex.pc
	rm -rf $(INC_INSTALL_DIR)/planex

$(BUILD) $(BUILD)/act $(BUILD)/meaning $(BUILD)/present:
	mkdir -p $(BUILD) $(BUILD)/act $(BUILD)/meaning $(BUILD)/present $(BUILD)/acta

# Compile core sources
# The @mkdir -p ($(@D)) is the cmake-then-make lesson (CI #410's
# window-render smoke): when cmake created a flat build/ first, the
# $(BUILD) directory rule was already up-to-date and never created
# build/act|meaning|present — the compiler then died on the missing
# output directory. Creating the output dir per-target makes the
# make track independent of who created build/.
$(BUILD)/%.o: $(SRC_DIR)/%.c | $(BUILD)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(BACKEND_DEFS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present -I$(SRC_DIR) -c $< -o $@

# Special rule for cocoa.c (Objective-C)
$(BUILD)/present/cocoa.o: $(SRC_DIR)/present/cocoa.c | $(BUILD)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(BACKEND_DEFS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present -I$(SRC_DIR) -x objective-c -c $< -o $@

# ============================================================
# Examples
# ============================================================

examples: $(addprefix $(BUILD)/,$(EXAMPLES))

# Windowed examples (need backend) — explicit per-target rule
# (GNU Make's stem-selection picks generic % over %_x11)
define WINDOWED_EXAMPLE_RULE
$(BUILD)/$(1): $(EX_DIR)/$(1).c $(CORE_OBJS) $(BACKEND_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) $(BACKEND_DEFS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $$< $(CORE_OBJS) $(BACKEND_OBJS) -o $$@$(EXE_SUFFIX) $(LDFLAGS) $(BACKEND_LIBS)
endef

$(foreach example,$(EXAMPLES_WINDOWED),$(eval $(call WINDOWED_EXAMPLE_RULE,$(example))))

# Generic rule for non-windowed examples (stdout / BMP only)
$(BUILD)/%: $(EX_DIR)/%.c $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $< $(CORE_OBJS) -o $@$(EXE_SUFFIX) $(LDFLAGS)

# ============================================================
# Tests
# ============================================================

test: $(TEST_BIN)
	./$(TEST_BIN)

# ============================================================
# MANIFEST-name aliases (ADR-0091 fix-up): tests/MANIFEST is the
# ONE list both CI jobs generate from, but 8 of its names had no
# same-named make rule — test_core is `make test`, test_orthogonality
# is `make test_ortho`, and the six stdout-demo suites build through
# the generic build/% rule but had no run target. `make <manifest-
# name>` now works for every line of the manifest, so the CI
# make-track gate (and a developer copying a suite name out of a
# failure log) can never hit "No rule to make target".
# ============================================================
test_core: test
	@true

test_orthogonality: test_ortho
	@true

# The six stdout-demo suites: built by the generic build/% rule;
# each alias builds AND runs, exiting on the demo's own rc (the
# .expected drift check stays with check-examples — these aliases
# are the run gate, that one is the output gate).
define DEMO_SUITE_ALIAS
$(1): $(BUILD)/$(1)
	./$(BUILD)/$(1)
endef
$(foreach s,perception_smoke perception_phase2 undo_via_graph antipattern_estimate antipattern_closure antipattern_perception,\
  $(eval $(call DEMO_SUITE_ALIAS,$(s))))

# The core suite links the backend objects too: ADR-0050's const-view
# battery exercises the six window queries, and those are per-backend
# (headless.o under the CI battery - no display needed).
$(TEST_BIN): $(TEST_SRC) $(CORE_OBJS) $(BACKEND_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_SRC) $(CORE_OBJS) $(BACKEND_OBJS) -o $@ $(LDFLAGS) $(BACKEND_LIBS)

test_ortho: $(TEST_ORTHO)
	./$(TEST_ORTHO)

$(TEST_ORTHO): $(TEST_ORTHO_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_ORTHO_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

test_feedback: $(TEST_FEEDBACK)
	./$(TEST_FEEDBACK)

$(TEST_FEEDBACK): $(TEST_FEEDBACK_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_FEEDBACK_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

test_leak_retirement: $(TEST_LEAK)
	./$(TEST_LEAK)

$(TEST_LEAK): $(TEST_LEAK_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_LEAK_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

test_interaction_process: $(TEST_INTERACT)
	./$(TEST_INTERACT)

$(TEST_INTERACT): $(TEST_INTERACT_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_INTERACT_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

test_intent_compilation: $(TEST_COMPILE)
	./$(TEST_COMPILE)

$(TEST_COMPILE): $(TEST_COMPILE_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_COMPILE_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

test_keyboard_channel: $(TEST_KEYBOARD)
	./$(TEST_KEYBOARD)

$(TEST_KEYBOARD): $(TEST_KEYBOARD_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_KEYBOARD_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

# Meaning-extensions suite (was test_v3_prototype — CMake-only until
# ADR-0096; the make target lands with the CI re-admission so both tracks run it)
test_meaning_extensions: $(TEST_MEANING)
	./$(TEST_MEANING)

$(TEST_MEANING): $(TEST_MEANING_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_MEANING_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

test_redo: $(TEST_REDO)
	./$(TEST_REDO)

$(TEST_REDO): $(TEST_REDO_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_REDO_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

test_afford_hints: $(TEST_HINTS)
	./$(TEST_HINTS)

$(TEST_HINTS): $(TEST_HINTS_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_HINTS_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

test_wheel: $(TEST_WHEEL)
	./$(TEST_WHEEL)

$(TEST_WHEEL): $(TEST_WHEEL_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_WHEEL_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

test_forms_scan: $(TEST_FORMS)
	./$(TEST_FORMS)

$(TEST_FORMS): $(TEST_FORMS_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_FORMS_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

# The lens-laws suite (ADR-0045, the T-W4 landing — the web
# excavation's registered base/protocol-boundary arm): GetPut/
# PutGet as property tests over Perception (the get) and
# affordance-driven input (the putback) — the root battery's own
# property-test suite over the shipping denotation pipeline.
test_lens: $(TEST_LENS)
	./$(TEST_LENS)

$(TEST_LENS): $(TEST_LENS_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_LENS_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

# ============================================================
# Clipboard surface suite (v0.10, ADR-0064) — set/get round-trip,
# empty-clear, ownership handover, UTF-8, NULL guards. Runs on ANY
# backend (headless in CI: the in-process box; x11 under Xvfb and the
# real win32/cocoa binaries exercise the platform paths).
# Run: make test_clipboard
# ============================================================
test_clipboard: $(TEST_CLIP)
	./$(TEST_CLIP)

$(TEST_CLIP): $(TEST_CLIP_SRC) $(CORE_OBJS) $(BACKEND_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_CLIP_SRC) $(CORE_OBJS) $(BACKEND_OBJS) -o $@ $(LDFLAGS) $(BACKEND_LIBS)

# ============================================================
# PRIMARY-selection surface suite (v0.10.1, ADR-0076 — the successor
# ADR-0064 registered). Run: make test_primary
# ============================================================
test_primary: $(TEST_PRIM)
	./$(TEST_PRIM)

$(TEST_PRIM): $(TEST_PRIM_SRC) $(CORE_OBJS) $(BACKEND_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_PRIM_SRC) $(CORE_OBJS) $(BACKEND_OBJS) -o $@ $(LDFLAGS) $(BACKEND_LIBS)

# ============================================================
# Shape-cache surface suite (v0.10.1, ADR-0077 — ADR-0070's
# registered successor). Run: make test_shape_cache
# ============================================================
test_shape_cache: $(TEST_SHCACHE)
	./$(TEST_SHCACHE)

$(TEST_SHCACHE): $(TEST_SHCACHE_SRC) $(CORE_OBJS) $(BACKEND_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_SHCACHE_SRC) $(CORE_OBJS) $(BACKEND_OBJS) -o $@ $(LDFLAGS) $(BACKEND_LIBS)

# ============================================================
# Hit-cache surface suite (v0.10.1, ADR-0078 — ADR-0075's
# registered successor). Run: make test_hit_cache
# ============================================================
test_hit_cache: $(TEST_HITCACHE)
	./$(TEST_HITCACHE)

$(TEST_HITCACHE): $(TEST_HITCACHE_SRC) $(CORE_OBJS) $(BACKEND_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_HITCACHE_SRC) $(CORE_OBJS) $(BACKEND_OBJS) -o $@ $(LDFLAGS) $(BACKEND_LIBS)

# ============================================================
# IME-preedit surface suite (v0.10.1, ADR-0081 — ADR-0075's
# text-input-layer registration). Run: make test_preedit
# ============================================================
test_preedit: $(TEST_PREEDIT)
	./$(TEST_PREEDIT)

$(TEST_PREEDIT): $(TEST_PREEDIT_SRC) $(CORE_OBJS) $(BACKEND_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_PREEDIT_SRC) $(CORE_OBJS) $(BACKEND_OBJS) -o $@ $(LDFLAGS) $(BACKEND_LIBS)

# ============================================================
# WM-state surface suite (v0.10.1, ADR-0082). Run: make test_wm_state
# ============================================================
test_wm_state: $(TEST_WMSTATE)
	./$(TEST_WMSTATE)

$(TEST_WMSTATE): $(TEST_WMSTATE_SRC) $(CORE_OBJS) $(BACKEND_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_WMSTATE_SRC) $(CORE_OBJS) $(BACKEND_OBJS) -o $@ $(LDFLAGS) $(BACKEND_LIBS)

# ============================================================
# Constraint-solver suite (v0.10.2, ADR-0083). Run: make test_solver
# ============================================================
test_solver: $(TEST_SOLVER)
	./$(TEST_SOLVER)

$(TEST_SOLVER): $(TEST_SOLVER_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_SOLVER_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

# ============================================================
# Layout solver surface suite (v0.10, ADR-0067) — the C6 leg's
# S1-S5 contract asserted against the PUBLIC px_layout_solve:
# converge-within-budget, hard-tier violation reporting, budget-dial
# degradation (S5), determinism (S3), nest arm, guards.
# Run: make test_layout_solver
# ============================================================
test_layout_solver: $(TEST_LYSLV)
	./$(TEST_LYSLV)

$(TEST_LYSLV): $(TEST_LYSLV_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_LYSLV_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

# ============================================================
# Runtime-title surface suite (v0.10, ADR-0068 — the gap ADR-0066
# registered, closed): round-trip, UTF-8, zero-copy read contract,
# guards, long-title allocation. Runs on ANY backend (headless in CI;
# x11 under Xvfb exercises the dual-card platform path).
# Run: make test_window_title
# ============================================================
test_window_title: $(TEST_TITLE)
	./$(TEST_TITLE)

$(TEST_TITLE): $(TEST_TITLE_SRC) $(CORE_OBJS) $(BACKEND_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_TITLE_SRC) $(CORE_OBJS) $(BACKEND_OBJS) -o $@ $(LDFLAGS) $(BACKEND_LIBS)

# ============================================================
# Touch surface suite (v0.10, ADR-0069): the three event classes
# via the headless script verbs (B/N/E), id-0 rejection, the
# default-center END fallback, CLOSE tail. X11's XI2 leg is the
# dlopen-degradation probe (no XI2 → clean windows, no crash).
# Run: make test_touch
# ============================================================
test_touch: $(TEST_TOUCH)
	./$(TEST_TOUCH)

$(TEST_TOUCH): $(TEST_TOUCH_SRC) $(CORE_OBJS) $(BACKEND_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_TOUCH_SRC) $(CORE_OBJS) $(BACKEND_OBJS) -o $@ $(LDFLAGS) $(BACKEND_LIBS)

# ============================================================
# Text-shaping surface suite (v0.10, ADR-0070): shaped vs
# codepoint path width contracts (latin/cjk equality, arabic + bidi
# completion, default-font verbatim routing, guards). Runs on the
# dependency set the build found (full here; degraded elsewhere —
# the degrade contract is itself a leg).
# Run: make test_text_shaping
# ============================================================
test_text_shaping: $(TEST_SHAPE)
	./$(TEST_SHAPE)

$(TEST_SHAPE): $(TEST_SHAPE_SRC) $(CORE_OBJS) $(BACKEND_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_SHAPE_SRC) $(CORE_OBJS) $(BACKEND_OBJS) -o $@ $(LDFLAGS) $(BACKEND_LIBS)

# ============================================================
# Line-breaking surface suite (v0.10, ADR-0072): measure==draw
# single-source, bounded widths, span re-width identity (the leg
# that caught the rewalk bug), hard breaks, CJK ID packing,
# trailing-space strip, overlong progress, count-mode parity,
# composite draw, guards.
# Run: make test_text_wrap
# ============================================================
test_text_wrap: $(TEST_WRAP)
	./$(TEST_WRAP)

$(TEST_WRAP): $(TEST_WRAP_SRC) $(CORE_OBJS) $(BACKEND_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_WRAP_SRC) $(CORE_OBJS) $(BACKEND_OBJS) -o $@ $(LDFLAGS) $(BACKEND_LIBS)

# ============================================================
# Hit-test surface suite (v0.10, ADR-0073): boundary-to-next rule,
# monotonicity, past-the-end, CJK sequence-start safety, wrap+hit
# round-trip, guards. The off-by-one the H6 leg caught is the
# suite's own falsifier record.
# Run: make test_text_hit
# ============================================================
test_text_hit: $(TEST_HIT)
	./$(TEST_HIT)

$(TEST_HIT): $(TEST_HIT_SRC) $(CORE_OBJS) $(BACKEND_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_HIT_SRC) $(CORE_OBJS) $(BACKEND_OBJS) -o $@ $(LDFLAGS) $(BACKEND_LIBS)

# ============================================================
# Edit-visual surface suite (v0.10, ADR-0074): prefix-width
# monotonicity + single-source, caret x placement, visible pixels,
# selection run geometry, alpha blend (not opaque fill), swap
# normalization, hit→caret closed loop, guards.
# Run: make test_edit_visual
# ============================================================
test_edit_visual: $(TEST_EDIT)
	./$(TEST_EDIT)

$(TEST_EDIT): $(TEST_EDIT_SRC) $(CORE_OBJS) $(BACKEND_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_EDIT_SRC) $(CORE_OBJS) $(BACKEND_OBJS) -o $@ $(LDFLAGS) $(BACKEND_LIBS)

# ============================================================
# Fuzz targets (ADR-0090). The standalone driver: sanitizer-fed,
# bounded iterations, deterministic seed — the local leg of the
# campaign. Run: make fuzz-edit-visual [SEED=0x...] [ITERS=50000]
# ============================================================
fuzz-edit-visual: $(FUZZ_EV)
	./$(FUZZ_EV) $(if $(SEED),$(SEED),0x50616E65) $(if $(ITERS),$(ITERS),20000)

$(FUZZ_EV): $(FUZZ_EV_SRC) $(CORE_OBJS) $(BACKEND_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -fsanitize=address,undefined -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(FUZZ_EV_SRC) $(CORE_OBJS) $(BACKEND_OBJS) -o $@ $(LDFLAGS) $(BACKEND_LIBS)

# ============================================================
# Shaped hit-test suite (v0.10, ADR-0075): LTR parity with the
# codepoint hit, closed loop, RTL byte-safety (sequence starts),
# genuine divergence from the codepoint walk on bidi text (the
# not-a-no-op falsifier), mixed-paragraph safety, degradation
# parity on the default font.
# Run: make test_text_hit_shaped
# ============================================================
test_text_hit_shaped: $(TEST_HITS)
	./$(TEST_HITS)

$(TEST_HITS): $(TEST_HITS_SRC) $(CORE_OBJS) $(BACKEND_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_HITS_SRC) $(CORE_OBJS) $(BACKEND_OBJS) -o $@ $(LDFLAGS) $(BACKEND_LIBS)

# ============================================================
# test_acta — the Acta law battery (ADR-0097): 53 laws, one per
# kernel claim; prints ALL LAWS VERIFIED on green.
# Run: make test_acta
# ============================================================
test_acta: $(TEST_ACTA)
	./$(TEST_ACTA)

$(TEST_ACTA): $(TEST_ACTA_SRC) $(CORE_OBJS) $(BACKEND_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_ACTA_SRC) $(CORE_OBJS) $(BACKEND_OBJS) -o $@ $(LDFLAGS) $(BACKEND_LIBS)

# ============================================================
# Completeness check — closed-corpus falsifiability test
# Verifies the 68-pattern UI Pattern Corpus
# (docs/reference/ui-pattern-corpus.md) is consistent with the
# implementation examples, limitations, and non-goals.
# Run: make check-completeness
# ============================================================

check-completeness: $(TEST_COMP)
	./$(TEST_COMP)

$(TEST_COMP): $(TEST_COMP_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(TEST_COMP_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

# ============================================================
# Backend info
# ============================================================

backends-info:
	@echo "Available backends: x11, win32, cocoa, headless"
	@echo "Current backend: $(BACKEND)"
	@echo "Backend libs: $(BACKEND_LIBS)"
	@echo "Backend defs: $(BACKEND_DEFS)"

# ============================================================
# Convenience targets (X11 variants)
# ============================================================
# Every run-* target must have an examples/<name>.c — enforced by
# scripts/check_build_sync.sh (Gate 13). The 17 targets naming demos
# deleted in the v0.3 refactor (todo, slider, radio, dropdown, tabs,
# checkbox, form, wizard, modal, slider_fb, slider/radio/dropdown/
# checkbox/form_x11, perf_x11, resize_x11) were removed when that
# gate landed.

run-counter_4abs: $(BUILD)/counter_4abs ; ./$(BUILD)/counter_4abs
run-multi_perception: $(BUILD)/multi_perception ; ./$(BUILD)/multi_perception
run-counter_perception_window: $(BUILD)/counter_perception_window ; ./$(BUILD)/counter_perception_window

# ============================================================
# The E2 tearing leg (ADR-0035 promotion criterion (a) — the
# shipping coherence hazard, measured in a corpus-idiom app on
# the shipping engine). NOT a run-* convenience target: this is a
# measurement instrument (the E2 engineering leg convention —
# self-judging, CSV to the measurements directory, recomputable
# by scripts/analyze_e2_tearing.sh). Core objects only: the
# instrument exercises the estimate/perception/closure/loop
# surfaces, no backend.
# ============================================================

MEAS_DIR = instruments/intentflow/observations/e2-tearing-leg

measure-e2-tearing: $(MEAS_DIR)/e2_tearing_leg.c $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(MEAS_DIR)/e2_tearing_leg.c $(CORE_OBJS) -o $(BUILD)/e2_tearing_leg $(LDFLAGS)
	./$(BUILD)/e2_tearing_leg > $(MEAS_DIR)/e2_tearing.csv
	@echo "wrote $(MEAS_DIR)/e2_tearing.csv (recompute: scripts/analyze_e2_tearing.sh $(MEAS_DIR)/e2_tearing.csv)"

# ============================================================
# Compression metric - Planex Compression Metric (PCM) v0.1
# Implements docs/concepts/state/compression-metric.md.
# Two sub-metrics:
#   AEL = code_LOC / distinct_px_calls per example
#   LLE = abstraction_layer_LOC / application_layer_LOC aggregate
# Catastrophic thresholds: AEL > 25.0 (non-exempt) OR LLE < 0.3.
# WARN thresholds: AEL > 10.0 OR LLE < 1.0 (tracked, not CI-blocked).
# Run: make check-compression
# ============================================================

check-compression:
	./scripts/compression_metric.sh --check

# ============================================================
# Examples-as-regression-tests (Wave 4.3 from doc-organization.md)
# Each examples/X.c paired with examples/X.expected (seeded from
# current output). CI runs each example, diffs stdout+stderr against
# the expected file, fails on drift. Forces deliberate updates.
# Timestamps (t=<digits>) and addresses (0x<digits>) are normalized
# before diffing so non-deterministic output is comparable.
# Run: make check-examples
# ============================================================

check-examples: examples
	@for ex in $(EXAMPLES_NO_X11); do \
	    if [ -f examples/$$ex.expected ]; then \
	        ./build/$$ex > /tmp/_px_actual_$$ 2>&1; \
	        sed -E 's/t=[0-9]+/t=TS/g; s/0x[0-9a-fA-F]+/0xADDR/g' examples/$$ex.expected > /tmp/_px_exp_$$; \
	        sed -E 's/t=[0-9]+/t=TS/g; s/0x[0-9a-fA-F]+/0xADDR/g' /tmp/_px_actual_$$ > /tmp/_px_act_norm_$$; \
	        if diff -q /tmp/_px_exp_$$ /tmp/_px_act_norm_$$ > /dev/null; then \
	            echo "[PASS] $$ex"; \
	        else \
	            echo "[FAIL] $$ex: output drift detected"; \
	            echo "--- expected (first 20 lines, normalized) ---"; \
	            head -20 /tmp/_px_exp_$$; \
	            echo "--- actual (first 20 lines, normalized) ---"; \
	            head -20 /tmp/_px_act_norm_$$; \
	            rm -f /tmp/_px_actual_$$ /tmp/_px_exp_$$ /tmp/_px_act_norm_$$; \
	            exit 1; \
	        fi; \
	            rm -f /tmp/_px_actual_$$ /tmp/_px_exp_$$ /tmp/_px_act_norm_$$; \
	        else \
	        echo "[SKIP] $$ex: no .expected file"; \
	        fi; \
	done

# ============================================================
# ADR-0056 — the tape kernel's own law battery + bench, promoted
# from the dissolved v6/ stratum into the shipping test surface
# (the differential gates retired WITH the reference arm — the
# battery is the live instrument now; see ADR-0056's Context).
# ============================================================

TAPE_BATT_BIN  = $(BUILD)/tape_tests
TAPE_BATT_SRC  = $(TST_DIR)/tape_tests.c
TAPE_BENCH_BIN = $(BUILD)/tape_bench
TAPE_BENCH_SRC = $(TST_DIR)/test_tape_bench.c

tape-battery: $(TAPE_BATT_BIN)
	./$(TAPE_BATT_BIN)

$(TAPE_BATT_BIN): $(TAPE_BATT_SRC) $(SRC_DIR)/act/tape_kernel.c | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present -o $@ $(SRC_DIR)/act/tape_kernel.c $(TAPE_BATT_SRC) $(LDFLAGS)

tape-bench: $(TAPE_BENCH_BIN)
	./$(TAPE_BENCH_BIN)

$(TAPE_BENCH_BIN): $(TAPE_BENCH_SRC) $(SRC_DIR)/act/tape_kernel.c | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present -o $@ $(SRC_DIR)/act/tape_kernel.c $(TAPE_BENCH_SRC) $(LDFLAGS)

.PHONY: tape-battery tape-bench

# ============================================================
# Doc-freshness gate — the markdown side of the claim/reality
# pairs (ADR-0030 landed the gate; the 2026-12 audit found the
# blind spot; the 2026-12-04 cognitive-dimensions audit's open
# record added the fourth pairing). Pairs: glossary 'Applies to'
# == PLANEX_VERSION; corpus Grand Summary == test_completeness
# EXPECTED_*; every cited ADR resolves; every uppercase PX_/
# PLANEX_ identifier claimed in the checked docs exists on the
# machine surface (public headers + build-surface compile flags
# — the PX_REL_BELOW drift class, mechanized). --synthetic mode
# planted in the target proves the gate fires. Run: make check-docs
# ============================================================

check-docs:
	./scripts/check_doc_freshness.sh --check
	./scripts/check_doc_freshness.sh --synthetic

# ============================================================
# Build-system sync (Gate 13): scripts/check_build_sync.sh —
# every run-* target names an on-disk example; every src/*.c is
# referenced by BOTH build systems (make + CMakeLists.txt); all
# run-* targets resolve. The rule existed at 32d520f and was lost
# in a later Makefile rewrite: CI's strict-warnings job ran `make
# check-build-sync`, make printed "Nothing to be done", returned
# 0, and the gate was silently skipped (the empty-target
# false-PASS class — the same shape as check-essence's restore,
# whose comment below documents the precedent). Restored; the
# script's --check mode passes on the current tree.
# Run: make check-build-sync
# ============================================================

check-build-sync:
	./scripts/check_build_sync.sh --check

# ============================================================
# Essence-justified admission (ADR-0014 Part 3, the 12th gate).
# The rule existed at 32d520f and was lost in a later Makefile
# rewrite: docs.yml's essence-admission job ran `make
# check-essence`, make printed "Nothing to be done", returned 0,
# and the gate was silently skipped (the empty-target false-PASS
# class — same shape as the windows job's fe79822 fix). Restored
# verbatim from 32d520f. Run: make check-essence
# ============================================================

check-essence:
	./scripts/check_essence_admission.sh --check
	./scripts/check_essence_admission.sh --synthetic

# ============================================================
# Deprecation-registry retirement check (ADR-0093, the 14th
# doc gate). Three invariants: retirements are registered,
# deprecated rows carry PX_DEPRECATED, every window names its
# boundary. --selftest proves the gate fires. Run: make
# check-deprecation
# ============================================================

check-deprecation:
	./scripts/check_deprecation_registry.sh --check
	./scripts/check_deprecation_registry.sh --selftest

# ============================================================
# check-plane-deps (ADR-0094, the three-plane architecture's
# one-way gate): every src/*.c file has a plane-registry row; every
# px__ face call goes downward (caller plane >= the face's
# min-caller plane). --selftest proves the gate fires on an
# upward call. Run: make check-plane-deps
# ============================================================

check-plane-deps:
	./scripts/check_plane_deps.sh --check
	./scripts/check_plane_deps.sh --selftest

# ============================================================
# Coverage (ADR-0061 Phase 1) — measure-first, NO threshold.
# Compiles the root battery with --coverage (gcc/gcov route —
# the make track; no cmake dependency), runs every root suite,
# prints per-file LINE coverage of the shipping core (src/).
# The registered stance (docs/reference/testing.md): coverage
# is a necessary signal, not a sufficiency quota (the
# Inozemtseva & Holmes ICSE 2014 stance registered in ADR-0061)
# — the gate-relevant use is trend, not a quota.
# Run: make BACKEND=headless coverage
# ============================================================

COV_DIR  = build-cov
# Reuse the MAIN build's own source/object lists (CORE_SRCS already
# carries font_ttf.c only when FreeType is present, and BACKEND_OBJS
# carries headless/x11+app — test_core's const-view battery links
# backend objects, ADR-0050). Coverage route = the make track exactly.
COV_CC   = $(CC) $(filter-out -O%,$(CFLAGS)) --coverage -I$(INC_DIR) -I$(SRC_DIR) -I$(SRC_DIR)/act -I$(SRC_DIR)/meaning -I$(SRC_DIR)/present $(BACKEND_DEFS)
COV_LIBS = $(LDFLAGS) $(BACKEND_LIBS)
COV_SRCS = $(CORE_SRCS) $(BACKEND_SRCS)
COV_OBJS = $(patsubst $(SRC_DIR)/%.c,$(COV_DIR)/%.o,$(COV_SRCS))
COV_SUITES = test_core test_orthogonality test_feedback test_leak_retirement \
             test_interaction_process test_intent_compilation test_keyboard_channel test_redo \
             test_afford_hints test_wheel test_forms_scan test_lens \
             test_completeness tape_tests

.PHONY: coverage coverage-clean

coverage-clean:
	rm -rf $(COV_DIR)

$(COV_DIR):
	mkdir -p $(COV_DIR)

$(COV_DIR)/%.o: $(SRC_DIR)/%.c | $(COV_DIR)
	@mkdir -p $(@D)   # same flat-build/ lesson as $(BUILD)/%.o: % spans slashes -> build-cov/act/*.o
	$(COV_CC) -c $< -o $@

coverage: $(COV_DIR)/coverage-run
	@echo "=== line coverage of the shipping core (src/), root suites ==="
	@./scripts/coverage_report.sh $(COV_DIR)
	@rm -f $(COV_DIR)/*.gcov $(COV_DIR)/*.c.gcov 2>/dev/null || true
	@echo "(src/ = shipping core; measure-first, no quota — see docs/reference/testing.md)"

# The runner builds core+backend .o (coverage-instrumented) + each
# suite, runs each suite from the REPO ROOT (suites write relative
# artifacts like build/cv_constview.bmp; gcda lands beside the gcno,
# which is gcc's default behavior), and stamps for make.
$(COV_DIR)/coverage-run: $(COV_OBJS) | $(COV_DIR)
	@rm -f $(COV_DIR)/*.gcda
	@mkdir -p $(BUILD)
	@for s in $(COV_SUITES); do \
	    src=$(TST_DIR)/$$s.c; \
	    echo "coverage: build+run $$s"; \
	    $(COV_CC) -o $(COV_DIR)/$$s $$src $(COV_OBJS) $(COV_LIBS) || exit 1; \
	    ./$(COV_DIR)/$$s >/dev/null || { echo "coverage: $$s FAILED"; exit 1; }; \
	done
	@touch $(COV_DIR)/coverage-run

clean:
	rm -rf $(BUILD) $(COV_DIR)
