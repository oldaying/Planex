# Planex v6 Makefile — the tape stratum (ADR-0052)
#
# Self-contained, root-isolated (v5's discipline: the root Makefile/
# CMakeLists never perceive v6 until a FUTURE acceptance ADR moves the
# stratum to the shipping surface — ADR-0052 Decision 2).
#
# Targets:
#   tape_tests               — the v6 law battery (8 laws + fuzz + the
#                              three construct-facing laws C1–C3)
#   test_v6_differential     — THE gate: the E2 corpus idiom replayed
#                              on BOTH kernels in lockstep (the v6 core
#                              and the SHIPPING core src/*.c compiled
#                              unmodified as the reference arm)
#
# The differential links the shipping CORE sources (relation, estimate,
# closure, perception, undo, feedback — the E2 idiom's own surface).
# They are compiled UNMODIFIED from src/ (ADR-0052 Decision 2: the
# reference arm is the shipping kernel itself, never patched).

INC_DIR  = include
SRC_DIR  = src
TST_DIR  = tests
BUILD    = build

# The shipping interaction trajectory (gate 7's reference arm, read-only)
SHIP_SRC_INTERACTION = $(SHIP_SRC)/interaction.c
SHIP_SRC_HIT         = $(SHIP_SRC)/hit.c
SHIP_SRC_LAYOUT      = $(SHIP_SRC)/layout.c

# Gate 8's shipping arm: the core WITHOUT the link stubs (hit.c
# itself provides px_region_rect + px_afford_forms_scan) plus the
# interaction trajectory (px_is_interaction — hit.c's v0.8 kind
# filter edge).
SHIP_CORE_HIT = $(filter-out $(TST_DIR)/ship_stubs.c,$(SHIP_CORE)) \
                $(SHIP_SRC_HIT) $(SHIP_SRC_INTERACTION)
SHIP_OBJS_HIT = $(patsubst $(SHIP_SRC)/%.c,$(BUILD)/ship_%.o,$(SHIP_CORE_HIT))

# The shipping core — the differential's reference arm (read-only)
ROOT     = ..
SHIP_SRC = $(ROOT)/src
SHIP_INC = $(ROOT)/include
SHIP_CORE = $(SHIP_SRC)/relation.c $(SHIP_SRC)/estimate.c \
            $(SHIP_SRC)/closure.c $(SHIP_SRC)/perception.c \
            $(SHIP_SRC)/undo.c $(SHIP_SRC)/feedback.c \
            $(SHIP_SRC)/a11y.c $(SHIP_SRC)/headless.c \
            $(SHIP_SRC)/fb.c $(SHIP_SRC)/font.c \
            $(TST_DIR)/ship_stubs.c

CC      ?= cc
CFLAGS  ?= -std=c17 -Wall -Wextra -Wpedantic -g -O0
CFLAGS  += $(CFLAGS_EXTRA)
LDFLAGS ?= -lm

V6_HDR = $(INC_DIR)/v6/tape_kernel.h

.PHONY: all test clean differential battery

all: $(BUILD)/tape_tests $(BUILD)/test_v6_differential $(BUILD)/test_v6_differential2 $(BUILD)/v6_bench

# ---- the law battery ------------------------------------------
$(BUILD)/tape_tests: $(TST_DIR)/tape_tests.c $(SRC_DIR)/tape_kernel.c $(V6_HDR) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -o $@ $(SRC_DIR)/tape_kernel.c $(TST_DIR)/tape_tests.c $(LDFLAGS)

battery: $(BUILD)/tape_tests
	./$(BUILD)/tape_tests

$(BUILD)/v6_bench: $(TST_DIR)/v6_bench.c $(SRC_DIR)/tape_kernel.c $(V6_HDR) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -o $@ $(TST_DIR)/v6_bench.c $(SRC_DIR)/tape_kernel.c $(LDFLAGS)

bench: $(BUILD)/v6_bench
	./$(BUILD)/v6_bench

# ---- THE differential gate (ADR-0052 Decision 4) ---------------
# One binary, both kernels: the shipping core objects are built from
# src/ unmodified; the gate drives the E2 idiom on both in lockstep.
SHIP_OBJS = $(patsubst $(SHIP_SRC)/%.c,$(BUILD)/ship_%.o,$(SHIP_CORE))

$(BUILD)/ship_stubs.o: $(TST_DIR)/ship_stubs.c | $(BUILD)
	$(CC) $(CFLAGS) -I$(SHIP_INC) -c -o $@ $<

$(BUILD)/ship_%.o: $(SHIP_SRC)/%.c | $(BUILD)
	$(CC) $(CFLAGS) -I$(SHIP_INC) -c -o $@ $<

