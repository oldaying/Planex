# Planex Makefile — the world kernel tree (v9 architecture, ADR-0097/0098)
#
# One kernel, one header, one battery, one tour. The legacy band-kernel
# line (src/act|meaning|present, the seven-abstraction face, the
# backends, 41 suites, 33 examples) is retired to the archive tag
# legacy-band-kernel-2026-12-28 — the whole-stratum discipline of
# ADR-0057/0058, applied by ADR-0098.
#
# The instruments (instruments/intentflow/*) build through their OWN
# Makefiles (`make -C instruments/intentflow/baseline test`) — the
# research arm is self-contained by ADR-0062's design; this file builds
# the SHIPPING kernel only.
#
# Build:   make                # the battery + the tour
# Verify:  make test_world      # the law battery (the census pairs
# the count: docs/reference/testing.md)
#          make check-examples # the tours vs their goldens
# Gates:   make check-build-sync check-docs check-essence check-deprecation check-compression

INC_DIR  = include
SRC_DIR  = src
TST_DIR  = tests
EX_DIR   = examples
BUILD    = build

CC      ?= cc
CFLAGS  ?= -std=c17 -Wall -Wextra -Wpedantic -g -O0
CFLAGS  += $(CFLAGS_EXTRA)
# Header-dependency tracking (ADR-0108's build lesson): -MMD -MP
# writes a .d beside every object; the include at the file's foot
# makes a header edit (a struct layout change, above all) rebuild
# everything that includes it. Without this, a stale .o compiled
# against the OLD struct world layout links happily beside new
# objects and the offsets disagree — a segfault a fresh-tree build
# (CI, cmake) can never reproduce.
DEPFLAGS = -MMD -MP
LDFLAGS ?=

# The world kernel: ten files, zero external dependencies (C17
# libc; the only floating-point surface is the raster's rect
# containment — still no -lm). ADR-0099 added the pixel channel;
# ADR-0103 added the persistence half (restore); ADR-0114 added
# the world session (world.c, settle.c).
CORE_SRCS = $(SRC_DIR)/world/core.c $(SRC_DIR)/world/behavior.c \
		    $(SRC_DIR)/world/present.c $(SRC_DIR)/world/protocol.c \
		    $(SRC_DIR)/world/raster.c $(SRC_DIR)/world/restore.c \
		    $(SRC_DIR)/world/semantics.c $(SRC_DIR)/world/textpos.c \
		    $(SRC_DIR)/world/world.c $(SRC_DIR)/world/settle.c
CORE_OBJS = $(patsubst $(SRC_DIR)/%.c,$(BUILD)/%.o,$(CORE_SRCS))

# The examples (the canonical tour + the pixel tour + the window
# tour; check_build_sync pairs these lists with CMakeLists'
# STDOUT_DEMOS / WINDOWED_DEMOS — the variable names are the gate's
# contract, kept from the pre-removal tree).
EXAMPLES_NO_X11 = world_counter world_pixels world_session board
EXAMPLES        = $(EXAMPLES_NO_X11)
EXAMPLES_WINDOWED = world_window world_density

# The cocoa leg (ADR-0113): the pixel channel's macOS consumer —
# declared for the build-sync gate, BUILT only under Darwin (native
# macOS make + clang -x objective-c); the CMake track builds it
# behind if(APPLE) with OBJC enabled, and CI's macos runner runs
# its golden. On every other host the entry is inert.
EXAMPLES_COCOA = world_window_cocoa

# The win32 leg (ADR-0112): the pixel channel's win32 consumer —
# declared for the build-sync gate (both lists must agree with
# examples/), BUILT only under native Windows make (OS=Windows_NT);
# the CMake track builds it behind if(WIN32), and CI's windows
# runner runs its golden. On every other host the entry is inert.
EXAMPLES_WIN32 = world_window_win32

# The window leg (ADR-0102): X11 only — the pixel channel's first
# platform consumer. Built when pkg-config finds x11; skipped with
# a notice elsewhere (the CMake track mirrors via X11_FOUND).
HAVE_X11   := $(shell pkg-config --exists x11 2>/dev/null && echo 1 || echo 0)
X11_CFLAGS := $(shell pkg-config --cflags x11 2>/dev/null)
X11_LIBS   := $(shell pkg-config --libs x11 2>/dev/null)

