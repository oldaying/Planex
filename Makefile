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
# degrades to built-in 8x16 bitmap font if not available
FREETYPE_CFLAGS = $(shell pkg-config --cflags freetype2 2>/dev/null)
FREETYPE_LIBS   = $(shell pkg-config --libs   freetype2 2>/dev/null)
ifdef FREETYPE_LIBS
  CFLAGS  += -DPLANEX_HAVE_FREETYPE=1
endif

# Fontconfig for font discovery by name (Stage 13) — optional
FONTCONFIG_CFLAGS = $(shell pkg-config --cflags fontconfig 2>/dev/null)
FONTCONFIG_LIBS   = $(shell pkg-config --libs   fontconfig 2>/dev/null)
ifdef FONTCONFIG_LIBS
  CFLAGS  += -DPLANEX_HAVE_FONTCONFIG=1
endif

CC      ?= cc
CFLAGS  ?= -std=c17 -Wall -Wextra -Wpedantic -g -O0
CFLAGS  += $(CFLAGS_EXTRA)
CFLAGS  += $(FREETYPE_CFLAGS) $(FONTCONFIG_CFLAGS)
LDFLAGS ?= -lm
LDFLAGS += $(FREETYPE_LIBS) $(FONTCONFIG_LIBS)

# Core sources (no backend dependency)
CORE_SRCS = $(SRC_DIR)/relation.c $(SRC_DIR)/estimate.c $(SRC_DIR)/closure.c \
	    $(SRC_DIR)/perception.c $(SRC_DIR)/undo.c $(SRC_DIR)/feedback.c \
	    $(SRC_DIR)/fb.c $(SRC_DIR)/font.c $(SRC_DIR)/a11y.c $(SRC_DIR)/layout.c \
	    $(SRC_DIR)/interaction.c $(SRC_DIR)/hit.c $(SRC_DIR)/a11y_bridge_atspi.c \
	    $(SRC_DIR)/actor.c $(SRC_DIR)/breakdown.c
CORE_OBJS = $(patsubst $(SRC_DIR)/%.c,$(BUILD)/%.o,$(CORE_SRCS))

# ============================================================
# ADR-0055 Stage 2 — the dual-surface window (make SURFACE=v6)
#
# The default build (no flag) is UNCHANGED, byte for byte: the same
# CORE_OBJS, the same example rules, the same behavior — the flag is
# inert when absent (Gate 15's LEG 1 guards exactly this). The flag
# path swaps ONLY the kernel-semantics objects (relation/estimate/
# closure/perception/undo/feedback/interaction/hit/layout — the
# nine families the differential gates 1–9 lock) for the v6-backed
# surface: v6/src/planex_surface.c (the port) on v6/src/
# tape_kernel.c (the band kernel). The platform faces (fb/font/
# a11y/headless + app) compile from the SAME shipping sources on
# both surfaces — the ADR-0053 adjudicated boundary, respected not
# rewritten.
#
# The window's acceptance gate (CI's 16th gate): make SURFACE=v6
# check-examples must produce IDENTICAL normalized output per
# contract example as the default run — ADR-0054 Stage 2's
# identical-output clause, machine-enforced.
#
# Legality: this flag path exists ONLY while ADR-0055 exists
# (Gate 15's window-leg checks the ADR file is present; deleting
# the ADR makes the flag path a quarantine violation again).
# ============================================================*/

ifeq ($(SURFACE),v6)
  V6_BUILD   = $(BUILD)/v6
  V6_SURFACE = v6/src/planex_surface.c
  V6_KERNEL  = v6/src/tape_kernel.c
  # The kernel-semantics sources the surface replaces:
  V6_REPLACED = relation estimate closure perception undo feedback \
                interaction hit layout
  # Platform remainder (from CORE_SRCS, excluding the replaced):
  V6_PLATFORM_SRCS = $(filter-out $(foreach f,$(V6_REPLACED),$(SRC_DIR)/$(f).c),\
                      $(filter-out $(SRC_DIR)/app.c $(SRC_DIR)/headless.c\
                        $(SRC_DIR)/x11.c $(SRC_DIR)/cocoa.c $(SRC_DIR)/win32.c,\
                        $(CORE_SRCS)))
  V6_LINK_OBJS = $(V6_BUILD)/planex_surface.o $(V6_BUILD)/tape_kernel.o \
                 $(patsubst $(SRC_DIR)/%.c,$(V6_BUILD)/%.o,$(V6_PLATFORM_SRCS)) \
                 $(BACKEND_OBJS)
  EXAMPLES_V6 = $(EXAMPLES_NO_X11)
  EXAMPLES    = $(EXAMPLES_V6)