$(BUILD)/test_v6_differential: $(TST_DIR)/test_v6_differential.c \
        $(SRC_DIR)/tape_kernel.c $(V6_HDR) $(SHIP_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SHIP_INC) -o $@ \
	    $(TST_DIR)/test_v6_differential.c $(SRC_DIR)/tape_kernel.c \
	    $(SHIP_OBJS) $(LDFLAGS)

differential: $(BUILD)/test_v6_differential
	./$(BUILD)/test_v6_differential

$(BUILD)/test_v6_differential2: $(TST_DIR)/test_v6_differential2.c \
        $(SRC_DIR)/tape_kernel.c $(V6_HDR) $(SHIP_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SHIP_INC) -o $@ \
	    $(TST_DIR)/test_v6_differential2.c $(SRC_DIR)/tape_kernel.c \
	    $(SHIP_OBJS) $(LDFLAGS)

differential2: $(BUILD)/test_v6_differential2
	./$(BUILD)/test_v6_differential2

$(BUILD)/test_v6_differential3: $(TST_DIR)/test_v6_differential3.c \
        $(SRC_DIR)/tape_kernel.c $(V6_HDR) $(SHIP_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SHIP_INC) -o $@ \
	    $(TST_DIR)/test_v6_differential3.c $(SRC_DIR)/tape_kernel.c \
	    $(SHIP_OBJS) $(LDFLAGS)

differential3: $(BUILD)/test_v6_differential3
	./$(BUILD)/test_v6_differential3

$(BUILD)/test_v6_differential4: $(TST_DIR)/test_v6_differential4.c \
        $(SRC_DIR)/tape_kernel.c $(V6_HDR) $(SHIP_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SHIP_INC) -o $@ \
	    $(TST_DIR)/test_v6_differential4.c $(SRC_DIR)/tape_kernel.c \
	    $(SHIP_OBJS) $(LDFLAGS)

differential4: $(BUILD)/test_v6_differential4
	./$(BUILD)/test_v6_differential4

$(BUILD)/test_v6_differential5: $(TST_DIR)/test_v6_differential5.c \
        $(SRC_DIR)/tape_kernel.c $(V6_HDR) $(SHIP_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SHIP_INC) -o $@ \
	    $(TST_DIR)/test_v6_differential5.c $(SRC_DIR)/tape_kernel.c \
	    $(SHIP_OBJS) $(LDFLAGS)

differential5: $(BUILD)/test_v6_differential5
	./$(BUILD)/test_v6_differential5

$(BUILD)/test_v6_differential6: $(TST_DIR)/test_v6_differential6.c \
        $(SRC_DIR)/tape_kernel.c $(V6_HDR) $(SHIP_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SHIP_INC) -o $@ \
	    $(TST_DIR)/test_v6_differential6.c $(SRC_DIR)/tape_kernel.c \
	    $(SHIP_OBJS) $(LDFLAGS)

differential6: $(BUILD)/test_v6_differential6
	./$(BUILD)/test_v6_differential6

$(BUILD)/test_v6_differential7: $(TST_DIR)/test_v6_differential7.c \
	    $(SRC_DIR)/tape_kernel.c $(V6_HDR) $(SHIP_SRC_INTERACTION) $(SHIP_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SHIP_INC) -o $@ \
	    $(TST_DIR)/test_v6_differential7.c $(SRC_DIR)/tape_kernel.c \
	    $(SHIP_SRC_INTERACTION) $(SHIP_OBJS) $(LDFLAGS)

$(BUILD)/test_v6_differential8: $(TST_DIR)/test_v6_differential8.c \
	    $(SRC_DIR)/tape_kernel.c $(V6_HDR) $(SHIP_OBJS_HIT) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SHIP_INC) -o $@ \
	    $(TST_DIR)/test_v6_differential8.c $(SRC_DIR)/tape_kernel.c \
	    $(SHIP_OBJS_HIT) $(LDFLAGS)

differential7: $(BUILD)/test_v6_differential7
	./$(BUILD)/test_v6_differential7

differential8: $(BUILD)/test_v6_differential8
	./$(BUILD)/test_v6_differential8

$(BUILD)/test_v6_differential9: $(TST_DIR)/test_v6_differential9.c \
	    $(SRC_DIR)/tape_kernel.c $(V6_HDR) $(SHIP_SRC_LAYOUT) $(SHIP_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SHIP_INC) -o $@ \
	    $(TST_DIR)/test_v6_differential9.c $(SRC_DIR)/tape_kernel.c \
	    $(SHIP_SRC_LAYOUT) $(SHIP_OBJS) $(LDFLAGS)

differential9: $(BUILD)/test_v6_differential9
	./$(BUILD)/test_v6_differential9

test: battery differential differential2 differential3 differential4 differential5 differential6 differential7 differential8 differential9 bench

clean:
	rm -rf $(BUILD)

$(BUILD):
	mkdir -p $(BUILD)