# The density tour (ADR-0129) needs MIT-SHM on top of X11 (xext).
HAVE_XEXT   := $(shell pkg-config --exists xext 2>/dev/null && echo 1 || echo 0)
XEXT_CFLAGS := $(shell pkg-config --cflags xext 2>/dev/null)
XEXT_LIBS   := $(shell pkg-config --libs xext 2>/dev/null)

# The access tour (ADR-0130): the semantics channel's AT-SPI2 bridge
# over GDBus (GLib's own D-Bus implementation — no libdbus link at
# all); the smoke runs under dbus-run-session (the dbus-daemon
# binary at run time).
HAVE_GIO    := $(shell pkg-config --exists gio-2.0 2>/dev/null && echo 1 || echo 0)
GIO_CFLAGS  := $(shell pkg-config --cflags gio-2.0 2>/dev/null)
GIO_LIBS    := $(shell pkg-config --libs gio-2.0 2>/dev/null)

# The type leg (ADR-0128): the text engine contract's first real
# consumer — FreeType + HarfBuzz over the committed Spleen 8x16
# BDF. Built when pkg-config finds BOTH libraries; skipped with a
# notice elsewhere (the CMake track mirrors via the same
# find_package pair; check_build_sync pairs EXAMPLES_TYPE with
# TYPE_DEMOS).
HAVE_FT    := $(shell pkg-config --exists freetype2 harfbuzz 2>/dev/null && echo 1 || echo 0)
FT_CFLAGS  := $(shell pkg-config --cflags freetype2 harfbuzz 2>/dev/null)
FT_LIBS    := $(shell pkg-config --libs freetype2 harfbuzz 2>/dev/null)

# ADR-0128: freetype+harfbuzz-gated stdout tour (golden-pinned
# where the libraries exist)
EXAMPLES_TYPE = world_type

# ADR-0130: gio-gated stdout tour (golden-pinned under dbus-run-session)
EXAMPLES_ACCESS = world_access
TEST_WORLD     = $(BUILD)/test_world
TEST_WORLD_SRC = $(TST_DIR)/test_world.c

.PHONY: all clean test test_world examples check-examples check-compression \
        check-docs check-essence check-deprecation check-build-sync \
        coverage coverage-clean install uninstall lib \
	        run-world_counter run-world_pixels run-world_session run-board \
	        run-world_type run-world_density run-world_access

ifeq ($(HAVE_X11),1)
ALL_EXTRA = $(BUILD)/world_window
else
ALL_EXTRA =
endif
ifeq ($(HAVE_X11)$(HAVE_XEXT),11)
ALL_EXTRA += $(BUILD)/world_density
endif
ifeq ($(HAVE_GIO),1)
ALL_EXTRA += $(BUILD)/world_access
endif

ifeq ($(HAVE_FT),1)
FT_EXTRA = $(BUILD)/world_type
else
FT_EXTRA =
endif

all: examples test $(ALL_EXTRA) $(FT_EXTRA)

window-examples: $(addprefix $(BUILD)/,$(EXAMPLES_WINDOWED))

$(BUILD):
	mkdir -p $(BUILD)/world

$(BUILD)/%.o: $(SRC_DIR)/%.c | $(BUILD)
	$(CC) $(CFLAGS) $(DEPFLAGS) -I$(INC_DIR) -c $< -o $@

# ============================================================
# The static library (consumers link -lplanex; cmake's config-file
# consumer test exercises the installed shape)
# ============================================================
lib: $(BUILD)/libplanex.a

$(BUILD)/libplanex.a: $(CORE_OBJS)
	ar rcs $@ $(CORE_OBJS)

# the version the install target stamps into planex.pc — read
# from the header so it can never drift again (the sed had
# 0.23.2 hard-coded while the header said 0.25.0; caught at
# ADR-0128's landing)
PLANEX_VERSION := $(shell sed -n 's/^#define PLANEX_VERSION "\(.*\)"/\1/p' $(INC_DIR)/planex/world.h)

PREFIX ?= /usr/local

install: $(BUILD)/libplanex.a
	install -d $(DESTDIR)$(PREFIX)/lib $(DESTDIR)$(PREFIX)/include/planex
	install -m 644 $(BUILD)/libplanex.a $(DESTDIR)$(PREFIX)/lib/
	install -m 644 $(INC_DIR)/planex/world.h $(DESTDIR)$(PREFIX)/include/planex/
	@sed "s/@VERSION@/$(PLANEX_VERSION)/" misc/planex.pc.in > $(DESTDIR)$(PREFIX)/lib/pkgconfig/planex.pc 2>/dev/null \
	  || echo "(pkgconfig dir absent — installed header + lib only)"

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/lib/libplanex.a \
	      $(DESTDIR)$(PREFIX)/include/planex/world.h \
	      $(DESTDIR)$(PREFIX)/lib/pkgconfig/planex.pc