else
  V6_LINK_OBJS =
endif

# ============================================================
# Optional: FreeType (CJK font rendering)
# ============================================================
FREETYPE_FLAGS := $(shell pkg-config --cflags freetype2 2>/dev/null)
FREETYPE_LIBS := $(shell pkg-config --libs freetype2 2>/dev/null)
ifneq ($(FREETYPE_LIBS),)
  CORE_SRCS += $(SRC_DIR)/font_ttf.c
  CFLAGS += $(FREETYPE_FLAGS) -DPLANEX_HAVE_FREETYPE=1
  LIBS += $(FREETYPE_LIBS)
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
  BACKEND_SRCS = $(SRC_DIR)/x11.c $(SRC_DIR)/app.c
  BACKEND_OBJS = $(BUILD)/x11.o $(BUILD)/app.o
  BACKEND_LIBS = -lX11 -lXext
  BACKEND_DEFS = -DPLANEX_BACKEND_X11
else ifeq ($(BACKEND),win32)
  BACKEND_SRCS = $(SRC_DIR)/win32.c $(SRC_DIR)/app.c
  BACKEND_OBJS = $(BUILD)/win32.o $(BUILD)/app.o
  BACKEND_LIBS = -lgdi32 -luser32 -limm32
  BACKEND_DEFS = -DPLANEX_BACKEND_WIN32
  EXE_SUFFIX = .exe
else ifeq ($(BACKEND),cocoa)
  BACKEND_SRCS = $(SRC_DIR)/cocoa.c $(SRC_DIR)/app.c
  BACKEND_OBJS = $(BUILD)/cocoa.o $(BUILD)/app.o
  BACKEND_LIBS = -framework Cocoa -framework Foundation
  BACKEND_DEFS = -DPLANEX_BACKEND_COCOA
  # Note: cocoa.c must be compiled as Objective-C
  CC_OBJC = clang -x objective-c
else ifeq ($(BACKEND),headless)
  BACKEND_SRCS = $(SRC_DIR)/headless.c $(SRC_DIR)/app.c
  BACKEND_OBJS = $(BUILD)/headless.o $(BUILD)/app.o
  BACKEND_LIBS =
  BACKEND_DEFS = -DPLANEX_BACKEND_HEADLESS
else
  $(error Unknown BACKEND '$(BACKEND)'. Use: x11 / win32 / cocoa / headless)
endif

# Backend objects — ensure headless.o / x11.o / win32.o / cocoa.o comes before app.o
BACKEND_OBJS := $(patsubst $(SRC_DIR)/%.c,$(BUILD)/%.o,$(filter-out $(SRC_DIR)/app.c,$(BACKEND_SRCS))) $(BUILD)/app.o

# ============================================================
# Examples
# ============================================================

EXAMPLES_NO_X11 = counter_4abs multi_perception perception_smoke perception_phase2 \
	          undo_via_graph afford_hints_demo antipattern_estimate antipattern_closure antipattern_perception \
	          counter_denotative calculator_denotative editor_meaning hover_drag_interaction \
	          palette_afford designer_tools animation_demo async_demo confidence_demo \
	          integration_4abs semantic_drift_probe v3_prototype_actor v3_prototype_perlocution \
	          v3_prototype_interpretant v3_prototype_breakdown scroll_list

# All X11 demos work on all backends (public API is identical)
EXAMPLES_WINDOWED = counter_perception_window counter_interactive hover_drag_4abs a11y_orca_demo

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
TEST_V05       = $(BUILD)/test_v05_retire
TEST_V05_SRC   = $(TST_DIR)/test_v05_retire.c
TEST_V06       = $(BUILD)/test_v06_interaction
TEST_V06_SRC   = $(TST_DIR)/test_v06_interaction.c
TEST_V07       = $(BUILD)/test_v07
TEST_V07_SRC   = $(TST_DIR)/test_v07.c
TEST_V08       = $(BUILD)/test_v08
TEST_V08_SRC   = $(TST_DIR)/test_v08.c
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
TEST_COMP_SRC  = $(TST_DIR)/test_completeness.c

.PHONY: all clean test test_ortho test_feedback test_v05 test_v06 test_v07 test_v08 test_redo test_afford_hints test_wheel test_forms_scan test_lens check-completeness check-compression check-examples check-essence check-build-sync check-docs examples backends-info

all: examples test

$(BUILD):
	mkdir -p $(BUILD)

# Compile core sources
$(BUILD)/%.o: $(SRC_DIR)/%.c | $(BUILD)
	$(CC) $(CFLAGS) $(BACKEND_DEFS) -I$(INC_DIR) -c $< -o $@

