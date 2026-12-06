# Planex conv Makefile — the conversation kernel spike (ADR-0035 +
# ADR-0037 + ADR-0041 + ADR-0042)
#
# Self-contained: builds the cnv_ core and its five suites (the
# instant half, the protocol half, the epoch half — ADR-0037's T-W5
# landing — the repair half — ADR-0041's T-W1 landing — and the
# taxonomy half — ADR-0042's T-W2 landing).
# CFLAGS_EXTRA passes through (the root Makefile's -Werror
# discipline applies here unchanged).
#
# The spike does NOT link the shipping sources and is NOT wired
# into the root build or CI (the v4/v5/slice status: a derivation
# instrument, not a shipping direction — ADR-0035 Decision 1).
#
# Lineage: registered by ADR-0035 before this directory existed
# (the ADR-0025 precedent); the research record is
# docs/research/2026-12-05-paradigm-archaeology-review.md. The
# epoch journals and the work counters are registered by ADR-0037
# (the T-W5 landing, docs/research/2026-12-06-paradigm-web-
# excavation.md's registered falsifiable next step). The
# repair-order policy is registered by ADR-0041 (the T-W1 landing,
# the same excavation's first registered protocol-layer arm under
# ADR-0040's layer mapping). The breakdown taxonomy is registered
# by ADR-0042 (the T-W2 landing, the second protocol-layer arm,
# the instrument the ADR-0009 disposition is armed with).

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

TESTS = test_cnv_instant test_cnv_protocol test_cnv_epoch test_cnv_repair \
	test_cnv_taxonomy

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

$(BUILD)/test_cnv_epoch: $(TST_DIR)/test_cnv_epoch.c $(CNV_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $< $(CNV_OBJS) -o $@

$(BUILD)/test_cnv_repair: $(TST_DIR)/test_cnv_repair.c $(CNV_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $< $(CNV_OBJS) -o $@

$(BUILD)/test_cnv_taxonomy: $(TST_DIR)/test_cnv_taxonomy.c $(CNV_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $< $(CNV_OBJS) -o $@

test: $(addprefix $(BUILD)/,$(TESTS))
	@echo ""
	@echo "=== conv suites (ADR-0035 + ADR-0037 + ADR-0041 + ADR-0042: the instant, the protocol, the epoch, the repair, and the taxonomy) ==="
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