# ============================================================
# The canonical tour (examples/world_counter.c, ADR-0097)
# ============================================================
ifeq ($(HAVE_FT),1)
EXAMPLES_PLUS_TYPE = $(EXAMPLES) $(EXAMPLES_TYPE)
else
EXAMPLES_PLUS_TYPE = $(EXAMPLES)
endif
ifeq ($(HAVE_GIO),1)
EXAMPLES_PLUS_TYPE += $(EXAMPLES_ACCESS)
endif

examples: $(addprefix $(BUILD)/,$(EXAMPLES_PLUS_TYPE))

$(BUILD)/world_counter: $(EX_DIR)/world_counter.c $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -o $@ $(EX_DIR)/world_counter.c $(CORE_OBJS) $(LDFLAGS)

# The pixel tour (ADR-0099): the raster + BMP writer, golden-pinned.
$(BUILD)/world_pixels: $(EX_DIR)/world_pixels.c $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -o $@ $(EX_DIR)/world_pixels.c $(CORE_OBJS) $(LDFLAGS)

run-world_pixels: $(BUILD)/world_pixels ; ./$(BUILD)/world_pixels

# The task board (a real application on the world kernel): objects,
# turns-as-drag, settlement, projection, the audit, save/load — a
# consumer of the whole public face, zero kernel changes. The
# scripted driver is golden-pinned; the interactive X11 driver is
# built where X11 exists.
$(BUILD)/board: $(EX_DIR)/board.c $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -o $@ $(EX_DIR)/board.c $(CORE_OBJS) $(LDFLAGS)

run-board: $(BUILD)/board ; ./$(BUILD)/board

# The world tour (ADR-0114): the world session end to end — create,
# a turn in flight, settlement, affordances — golden-pinned.
$(BUILD)/world_session: $(EX_DIR)/world_session.c $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -o $@ $(EX_DIR)/world_session.c $(CORE_OBJS) $(LDFLAGS)

run-world_session: $(BUILD)/world_session ; ./$(BUILD)/world_session

# The type tour (ADR-0128): FreeType + HarfBuzz behind the engine
# contract, golden-pinned. The font is committed (BSD-2-Clause);
# the tour is deterministic — a bitmap font's bytes are copied, not
# re-derived.
ifeq ($(HAVE_FT),1)
$(BUILD)/world_type: $(EX_DIR)/world_type.c $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $(FT_CFLAGS) -o $@ $(EX_DIR)/world_type.c $(CORE_OBJS) $(FT_LIBS) $(LDFLAGS)

run-world_type: $(BUILD)/world_type ; ./$(BUILD)/world_type
else
$(BUILD)/world_type:
	@echo "(no freetype2/harfbuzz: the type tour is skipped — cmake mirrors; ADR-0128)"
endif

# The access tour (ADR-0130): the semantics channel's AT-SPI2 bridge
# over GDBus — mapping tables, the discovery flow, and the read-back
# oracle. Runs under dbus-run-session (CI's smoke does exactly that).
ifeq ($(HAVE_GIO),1)
$(BUILD)/world_access: $(EX_DIR)/world_access.c $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $(GIO_CFLAGS) -o $@ $(EX_DIR)/world_access.c $(CORE_OBJS) $(GIO_LIBS) $(LDFLAGS)

run-world_access: $(BUILD)/world_access ; dbus-run-session -- ./$(BUILD)/world_access
else
$(BUILD)/world_access:
	@echo "(no gio-2.0: the access tour is skipped — cmake mirrors; ADR-0130)"
endif

# The win32 tour builds only under native Windows make (ADR-0112);
# elsewhere the sync-gated entry is inert (CMake's WIN32 branch and
# the CI windows runner are its builders and its verifiers).
ifeq ($(OS),Windows_NT)
win32-examples: $(addprefix $(BUILD)/,$(EXAMPLES_WIN32))
$(BUILD)/world_window_win32: $(EX_DIR)/world_window_win32.c $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -o $@ $(EX_DIR)/world_window_win32.c $(CORE_OBJS) -lgdi32 -luser32 $(LDFLAGS)
else
win32-examples:
	@echo "(win32 examples: skipped — not a Windows host; CI's windows runner builds and runs them)"