# Special rule for cocoa.c (Objective-C)
$(BUILD)/cocoa.o: $(SRC_DIR)/cocoa.c | $(BUILD)
	$(CC) $(CFLAGS) $(BACKEND_DEFS) -I$(INC_DIR) -x objective-c -c $< -o $@

# ============================================================
# Examples
# ============================================================

ifeq ($(SURFACE),v6)
examples: $(addprefix $(BUILD)/v6/,$(EXAMPLES))
else
examples: $(addprefix $(BUILD)/,$(EXAMPLES))
endif

# Windowed examples (need backend) — explicit per-target rule
# (GNU Make's stem-selection picks generic % over %_x11)
define WINDOWED_EXAMPLE_RULE
$(BUILD)/$(1): $(EX_DIR)/$(1).c $(CORE_OBJS) $(BACKEND_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) $(BACKEND_DEFS) -I$(INC_DIR) $$< $(CORE_OBJS) $(BACKEND_OBJS) -o $$@$(EXE_SUFFIX) $(LDFLAGS) $(BACKEND_LIBS)
endef

$(foreach example,$(EXAMPLES_WINDOWED),$(eval $(call WINDOWED_EXAMPLE_RULE,$(example))))

# Generic rule for non-windowed examples (stdout / BMP only)
$(BUILD)/%: $(EX_DIR)/%.c $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $< $(CORE_OBJS) -o $@$(EXE_SUFFIX) $(LDFLAGS)

# ============================================================
# Tests
# ============================================================

test: $(TEST_BIN)
	./$(TEST_BIN)

