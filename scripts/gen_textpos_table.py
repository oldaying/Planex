#!/usr/bin/env python3
"""Generate the grapheme-cluster-break tables from the Unicode data.

Reads (already-fetched, committed for provenance):
  tests/fixtures/GraphemeBreakProperty.txt   — the GCB properties
  tests/fixtures/emoji-data.txt              — Extended_Pictographic
  tests/fixtures/Scripts.txt                 — Script (the S set)
  tests/fixtures/IndicSyllabicCategory.txt   — Indic_Syllabic_Category
  tests/fixtures/DerivedCombiningClass.txt   — nonzero ccc
Writes:
  src/world/textpos_table.h — two sorted range tables + the version
  stamp. Regenerate after a Unicode data refresh:
    python3 scripts/gen_textpos_table.py

The GCB properties the pair rules need (UAX #29): CR, LF, Control,
Extend, ZWJ, Regional_Indicator, Prepend, SpacingMark, L, V, T, LV,
LVT, and Extended_Pictographic (from emoji-data).

The InCB (Indic_Conjunct_Break) values for GB9c are DERIVED per
UAX #44 (Unicode 16.0.0), which has no InCB data file of its own:

    S = [sc=Beng, sc=Deva, sc=Gujr, sc=Mlym, sc=Orya, sc=Telu]
    InCB = Linker    iff C in [S & Indic_Syllabic_Category=Virama]
    InCB = Consonant iff C in [S & Indic_Syllabic_Category=Consonant]
    InCB = Extend    iff C in [ [gcb=Extend - ccc=0] | gcb=ZWJ
                                - InCB=Linker - InCB=Consonant ]
                              - [U+200C]

The two tables are disjoint concerns: no codepoint carries both a
GCB property and Extended_Pictographic in this data (the generator
asserts it — one binary-search row per codepoint answers the pair
rules).
"""
import re
import sys
import pathlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = ROOT / "src" / "world" / "textpos_table.h"

# the kernel's property ids (order fixed: the enum in src/world/textpos.c)
PROPS = ["CR", "LF", "Control", "Extend", "ZWJ", "Regional_Indicator",
         "Prepend", "SpacingMark", "L", "V", "T", "LV", "LVT",
         "Extended_Pictographic"]
PID = {p: i for i, p in enumerate(PROPS)}

# the InCB values (ids fixed by the same enum)
INCB = {"Consonant": 1, "Linker": 2, "Extend": 3}
# the S set of UAX #44, by Scripts.txt's full names (the recipe's
# short codes sc=Beng sc=Deva sc=Gujr sc=Mlym sc=Orya sc=Telu)
S_SCRIPTS = {"Bengali", "Devanagari", "Gujarati", "Malayalam",
             "Oriya", "Telugu"}

RANGE = re.compile(r"^([0-9A-F]+)\.\.([0-9A-F]+)\s*;\s*([\w =]+)")
SINGLE = re.compile(r"^([0-9A-F]+)\s*;\s*([\w =]+)")


def parse(path, want=None):
    """rows of (lo, hi, value) for the requested property values."""
    out = []
    for line in pathlib.Path(path).read_text(encoding="utf-8").splitlines():
        line = line.split("#", 1)[0].strip()
        m = RANGE.match(line) or SINGLE.match(line)
        if not m:
            continue
        if RANGE.match(line):
            lo, hi, v = int(m.group(1), 16), int(m.group(2), 16), \
                m.group(3).strip()
        else:
            lo = hi = int(m.group(1), 16)
            v = m.group(2).strip()
        if want is not None and v not in want:
            continue
        out.append((lo, hi, v))
    return out


def version_of(path):
    head = pathlib.Path(path).read_text(encoding="utf-8").splitlines()[:8]
    date = "?"
    for line in head:
        if "Date:" in line:
            date = line.split("Date:")[1].strip().rstrip("GMT").strip()
    for line in head:
        m = re.search(r"[-.](\d+\.\d+\.\d+)\.txt", line)
        if m:
            return m.group(1), date
    return "?", date


def expand(rows):
    """rows of (lo, hi, v) -> dict codepoint -> value."""
    out = {}
    for lo, hi, v in rows:
        for c in range(lo, hi + 1):
            out[c] = v
    return out


def collapse(codes_of_value, order):
    """dict value -> set(codepoints) -> merged sorted ranges."""
    table = []
    for v in order:
        cs = sorted(codes_of_value.get(v, set()))
        i = 0
        while i < len(cs):
            lo = hi = cs[i]
            while i + 1 < len(cs) and cs[i + 1] == hi + 1:
                i += 1
                hi = cs[i]
            table.append((lo, hi, v))
            i += 1
    return table


