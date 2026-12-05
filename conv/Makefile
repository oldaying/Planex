# Planex conv Makefile — the conversation kernel spike (ADR-0035)
#
# Self-contained: builds the cnv_ core and its two suites (the
# instant half and the protocol half). CFLAGS_EXTRA passes through
# (the root Makefile's -Werror discipline applies here unchanged).
#
# The spike does NOT link the shipping sources and is NOT wired
# into the root build or CI (the v4/v5/slice status: a derivation
# instrument, not a shipping direction — ADR-0035 Decision 1).
#
# Lineage: registered by ADR-0035 before this directory existed
# (the ADR-0025 precedent); the research record is
# docs/research/2026-12-05-paradigm-archaeology-review.md.

INC_DIR  = include
SRC_DIR  = src
TST_DIR  = tests
BUILD    = build

CC      ?= cc
CFLAGS  ?= -std=c17 -Wall -Wextra -Wpedantic -g -O0
CFLAGS  += $(CFLAGS_EXTRA)
LDFLAGS ?=

CNV_SRCS = $(SRC_DIR)/cnv_core.c
CNV_OBJS = $(patsubst $(SRC_DIR)/%.c,$(BUILD)/%.o,$(CNV_SRCS))

TESTS = test_cnv_instant test_cnv_protocol

.PHONY: all test clean $(TESTS)

all: test

$(BUILD):
	mkdir -p $(BUILD)

HDRS = $(INC_DIR)/planex/cnv.h

$(BUILD)/%.o: $(SRC_DIR)/%.c $(HDRS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD)/test_cnv_instant: $(TST_DIR)/test_cnv_instant.c $(CNV_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $< $(CNV_OBJS) -o $@

$(BUILD)/test_cnv_protocol: $(TST_DIR)/test_cnv_protocol.c $(CNV_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $< $(CNV_OBJS) -o $@

test: $(addprefix $(BUILD)/,$(TESTS))
	@echo ""
	@echo "=== conv suites (ADR-0035: the instant + the uptake protocol) ==="
	@echo ""
	@fail=0; \
	for t in $(TESTS); do \
		echo "--- $$t ---"; \
		./$(BUILD)/$$t || fail=1; \
		echo ""; \
	done; \
	exit $$fail

clean:
	rm -rf $(BUILD)
