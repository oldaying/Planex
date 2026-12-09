# conv/tape/c — 隔离区本地构建（刻意不接 Planex 根构建/根 CI）
# 根构建不感知本目录；这是 ADR-0035 Decision 8c 的隔离纪律：
# C 腿是证据腿（部署语言的定律成立性 + 物理契约数字），
# 不是 shipping 代码。任何 shipping 变更须自带引用实测证据的 ADR。

CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -Wpedantic -g -O2
BIN     := tape_tests tape_bench tape_e2

.PHONY: all clean run

all: $(BIN)

tape_tests: tape_kernel.c tape_tests.c tape_kernel.h
	$(CC) $(CFLAGS) -o $@ tape_kernel.c tape_tests.c

tape_bench: tape_kernel.c tape_bench.c tape_kernel.h
	$(CC) $(CFLAGS) -o $@ tape_kernel.c tape_bench.c

tape_e2: tape_kernel.c tape_e2.c tape_kernel.h
	$(CC) $(CFLAGS) -o $@ tape_kernel.c tape_e2.c

run: all
	./tape_tests
	./tape_bench

clean:
	rm -f $(BIN) *.o