endif

# The cocoa tour builds only under macOS (ADR-0113); elsewhere the
# sync-gated entry is inert (CMake's APPLE branch and the CI macos
# runner are its builders and its verifiers). .m file: ObjC.
ifeq ($(shell uname),Darwin)
cocoa-examples: $(addprefix $(BUILD)/,$(EXAMPLES_COCOA))
$(BUILD)/world_window_cocoa: $(EX_DIR)/world_window_cocoa.m $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -x objective-c -I$(INC_DIR) -o $@ $(EX_DIR)/world_window_cocoa.m $(CORE_OBJS) -framework Cocoa $(LDFLAGS)
else
cocoa-examples:
	@echo "(cocoa examples: skipped — not a macOS host; CI's macos runner builds and runs them)"
endif

# The window tour builds only where X11 exists (ADR-0102).
ifeq ($(HAVE_X11),1)
$(BUILD)/world_window: $(EX_DIR)/world_window.c $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $(X11_CFLAGS) -o $@ $(EX_DIR)/world_window.c $(CORE_OBJS) $(X11_LIBS) $(LDFLAGS)

run-world_window: $(BUILD)/world_window ; ./$(BUILD)/world_window

# The density tour (ADR-0129): the delivery half at an explicit
# scale — MIT-SHM blits, damage-region updates, and a full
# read-back oracle (X11 + xext; under Xvfb in CI).
ifeq ($(HAVE_X11)$(HAVE_XEXT),11)
$(BUILD)/world_density: $(EX_DIR)/world_density.c $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) $(X11_CFLAGS) $(XEXT_CFLAGS) -o $@ $(EX_DIR)/world_density.c $(CORE_OBJS) $(X11_LIBS) $(XEXT_LIBS) $(LDFLAGS)

run-world_density: $(BUILD)/world_density ; ./$(BUILD)/world_density
else
$(BUILD)/world_density:
	@echo "(no X11+xext: the density tour is skipped — ADR-0129)"
endif

# The board's interactive driver (X11): click a checkbox to toggle,
# drag a task to move (a turn), u=undo, f=force, c=compact, s/l=
# save/load, p=BMP, q=quit.
$(BUILD)/board-interactive: $(EX_DIR)/board.c $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -DBOARD_X11 -I$(INC_DIR) $(X11_CFLAGS) -o $@ $(EX_DIR)/board.c $(CORE_OBJS) $(X11_LIBS) $(LDFLAGS)

run-board-interactive: $(BUILD)/board-interactive ; ./$(BUILD)/board-interactive --interactive
else
$(BUILD)/world_window:
	@echo "(no X11: the window tour is skipped — cmake mirrors via X11_FOUND; ADR-0102)"
endif

# ============================================================
# The law battery (ADR-0097 onward): one law per kernel claim (the
# census pairs the count — docs/reference/testing.md), printing ALL LAWS VERIFIED. `make test` runs the manifest — which
# since ADR-0098 names exactly this suite.
# ============================================================
test: $(TEST_WORLD)
	./$(TEST_WORLD)

test_world: $(TEST_WORLD)
	./$(TEST_WORLD)

# ============================================================
# The fuzz campaign (ADR-0101, ADR-0090's dual-driver shape):
# NOT in tests/MANIFEST by design — the manifest is the per-push
# battery; the campaign is the nightly trend gate. ITERS/SEED
# override on the command line (make fuzz_world ITERS=100000).
# ============================================================
FUZZ_WORLD = $(BUILD)/fuzz_world

fuzz_world: $(FUZZ_WORLD)
	./$(FUZZ_WORLD) $(SEED) $(ITERS)

$(FUZZ_WORLD): $(TST_DIR)/fuzz_world.c $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -DFUZZ_STANDALONE -DFUZZ_NO_LIBFUZZER \
	    -o $@ $(TST_DIR)/fuzz_world.c $(CORE_OBJS) $(LDFLAGS)

