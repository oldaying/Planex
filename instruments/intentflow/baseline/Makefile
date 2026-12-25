# Planex slice Makefile — the intent-flow vertical slice (ADR-0025)
#
# Self-contained: builds the ifl_ core, the two arms, the two test
# suites, and the E2 harness. CFLAGS_EXTRA passes through (the root
# Makefile's -Werror discipline applies here unchanged).
#
# The CONTROL arm links the frozen shipping body's core sources
# (classic_arm -> the px_* library code) — the frozen body IS the
# control (vol. 6 §6.3). No platform backend is linked: the arms
# are headless by design.

INC_DIR  = include
SRC_DIR  = src
APP_DIR  = app
TST_DIR  = tests
BUILD    = build

CC      ?= cc
CFLAGS  ?= -std=c17 -Wall -Wextra -Wpedantic -g -O0
CFLAGS  += $(CFLAGS_EXTRA)
LDFLAGS ?= -lm

# The intent-flow core
IFL_SRCS = $(SRC_DIR)/ifl_core.c $(SRC_DIR)/ifl_merge.c $(SRC_DIR)/ifl_budget.c
IFL_OBJS = $(patsubst $(SRC_DIR)/%.c,$(BUILD)/%.o,$(IFL_SRCS))

# The shipping body's core the control arm links — ADR-0056's
# retirement: the classic arm links the CURRENT shipping kernel
# (the tape-kernel surface, the same px_* API the classic_arm.c
# source has always called; the nine old kernel files it linked
# at 32d520f are retired). No backend: the arms are headless.
# ADR-0092: the surface monolith became ten family files; ADR-0094:
# the families moved into plane subdirectories (src/act|meaning|present)
# — the stale flat src/*.c paths broke this Makefile at the slice
# step (CI's strict-warnings "No rule to make target
# 'build/classic_planex_surface.o'"). The list below is the same
# portable set the root Makefile's CORE_SRCS carries, with the root
# compile's plane include paths. Platform faces (win32/cocoa/x11/
# headless) stay out; font_ttf stays out (root-gated behind
# PLANEX_HAVE_FREETYPE, which the arms do not define); font_shaping
# stays in (its no-FT/no-HB rungs are honest degrades, and
# planex_surface.c references the shaped-cache clear unconditionally).
CLASSIC_SRCS = ../../../src/act/planex_surface.c ../../../src/act/tape_kernel.c \
               ../../../src/present/feedback.c ../../../src/act/interaction.c \
               ../../../src/present/layout.c ../../../src/present/hit.c \
               ../../../src/present/perception.c ../../../src/meaning/undo.c \
               ../../../src/meaning/estimate.c ../../../src/meaning/closure.c \
               ../../../src/meaning/relation.c ../../../src/present/fb.c \
               ../../../src/present/font.c ../../../src/present/a11y.c \
               ../../../src/present/a11y_bridge_atspi.c \
               ../../../src/act/actor.c ../../../src/meaning/breakdown.c \
               ../../../src/present/text_wrap.c ../../../src/present/edit_visual.c \
               ../../../src/present/solver.c ../../../src/present/font_shaping.c
CLASSIC_OBJS = $(patsubst ../../../src/%.c,$(BUILD)/classic_%.o,$(CLASSIC_SRCS))

APPS = slice_app classic_arm e2_engineering_leg
TESTS = test_slice_calibration test_slice_property

.PHONY: all apps test rebound-check clean $(APPS) $(TESTS)

all: apps test

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%.o: $(SRC_DIR)/%.c | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -c $< -o $@

# The classic objects live in plane-named subdirs of build/ (the %
# in a pattern rule spans slashes: act/planex_surface.c ->
# build/classic_act/planex_surface.o) — create the output dir
# per-target (the cmake-then-make lesson, CI #410).
$(BUILD)/classic_%.o: ../../../src/%.c | $(BUILD)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -I../../../include -I../../../src -I../../../src/act -I../../../src/meaning -I../../../src/present -c $< -o $@

# --- apps ------------------------------------------------------

$(BUILD)/slice_app: $(APP_DIR)/slice_app.c $(IFL_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(APP_DIR) $< $(IFL_OBJS) -o $@ $(LDFLAGS)

$(BUILD)/classic_arm: $(APP_DIR)/classic_arm.c $(CLASSIC_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(APP_DIR) -I../../../include $< $(CLASSIC_OBJS) -o $@ $(LDFLAGS)

$(BUILD)/e2_engineering_leg: $(APP_DIR)/e2_engineering_leg.c $(IFL_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -I$(APP_DIR) $< $(IFL_OBJS) -o $@ $(LDFLAGS)

apps: $(addprefix $(BUILD)/,$(APPS))

# --- tests -----------------------------------------------------

$(BUILD)/test_slice_calibration: $(TST_DIR)/test_slice_calibration.c $(IFL_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $< $(IFL_OBJS) -o $@ $(LDFLAGS)

$(BUILD)/test_slice_property: $(TST_DIR)/test_slice_property.c $(IFL_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $< $(IFL_OBJS) -o $@ $(LDFLAGS)

test: $(addprefix $(BUILD)/,$(TESTS)) apps
	@echo ""
	@echo "=== slice calibration + property suites (ADR-0025) ==="
	@echo ""
	@fail=0; \
	for t in $(TESTS); do \
	    echo "--- $$t ---"; \
	    ./$(BUILD)/$$t || fail=1; \
	    echo ""; \
	done; \
	echo "--- slice_app (scenario, self-checking) ---"; \
	./$(BUILD)/slice_app > /dev/null || fail=1; \
	echo "--- classic_arm (control, self-checking) ---"; \
	./$(BUILD)/classic_arm > /dev/null || fail=1; \
	echo "--- e2_engineering_leg (self-judging) ---"; \
	./$(BUILD)/e2_engineering_leg > /dev/null || fail=1; \
	exit $$fail

# --- the rebound gate -------------------------------------------

rebound-check:
	@../../../scripts/check_slice_rebound.sh

clean:
	rm -rf $(BUILD)
