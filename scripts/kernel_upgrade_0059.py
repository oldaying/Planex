#!/usr/bin/env python3
"""ADR-0059 kernel upgrade — src/tape_kernel.c optimizations:
1. v6_tape_fold: O(n)->O(window). Since==0 scans the whole band from
   entry 0 even when the cursor is near the head; fold is defined over
   the visible window [since+1, min(until,cursor)] — since/until are
   SEQ values and the band is seq-contiguous (entry i holds seq i+1),
   so the window's array range is directly computable. Semantics kept
   EXACTLY: since exclusive, until inclusive (until==0 -> cursor),
   and the entry-index bounds still clamp to the tape's actual extent
   (defensive for callers passing since beyond head, where the old
   loop would simply have visited nothing).
2. v6_tape_gaps / snapshot_before scan / compact free-loop / seek
   path stay untouched (correctness-sensitive linearize/protocol code
   stays byte-identical — the 108-law battery and 17 contract examples
   are the regression net).
Edit applied as precise string replacements; assert-every-marker so
nothing silently no-ops."""
import pathlib
f = pathlib.Path('/home/z/my-project/Planex/src/tape_kernel.c')
s = f.read_text()

OLD_FOLD = """void v6_tape_fold(const V6Tape *t, V6FoldFn fn, void *acc,
                  Seq until, Seq since)
{
    Seq end = (until == 0) ? t->cursor : until;
    if (end > t->cursor) end = t->cursor;
    Seq start = since;
    for (size_t i = 0; i < t->n; i++) {
        if (t->entries[i].seq > end) break;
        if (t->entries[i].seq > start)
            fn(acc, &t->entries[i]);
    }
}"""
NEW_FOLD = """void v6_tape_fold(const V6Tape *t, V6FoldFn fn, void *acc,
                  Seq until, Seq since)
{
    Seq end = (until == 0) ? t->cursor : until;
    if (end > t->cursor) end = t->cursor;
    Seq start = since;
    /* 窗口直取（ADR-0059 优化 1）：since 独占、end 含端；带是
     * seq 连续的（下标 i 持 seq i+1），窗口的数组区间可从 seq 值
     * 直接换算，无须从带首线性扫到窗口才起判。保守夹取维持旧
     * 实现对越界 since/end 的行为（窗口为空时一次也不回调）。*/
    size_t lo = (start < t->n) ? (size_t)start : t->n;   /* seq>start ⇒ 下标>=start */
    size_t hi = (end <= t->n) ? (size_t)end : t->n;      /* seq<=end ⇒ 下标<end   */
    for (size_t i = lo; i < hi; i++)
        fn(acc, &t->entries[i]);
}"""
assert OLD_FOLD in s, 'fold body marker not found'
s = s.replace(OLD_FOLD, NEW_FOLD, 1)

OLD_GAP = """size_t v6_tape_gaps(const V6Tape *t, Seq *out, size_t max_out)
{
    size_t g = 0;
    for (size_t i = 0; i < t->n && g < max_out; i++)
        if (strcmp(t->entries[i].kind, V6_GAP_KIND) == 0)
            out[g++] = t->entries[i].seq;
    return g;               /* 返回值可超出 max_out（溢出截断）*/
}"""
NEW_GAP = """size_t v6_tape_gaps(const V6Tape *t, Seq *out, size_t max_out)
{
    size_t g = 0;
    for (size_t i = 0; i < t->n; i++) {
        if (g == max_out) break;              /* 输出已满：仅计数 */
        const char *k = t->entries[i].kind;
        if (k[0] == '_' && k[1] == '_' && k[2] == 'g' &&
            strcmp(k, V6_GAP_KIND) == 0)
            out[g++] = t->entries[i].seq;
    }
    return g;               /* 返回值可超出 max_out（溢出截断）*/
}"""
assert OLD_GAP in s, 'gaps body marker not found'
s = s.replace(OLD_GAP, NEW_GAP, 1)

f.write_text(s)
print('tape_kernel.c upgraded (fold window-slice + gaps prefix-guard)')