$(TEST_WORLD): $(TEST_WORLD_SRC) $(CORE_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -o $@ $(TEST_WORLD_SRC) $(CORE_OBJS) $(LDFLAGS)

# ============================================================
# The fault battery (ADR-0122): the kernel's objects compiled a
# second time with their allocation calls renamed to the suite's
# wrappers (a preprocessor seam — portable, no linker --wrap).
# NOT in tests/MANIFEST: its kernel objects are a second compile; the
# push CI runs it on the linux job (docs/reference/testing.md).
# ============================================================
FAULT_DIR  = $(BUILD)/fault
FAULT_DEFS = -Dmalloc=fault_malloc -Dcalloc=fault_calloc -Drealloc=fault_realloc
FAULT_OBJS = $(patsubst $(SRC_DIR)/%.c,$(FAULT_DIR)/%.o,$(CORE_SRCS))
FAULT_WORLD = $(BUILD)/fault_world

.PHONY: fault_world

$(FAULT_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(FAULT_DEFS) -I$(INC_DIR) -c $< -o $@

$(FAULT_WORLD): $(TST_DIR)/fault_world.c $(FAULT_OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -I$(INC_DIR) -o $@ $< $(FAULT_OBJS) $(LDFLAGS)

fault_world: $(FAULT_WORLD)
	./$(FAULT_WORLD)

# ============================================================
# Examples-as-regression-tests: the tour's stdout diffed against its
# golden .expected (timestamps and addresses normalized first).
# ============================================================
check-examples: examples
	@for ex in $(EXAMPLES_NO_X11); do \
	    if [ -f examples/$$ex.expected ]; then \
	        ./build/$$ex > /tmp/_px_actual_$$ 2>&1; \
	        sed -E 's/\bt=[0-9]+/t=TS/g; s/0x[0-9a-fA-F]+/0xADDR/g' examples/$$ex.expected > /tmp/_px_exp_$$; \
	        sed -E 's/\bt=[0-9]+/t=TS/g; s/0x[0-9a-fA-F]+/0xADDR/g' /tmp/_px_actual_$$ > /tmp/_px_act_norm_$$; \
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
	@if [ "$(HAVE_GIO)" = "1" ] && command -v dbus-run-session >/dev/null 2>&1; then \
	    for ex in $(EXAMPLES_ACCESS); do \
	        if [ -f examples/$$ex.expected ]; then \
	            dbus-run-session -- ./build/$$ex > /tmp/_px_acc_$$ 2>&1; \
	            if diff -q examples/$$ex.expected /tmp/_px_acc_$$ > /dev/null; then \
	                echo "[PASS] $$ex (the a11y bridge, golden-pinned)"; \
	            else \
	                echo "[FAIL] $$ex: output drift detected"; \
	                echo "--- expected ---"; cat examples/$$ex.expected; \
	                echo "--- actual ---"; cat /tmp/_px_acc_$$; \
	                rm -f /tmp/_px_acc_$$; \
	                exit 1; \
	            fi; \
	            rm -f /tmp/_px_acc_$$; \
	        fi; \
	    done; \
	elif [ "$(HAVE_GIO)" = "1" ]; then \
	    echo "[SKIP] access tour: gio present but no dbus-run-session (ADR-0130)"; \
	else \
	    echo "[SKIP] access tour: no gio-2.0 (ADR-0130)"; \
	fi
	@if [ "$(HAVE_FT)" = "1" ]; then \
	    for ex in $(EXAMPLES_TYPE); do \
	        if [ -f examples/$$ex.expected ]; then \
	            ./build/$$ex > /tmp/_px_type_$$ 2>&1; \
	            if diff -q examples/$$ex.expected /tmp/_px_type_$$ > /dev/null; then \
	                echo "[PASS] $$ex (a real engine, golden-pinned)"; \
	            else \
	                echo "[FAIL] $$ex: output drift detected"; \
	                echo "--- expected ---"; cat examples/$$ex.expected; \
	                echo "--- actual ---"; cat /tmp/_px_type_$$; \
	                rm -f /tmp/_px_type_$$; \
	                exit 1; \
	            fi; \
	            rm -f /tmp/_px_type_$$; \
	        fi; \
	    done; \
	else \
	    echo "[SKIP] type tour: freetype2/harfbuzz not found (ADR-0128)"; \
	fi

# ============================================================
# Gates (each one line: the script owns its own contract)
# ============================================================

check-compression:
	./scripts/compression_metric.sh --check

check-docs:
	./scripts/check_doc_freshness.sh --check
	./scripts/check_doc_freshness.sh --synthetic

check-build-sync:
	./scripts/check_build_sync.sh --check

check-essence:
	./scripts/check_essence_admission.sh --check
	./scripts/check_essence_admission.sh --synthetic

check-deprecation:
	./scripts/check_deprecation_registry.sh --check
	./scripts/check_deprecation_registry.sh --selftest

check-live-line:
	./scripts/check_live_line.sh --check
	./scripts/check_live_line.sh --synthetic

bump:
	./scripts/bump_version.sh $(LEVEL)

# ============================================================
# Coverage (ADR-0061 Phase 1; the union + the ratchet, ADR-0121) —
# the measure is the UNION of every stdout asset (the battery, the
# campaign with a fixed seed, the four stdout demos, the fault battery
# — one seamed object set, ADR-0122); the gate is a
# per-file ratchet against tests/coverage_floors.txt. Measure with
# `make coverage`; gate with `make check-coverage`.
# ============================================================
COV_DIR  = build-cov
# the union's objects carry the allocation seam (ADR-0122): the fault
# battery's counts and every other asset's share ONE object set
COV_CC   = $(CC) $(filter-out -O%,$(CFLAGS)) --coverage $(FAULT_DEFS) -I$(INC_DIR)
COV_PASS = $(COV_DIR)/alloc_passthrough.o
# The pass-through is not a kernel object: compiled WITHOUT the seam,
# or fault_malloc would call itself (a stack overflow, not a pass).
COV_CC_PLAIN = $(CC) $(filter-out -O%,$(CFLAGS)) --coverage -I$(INC_DIR)
COV_OBJS = $(patsubst $(SRC_DIR)/%.c,$(COV_DIR)/%.o,$(CORE_SRCS))
COV_SUITES = test_world fuzz_world
COV_DEMOS = $(EXAMPLES_NO_X11)
COV_BINS = $(addprefix $(COV_DIR)/,$(COV_SUITES) $(COV_DEMOS)) $(COV_DIR)/fault_world
COV_SEED ?= 12648430
COV_ITERS ?= 20000

.PHONY: coverage coverage-clean coverage-union check-coverage

coverage-clean:
	rm -rf $(COV_DIR)

$(COV_DIR):
	mkdir -p $(COV_DIR)/world

$(COV_DIR)/%.o: $(SRC_DIR)/%.c | $(COV_DIR)
	@mkdir -p $(@D)
	$(COV_CC) -c $< -o $@

$(COV_DIR)/fuzz_world: COV_DEFS = -DFUZZ_STANDALONE -DFUZZ_NO_LIBFUZZER

$(COV_DIR)/alloc_passthrough.o: $(TST_DIR)/alloc_passthrough.c | $(COV_DIR)
	$(COV_CC_PLAIN) -c $< -o $@

# the fault battery DEFINES the seam's names: compiled without it
$(COV_DIR)/fault_world: $(TST_DIR)/fault_world.c $(COV_OBJS) | $(COV_DIR)
	$(COV_CC_PLAIN) -o $@ $< $(COV_OBJS) $(LDFLAGS)

$(COV_DIR)/%: $(TST_DIR)/%.c $(COV_OBJS) $(COV_PASS) | $(COV_DIR)
	@mkdir -p $(@D)
	$(COV_CC) $(COV_DEFS) -o $@ $< $(COV_OBJS) $(COV_PASS) $(LDFLAGS)

$(COV_DIR)/%: $(EX_DIR)/%.c $(COV_OBJS) $(COV_PASS) | $(COV_DIR)
	@mkdir -p $(@D)
	$(COV_CC) $(COV_DEFS) -o $@ $< $(COV_OBJS) $(COV_PASS) $(LDFLAGS)

coverage-union: $(COV_BINS)

coverage: coverage-union
	@./scripts/coverage_union.sh --table

check-coverage: coverage-union
	@./scripts/check_coverage_floor.sh --check

# The include the header comment promised: every core object's .d,
# so an EDITED HEADER rebuilds its dependents. The promise was
# written and never kept — the stale-object symptom was absorbed as
# the house rule "rm -rf build after touching world_internal.h".
# The version-pin law (L5.69) caught it for real: a header restored
# by the mutation baseline rode a stale, mutant-baked object; with
# the include, the restore rebuilds like any other edit.
-include $(CORE_OBJS:.o=.d) $(COV_OBJS:.o=.d)

clean:
	rm -rf $(BUILD) $(COV_DIR)
