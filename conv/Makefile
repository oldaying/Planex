# Planex conv Makefile — the conversation kernel spike (ADR-0035 +
# ADR-0037 + ADR-0041 + ADR-0042 + ADR-0043 + ADR-0044 + ADR-0046 +
# ADR-0047)
#
# Self-contained: builds the cnv_ core, the session layer, the
# ADICO layer, the chunk layer, the blackboard layer, and its
# nine suites (the instant half, the protocol
# half, the epoch half — ADR-0037's T-W5 landing — the repair half
# — ADR-0041's T-W1 landing — the taxonomy half — ADR-0042's T-W2
# landing — the session half — ADR-0043's T-W3 landing, an
# independent typed view over the UNCHANGED kernel core — and
# the ADICO half — ADR-0044's T-W7 landing, the protocol's law as
# institutional statements).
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
# the instrument the ADR-0009 disposition is armed with). The
# session-typed uptake protocol is registered by ADR-0043 (the
# T-W3 landing, the third protocol-layer arm — the kernel's law
# re-expressed as a type, in a separate translation unit that
# never reads the kernel's state; the kernel core itself is
# unchanged from v0.4.0). The institutional grammar (ADICO /
# counts-as) is registered by ADR-0044 (the T-W7 landing, the
# fourth protocol-layer arm — the same law articulated one level
# up, as Crawford & Ostrom statements and Searle declarations; a
# page, a parser, and a battery — no kernel change again). The
# repair chunk is registered by ADR-0046 (the T-W6 landing, the
# protocol + corpus arm: Soar's chunking as an inspectable record
# over the unchanged kernel — the fold, the compiled repair, and
# the measurement; the kernel core still untouched). The
# blackboard agenda is registered by ADR-0047 (the reallocation-4
# landing, the impact survey's initiative-layer arm: knowledge-
# source volunteers inside the open turn, the pump refusing the
# closed boundary; the kernel core STILL untouched).

INC_DIR  = include
SRC_DIR  = src
TST_DIR  = tests
BUILD    = build

CC      ?= cc
CFLAGS  ?= -std=c17 -Wall -Wextra -Wpedantic -g -O0
CFLAGS  += $(CFLAGS_EXTRA)
LDFLAGS ?=

CNV_SRCS = $(SRC_DIR)/cnv_core.c $(SRC_DIR)/cnv_session.c \
	   $(SRC_DIR)/cnv_adico.c $(SRC_DIR)/cnv_chunk.c \
	   $(SRC_DIR)/cnv_blackboard.c
CNV_OBJS = $(patsubst $(SRC_DIR)/%.c,$(BUILD)/%.o,$(CNV_SRCS))

TESTS = test_cnv_instant test_cnv_protocol test_cnv_epoch test_cnv_repair \
	test_cnv_taxonomy test_cnv_session test_cnv_adico test_cnv_chunk \
        test_cnv_blackboard

.PHONY: all test clean $(TESTS)

all: test

$(BUILD):
	mkdir -p $(BUILD)

HDRS = $(INC_DIR)/planex/cnv.h $(INC_DIR)/planex/cnv_session.h \
       $(INC_DIR)/planex/cnv_adico.h $(INC_DIR)/planex/cnv_chunk.h \
       $(INC_DIR)/planex/cnv_blackboard.h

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

$(BUILD)/test_cnv_session: $(TST_DIR)/test_cnv_session.c $(CNV_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $< $(CNV_OBJS) -o $@

$(BUILD)/test_cnv_adico: $(TST_DIR)/test_cnv_adico.c $(CNV_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $< $(CNV_OBJS) -o $@

$(BUILD)/test_cnv_chunk: $(TST_DIR)/test_cnv_chunk.c $(CNV_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $< $(CNV_OBJS) -o $@

$(BUILD)/test_cnv_blackboard: $(TST_DIR)/test_cnv_blackboard.c $(CNV_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $< $(CNV_OBJS) -o $@

test: $(addprefix $(BUILD)/,$(TESTS))
	@echo ""
	@echo "=== conv suites (ADR-0035 + ADR-0037 + ADR-0041 + ADR-0042 + ADR-0043 + ADR-0044 + ADR-0046: the instant, the protocol, the epoch, the repair, the taxonomy, the session, the ADICO, the chunk, and the blackboard) ==="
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