# The core suite links the backend objects too: ADR-0050's const-view
# battery exercises the six window queries, and those are per-backend
# (headless.o under the CI battery - no display needed).
$(TEST_BIN): $(TEST_SRC) $(CORE_OBJS) $(BACKEND_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $(TEST_SRC) $(CORE_OBJS) $(BACKEND_OBJS) -o $@ $(LDFLAGS) $(BACKEND_LIBS)

test_ortho: $(TEST_ORTHO)
	./$(TEST_ORTHO)

$(TEST_ORTHO): $(TEST_ORTHO_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $(TEST_ORTHO_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

test_feedback: $(TEST_FEEDBACK)
	./$(TEST_FEEDBACK)

$(TEST_FEEDBACK): $(TEST_FEEDBACK_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $(TEST_FEEDBACK_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

test_v05: $(TEST_V05)
	./$(TEST_V05)

$(TEST_V05): $(TEST_V05_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $(TEST_V05_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

test_v06: $(TEST_V06)
	./$(TEST_V06)

$(TEST_V06): $(TEST_V06_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $(TEST_V06_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

test_v07: $(TEST_V07)
	./$(TEST_V07)

$(TEST_V07): $(TEST_V07_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $(TEST_V07_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

test_v08: $(TEST_V08)
	./$(TEST_V08)

$(TEST_V08): $(TEST_V08_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $(TEST_V08_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

test_redo: $(TEST_REDO)
	./$(TEST_REDO)

$(TEST_REDO): $(TEST_REDO_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $(TEST_REDO_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

test_afford_hints: $(TEST_HINTS)
	./$(TEST_HINTS)

$(TEST_HINTS): $(TEST_HINTS_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $(TEST_HINTS_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

test_wheel: $(TEST_WHEEL)
	./$(TEST_WHEEL)

$(TEST_WHEEL): $(TEST_WHEEL_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $(TEST_WHEEL_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

test_forms_scan: $(TEST_FORMS)
	./$(TEST_FORMS)

$(TEST_FORMS): $(TEST_FORMS_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $(TEST_FORMS_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

# The lens-laws suite (ADR-0045, the T-W4 landing — the web
# excavation's registered base/protocol-boundary arm): GetPut/
# PutGet as property tests over Perception (the get) and
# affordance-driven input (the putback) — the root battery's own
# property-test suite over the shipping denotation pipeline.
test_lens: $(TEST_LENS)
	./$(TEST_LENS)

$(TEST_LENS): $(TEST_LENS_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $(TEST_LENS_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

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
	$(CC) $(CFLAGS) -I$(INC_DIR) $(TEST_COMP_SRC) $(CORE_OBJS) -o $@ $(LDFLAGS)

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

MEAS_DIR = measurements/e2-tearing-leg

measure-e2-tearing: $(MEAS_DIR)/e2_tearing_leg.c $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $(MEAS_DIR)/e2_tearing_leg.c $(CORE_OBJS) -o $(BUILD)/e2_tearing_leg $(LDFLAGS)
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
# ADR-0055 Stage 2 — the v6-backed surface's build + gate
#
# Rules only fire under SURFACE=v6 (the ifeq guard). The surface
# compiles with the SAME CFLAGS discipline as the default tree
# (Wall/Wextra/Wpedantic; CI runs it with -Werror too), the SAME
# include paths, plus the v6 stratum's own include root.
# ============================================================*/

ifeq ($(SURFACE),v6)

$(BUILD)/v6:
	mkdir -p $(BUILD)/v6

# The surface port + the band kernel (the window's second arm):
$(BUILD)/v6/planex_surface.o: v6/src/planex_surface.c | $(BUILD)/v6
	$(CC) $(CFLAGS) -I$(INC_DIR) -Iv6/include -c $< -o $@

$(BUILD)/v6/tape_kernel.o: v6/src/tape_kernel.c | $(BUILD)/v6
	$(CC) $(CFLAGS) -Iv6/include -c $< -o $@

# Platform faces, compiled from the SAME shipping sources into the
# v6 tree (the ADR-0053 boundary — not ported, just linked):
$(BUILD)/v6/%.o: $(SRC_DIR)/%.c | $(BUILD)/v6
	$(CC) $(CFLAGS) $(BACKEND_DEFS) -I$(INC_DIR) -c $< -o $@

# The window's examples: same sources, same .expected contracts,
# linked against the v6 surface instead of the shipping core:
$(BUILD)/v6/%: $(EX_DIR)/%.c $(V6_LINK_OBJS) | $(BUILD)/v6
	$(CC) $(CFLAGS) -I$(INC_DIR) $< $(V6_LINK_OBJS) -o $@$(EXE_SUFFIX) $(LDFLAGS)

# The identical-output gate (ADR-0054 Stage 2's clause, the 16th
# gate's local form): every contract example runs on the v6-backed
# surface and diffs against the SAME normalized expected files the
# default run diffs against. CI runs both surfaces and compares.
check-examples: examples
	@for ex in $(EXAMPLES_V6); do \
	    if [ -f examples/$$ex.expected ]; then \
	        ./$(BUILD)/v6/$$ex > /tmp/_pxv6_actual_$$ 2>&1; \
	        sed -E 's/t=[0-9]+/t=TS/g; s/0x[0-9a-fA-F]+/0xADDR/g' examples/$$ex.expected > /tmp/_pxv6_exp_$$; \
	        sed -E 's/t=[0-9]+/t=TS/g; s/0x[0-9a-fA-F]+/0xADDR/g' /tmp/_pxv6_actual_$$ > /tmp/_pxv6_act_norm_$$; \
	        if diff -q /tmp/_pxv6_exp_$$ /tmp/_pxv6_act_norm_$$ > /dev/null; then \
	            echo "[PASS] $$ex (v6 surface)"; \
	        else \
	            echo "[FAIL] $$ex (v6 surface): output drift vs shipping contract"; \
	            echo "--- expected (first 20 lines, normalized) ---"; \
	            head -20 /tmp/_pxv6_exp_$$; \
	            echo "--- v6 surface actual (first 20 lines, normalized) ---"; \
	            head -20 /tmp/_pxv6_act_norm_$$; \
	            rm -f /tmp/_pxv6_actual_$$ /tmp/_pxv6_exp_$$ /tmp/_pxv6_act_norm_$$; \
	            exit 1; \
	        fi; \
	        rm -f /tmp/_pxv6_actual_$$ /tmp/_pxv6_exp_$$ /tmp/_pxv6_act_norm_$$; \
	    else \
	        echo "[SKIP] $$ex: no .expected file"; \
	    fi; \
	done

endif # SURFACE=v6

# ============================================================
# Essence-justified admission enforcement (Gate 10 from ADR-0014).
# Runs scripts/check_essence_admission.sh in two modes:
#   --check     -> scans decisions/{proposed,validated}/ for ADRs
#                  with `## Essence Check` sections; all must pass.
#   --synthetic -> runs on tests/synthetic_adr_0015.md; must exit
#                  non-zero (the falsifiability demonstration that
#                  the lint fires on the synthetic violation case).
# Run: make check-essence
# ============================================================

check-essence:
	./scripts/check_essence_admission.sh --check
	./scripts/check_essence_admission.sh --synthetic

# ============================================================
# Build-system sync gate (Gate 13) — machine-enforces
# CONTRIBUTING.md rule 1: every examples/*.c must be declared in
# BOTH build systems, and every run-* convenience target must point
# at an existing demo. Pure shell, no toolchain.
# Run: make check-build-sync
# ============================================================

check-build-sync:
	./scripts/check_build_sync.sh --check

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

clean:
	rm -rf $(BUILD)