def main():
    fx = ROOT / "tests" / "fixtures"
    gbp = fx / "GraphemeBreakProperty.txt"
    ed = fx / "emoji-data.txt"
    scripts = fx / "Scripts.txt"
    insc = fx / "IndicSyllabicCategory.txt"
    ccc = fx / "DerivedCombiningClass.txt"

    ver, date = version_of(gbp)

    # ---- the GCB pair-rule table ----
    rows = parse(gbp, set(PROPS) - {"Extended_Pictographic"})
    rows += parse(ed, {"Extended_Pictographic"})
    gcb_map = expand(rows)          # cp -> property NAME
    by_prop = {}
    for c, v in gcb_map.items():
        by_prop.setdefault(v, set()).add(c)
    # the disjointness the binary search relies on
    ext = by_prop.get("Extended_Pictographic", set())
    other = set()
    for v, cs in by_prop.items():
        if v != "Extended_Pictographic":
            other |= cs
    assert not (ext & other), \
        "a codepoint carries both a GCB property and ExtPictographic"
    by_id = {PID[v]: cs for v, cs in by_prop.items()}
    # flat rows sorted by codepoint (the binary search's contract:
    # one row may answer any codepoint), then adjacent-equal merges
    k_gcb = sorted((c, c, p) for p, cs in by_id.items() for c in cs)
    merged = []
    for lo, hi, p in k_gcb:
        if merged and merged[-1][2] == p and lo == merged[-1][1] + 1:
            merged[-1] = (merged[-1][0], hi, p)
        else:
            merged.append((lo, hi, p))
    k_gcb = merged

    # ---- the InCB derivation (UAX #44, Unicode 16.0.0) ----
    script_map = expand(parse(scripts))            # cp -> script
    insc_map = expand(parse(insc))                 # cp -> InSC value
    ccc_set = set(expand(parse(ccc)).keys())       # ccc != 0

    linker = {c for c, v in insc_map.items() if v == "Virama"
              and script_map.get(c) in S_SCRIPTS}
    consonant = {c for c, v in insc_map.items() if v == "Consonant"
                and script_map.get(c) in S_SCRIPTS}
    gcb_extend = by_prop.get("Extend", set())
    gcb_zwj = by_prop.get("ZWJ", set())
    incb_extend = ((gcb_extend & ccc_set) | gcb_zwj) \
        - linker - consonant - {0x200C}
    # flat rows sorted by codepoint, same contract as k_gcb
    k_incb = sorted(
        [(c, c, INCB[v]) for v, cs in
         (("Consonant", consonant), ("Linker", linker),
          ("Extend", incb_extend)) for c in cs])
    merged = []
    for lo, hi, v in k_incb:
        if merged and merged[-1][2] == v and lo == merged[-1][1] + 1:
            merged[-1] = (merged[-1][0], hi, v)
        else:
            merged.append((lo, hi, v))
    k_incb = merged

    lines = [
        "/* textpos_table.h — the Grapheme_Cluster_Break tables,",
        " * GENERATED from the Unicode data (do not edit by hand):",
        f" *   GraphemeBreakProperty-{ver}.txt (Date: {date})",
        f" *   emoji-data (Extended_Pictographic), Scripts,",
        f" *   IndicSyllabicCategory, DerivedCombiningClass — all",
        " *   committed at tests/fixtures/ for provenance. The InCB",
        " *   values are DERIVED per UAX #44 (Unicode 16.0.0 has no",
        " *   InCB data file): the S set, InSC=Virama -> Linker,",
        " *   InSC=Consonant -> Consonant, [gcb=Extend - ccc=0] |",
        " *   gcb=ZWJ minus those minus U+200C -> Extend.",
        " *   Regenerate with scripts/gen_textpos_table.py. The",
        " *   version stamp is the kernel's claim about its own data;",
        " *   a new Unicode refresh is a deliberate commit.",
        " */",
        "#ifndef PLANEX_TEXTPOS_TABLE_H",
        "#define PLANEX_TEXTPOS_TABLE_H",
        "",
        "/* the range row: codepoints [lo, hi] carry property p */",
        "typedef struct {",
        "    unsigned int lo, hi, p;",
        "} world__gcb_row;",
        "",
        f"#define WORLD_GCB_VERSION \"{ver}\"",
        "",
        "/* the GCB pair-rule properties (GB3-GB13; the ids are the",
        " * enum in textpos.c). One row per codepoint: no codepoint",
        " * carries two of these values in the data. */",
        f"static const world__gcb_row k_gcb[{len(k_gcb)}] = {{",
    ]
    for i, (lo, hi, p) in enumerate(k_gcb):
        comma = "," if i != len(k_gcb) - 1 else ""
        lines.append(f"    {{0x{lo:X}, 0x{hi:X}, {p}}}{comma}")
    lines += [
        "};",
        "",
        "/* the InCB values for GB9c (1=Consonant, 2=Linker, 3=Extend;",
        " * derived per UAX #44 as above). */",
        f"static const world__gcb_row k_incb[{len(k_incb)}] = {{",
    ]
    for i, (lo, hi, v) in enumerate(k_incb):
        comma = "," if i != len(k_incb) - 1 else ""
        lines.append(f"    {{0x{lo:X}, 0x{hi:X}, {v}}}{comma}")
    lines += ["};", "", "#endif /* PLANEX_TEXTPOS_TABLE_H */", ""]
    OUT.write_text("\n".join(lines), encoding="utf-8")
    print(f"gcb table: {len(k_gcb)} ranges; "
          f"incb: {len(k_incb)} (C={len(consonant)} L={len(linker)} "
          f"E={len(incb_extend)} codepoints), Unicode {ver}")


if __name__ == "__main__":
    sys.exit(main())
