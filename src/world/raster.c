/*
 * raster.c — the world kernel's pixel channel (ADR-0099): law L5's
 * display projection, the first pixel path since ADR-0098 retired
 * the legacy backends to the archive tag.
 *
 * THE CHANNEL LAW. The raster renders the SAME committed frame the
 * canonical serializer serializes: one walk over the frame's flat
 * node array (preorder == paint order), no second tree, no payload
 * parsing, no state of its own. Pixels are a projection of the
 * ledger's last present.frame entry — never a mutation, never a
 * second truth source (the no-drift law's structural form: there is
 * no second render path to drift).
 *
 * WHAT THE CHANNEL RENDERS (v1's declared-visuals law): it invents
 * nothing. A node paints a box iff it declared a rect; the box's
 * color is the node's "bg" flag (default white #FFFFFF). A node
 * paints text iff it declared BOTH a rect and text; the glyph color
 * is the "fg" flag (default black #000000), the face is the 8x16
 * bitmap font (public-domain console glyphs, ported from the
 * archived font.c at tag legacy-band-kernel-2026-12-28 — a
 * deliberate port, not an inheritance: the archived file's font
 * data is byte-identical, the drawing law is world's own). Text is
 * clipped to the node's own rect and to the raster. The canvas
 * clears to the root's "bg" flag (default white). Tree order is
 * paint order: later nodes paint over earlier ones — the same rule
 * world_hit applies to ties.
 *
 * Colors parse as "#RRGGBB" (six hex digits, case-insensitive); an
 * unparseable color is treated as absent (the declared default
 * applies) — never a guess.
 *
 * Determinism: no wall time, no addresses, no uninitialized bytes
 * anywhere in the path; the same frame always renders to the same
 * pixels, and the same raster always writes the same BMP bytes
 * (the battery pins both; the BMP carries no timestamps — its 54
 * fixed header bytes are a pure function of the pixel array).
 *
 * Lineage: the framebuffer-as-closure idea (render = a projection
 * of the declared structure) is the repo's own Stage-1 fb.c; the
 * paint-order rule is the classic immediat… retained-order
 * compromise every retained toolkit makes explicit (X11 stacking
 * order, CSS paint order); the one-walk law is Genera's single
 * output recorder (Symbolics, 1986) — the same bytes, every
 * channel.
 */
#include "world_internal.h"

#include <limits.h>
#include <string.h>
#include <stdint.h>
#include <stdio.h>

/* ================= the 8x16 face (ported, public domain) ==========
 * 95 printable ASCII glyphs (32..126), 16 bytes each, one byte per
 * row, MSB = leftmost pixel. Byte-identical to the archived
 * src/present/font.c table (public domain, adapted from classic
 * 8x16 console fonts) — the archive tag is the provenance record. */
static const unsigned char k_font8x16[95][16] = {
    /* 32 ' ' */
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    /* 33 '!' */
    {0x00,0x18,0x3C,0x3C,0x3C,0x18,0x18,0x00,0x18,0x18,0x00,0x00,0x00,0x00,0x00,0x00},
    /* 34 '"' */
    {0x00,0x66,0x66,0x66,0x24,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    /* 35 '#' */
    {0x00,0x36,0x36,0x7F,0x7F,0x36,0x36,0x7F,0x7F,0x36,0x36,0x00,0x00,0x00,0x00,0x00},
    /* 36 '$' */
    {0x00,0x0C,0x0C,0x3E,0x7F,0x03,0x03,0x3E,0x7F,0x03,0x03,0x00,0x00,0x00,0x00,0x00},
    /* 37 '%' */
    {0x00,0x60,0x60,0x60,0x30,0x30,0x0C,0x0C,0x06,0x06,0x03,0x03,0x00,0x00,0x00,0x00},
    /* 38 '&' */
    {0x00,0x38,0x6C,0x6C,0x38,0x76,0x7E,0x66,0x66,0x7E,0x76,0x00,0x00,0x00,0x00,0x00},
    /* 39 ''' */
    {0x00,0x0C,0x0C,0x0C,0x06,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    /* 40 '(' */
    {0x00,0x18,0x30,0x60,0x60,0x60,0x60,0x60,0x60,0x30,0x18,0x00,0x00,0x00,0x00,0x00},
    /* 41 ')' */
    {0x00,0x18,0x0C,0x06,0x06,0x06,0x06,0x06,0x06,0x0C,0x18,0x00,0x00,0x00,0x00,0x00},
    /* 42 '*' */
    {0x00,0x00,0x00,0x00,0x18,0x3C,0x7E,0xFF,0x7E,0x3C,0x18,0x00,0x00,0x00,0x00,0x00},
    /* 43 '+' */
    {0x00,0x00,0x00,0x00,0x18,0x18,0x18,0xFF,0x18,0x18,0x18,0x00,0x00,0x00,0x00,0x00},
    /* 44 ',' */
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x18,0x30,0x30,0x00,0x00},
    /* 45 '-' */
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    /* 46 '.' */
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x18,0x00,0x00,0x00},
    /* 47 '/' */
    {0x00,0x00,0x00,0x03,0x06,0x0C,0x18,0x30,0x60,0xC0,0x80,0x00,0x00,0x00,0x00,0x00},
    /* 48 '0' */
    {0x00,0x3C,0x66,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0x66,0x3C,0x00,0x00,0x00,0x00},
    /* 49 '1' */
    {0x00,0x18,0x78,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x7E,0x00,0x00,0x00,0x00},
    /* 50 '2' */
    {0x00,0x3C,0x66,0xC3,0x03,0x06,0x0C,0x18,0x30,0x60,0xFF,0x7E,0x00,0x00,0x00,0x00},
    /* 51 '3' */
    {0x00,0x7E,0xC3,0x03,0x03,0x06,0x1C,0x06,0x03,0x03,0xC3,0x7E,0x00,0x00,0x00,0x00},
    /* 52 '4' */
    {0x00,0x06,0x0E,0x1E,0x36,0x66,0x66,0xFF,0x06,0x06,0x06,0x06,0x00,0x00,0x00,0x00},
    /* 53 '5' */
    {0x00,0xFF,0xC0,0xC0,0xC0,0xFC,0x06,0x03,0x03,0xC3,0x66,0x3C,0x00,0x00,0x00,0x00},
    /* 54 '6' */
    {0x00,0x3C,0x66,0xC0,0xC0,0xC0,0xFC,0xC3,0xC3,0xC3,0x66,0x3C,0x00,0x00,0x00,0x00},
    /* 55 '7' */
    {0x00,0xFF,0x03,0x03,0x06,0x0C,0x18,0x30,0x30,0x30,0x30,0x30,0x00,0x00,0x00,0x00},
    /* 56 '8' */
    {0x00,0x3C,0x66,0xC3,0xC3,0x66,0x3C,0x66,0xC3,0xC3,0x66,0x3C,0x00,0x00,0x00,0x00},
    /* 57 '9' */
    {0x00,0x3C,0x66,0xC3,0xC3,0xC3,0x7F,0x03,0x03,0x03,0x66,0x3C,0x00,0x00,0x00,0x00},
    /* 58 ':' */
    {0x00,0x00,0x00,0x00,0x18,0x18,0x00,0x00,0x00,0x18,0x18,0x00,0x00,0x00,0x00,0x00},
    /* 59 ';' */
    {0x00,0x00,0x00,0x00,0x18,0x18,0x00,0x00,0x00,0x18,0x18,0x30,0x00,0x00,0x00,0x00},
    /* 60 '<' */
    {0x00,0x00,0x0C,0x18,0x30,0x60,0xC0,0x60,0x30,0x18,0x0C,0x00,0x00,0x00,0x00,0x00},
    /* 61 '=' */
    {0x00,0x00,0x00,0x00,0x00,0xFF,0x00,0x00,0xFF,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    /* 62 '>' */
    {0x00,0x00,0xC0,0x60,0x30,0x18,0x0C,0x18,0x30,0x60,0xC0,0x00,0x00,0x00,0x00,0x00},
    /* 63 '?' */
    {0x00,0x3C,0x66,0xC3,0x03,0x06,0x0C,0x18,0x18,0x00,0x18,0x18,0x00,0x00,0x00,0x00},
    /* 64 '@' */
    {0x00,0x7E,0xC3,0xC3,0xDB,0xDB,0xDB,0xDB,0xC0,0xC0,0xC0,0x7E,0x00,0x00,0x00,0x00},
    /* 65 'A' */
    {0x00,0x18,0x3C,0x66,0x66,0xC3,0xC3,0xFF,0xC3,0xC3,0xC3,0xC3,0x00,0x00,0x00,0x00},
    /* 66 'B' */
    {0x00,0xFC,0x66,0x66,0x66,0x66,0x7C,0x66,0x66,0x66,0x66,0xFC,0x00,0x00,0x00,0x00},
    /* 67 'C' */
    {0x00,0x3C,0x66,0xC3,0xC0,0xC0,0xC0,0xC0,0xC0,0xC3,0x66,0x3C,0x00,0x00,0x00,0x00},
    /* 68 'D' */
    {0x00,0xF8,0x6C,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x6C,0xF8,0x00,0x00,0x00,0x00},
    /* 69 'E' */
    {0x00,0xFF,0x66,0x62,0x68,0x78,0x68,0x60,0x60,0x62,0x66,0xFF,0x00,0x00,0x00,0x00},
    /* 70 'F' */
    {0x00,0xFF,0x66,0x62,0x68,0x78,0x68,0x60,0x60,0x60,0x60,0xF0,0x00,0x00,0x00,0x00},
    /* 71 'G' */
    {0x00,0x3C,0x66,0xC3,0xC0,0xC0,0xC0,0xDF,0xC3,0xC3,0x66,0x3C,0x00,0x00,0x00,0x00},
    /* 72 'H' */
    {0x00,0xC3,0xC3,0xC3,0xC3,0xC3,0xFF,0xC3,0xC3,0xC3,0xC3,0xC3,0x00,0x00,0x00,0x00},
    /* 73 'I' */
    {0x00,0x3C,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x3C,0x00,0x00,0x00,0x00},
    /* 74 'J' */
    {0x00,0x1E,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0xCC,0xCC,0x78,0x30,0x00,0x00,0x00,0x00},
    /* 75 'K' */
    {0x00,0xC3,0xC6,0xCC,0xD8,0xF0,0xF0,0xD8,0xCC,0xC6,0xC3,0xC3,0x00,0x00,0x00,0x00},
    /* 76 'L' */
    {0x00,0xF0,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x62,0x66,0xFF,0x00,0x00,0x00,0x00},
    /* 77 'M' */
    {0x00,0xC3,0xC3,0xC3,0xDB,0xDB,0xFF,0xFF,0xC3,0xC3,0xC3,0xC3,0x00,0x00,0x00,0x00},
    /* 78 'N' */
    {0x00,0xC3,0xC3,0xE7,0xE7,0xFF,0xDB,0xDB,0xC3,0xC3,0xC3,0xC3,0x00,0x00,0x00,0x00},
    /* 79 'O' */
    {0x00,0x3C,0x66,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0x66,0x3C,0x00,0x00,0x00,0x00},
    /* 80 'P' */
    {0x00,0xFC,0x66,0x66,0x66,0x66,0x7C,0x60,0x60,0x60,0x60,0xF0,0x00,0x00,0x00,0x00},
    /* 81 'Q' */
    {0x00,0x3C,0x66,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0x66,0x3C,0x18,0x0C,0x00,0x00},
    /* 82 'R' */
    {0x00,0xFC,0x66,0x66,0x66,0x66,0x7C,0x6C,0x66,0x66,0x66,0xE3,0x00,0x00,0x00,0x00},
    /* 83 'S' */
    {0x00,0x3C,0x66,0xC3,0xC0,0x60,0x3C,0x06,0x03,0xC3,0x66,0x3C,0x00,0x00,0x00,0x00},
    /* 84 'T' */
    {0x00,0xFF,0xDB,0x99,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x3C,0x00,0x00,0x00,0x00},
    /* 85 'U' */
    {0x00,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0x66,0x3C,0x00,0x00,0x00,0x00},
    /* 86 'V' */
    {0x00,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0x66,0x66,0x3C,0x18,0x00,0x00,0x00,0x00},
    /* 87 'W' */
    {0x00,0xC3,0xC3,0xC3,0xC3,0xC3,0xDB,0xDB,0xFF,0xFF,0xC3,0xC3,0x00,0x00,0x00,0x00},
    /* 88 'X' */
    {0x00,0xC3,0xC3,0x66,0x66,0x3C,0x18,0x3C,0x66,0x66,0xC3,0xC3,0x00,0x00,0x00,0x00},
    /* 89 'Y' */
    {0x00,0xC3,0xC3,0x66,0x66,0x3C,0x18,0x18,0x18,0x18,0x18,0x3C,0x00,0x00,0x00,0x00},
    /* 90 'Z' */
    {0x00,0xFF,0xC3,0x03,0x06,0x0C,0x18,0x30,0x60,0xC0,0xC3,0xFF,0x00,0x00,0x00,0x00},
    /* 91 '[' */
    {0x00,0x3C,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x3C,0x00,0x00,0x00,0x00},
    /* 92 '\' */
    {0x00,0x00,0x00,0x80,0xC0,0x60,0x30,0x18,0x0C,0x06,0x03,0x00,0x00,0x00,0x00,0x00},
    /* 93 ']' */
    {0x00,0x3C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x3C,0x00,0x00,0x00,0x00},
    /* 94 '^' */
    {0x00,0x18,0x3C,0x66,0xC3,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    /* 95 '_' */
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0x00,0x00,0x00,0x00},
    /* 96 '`' */
    {0x00,0x30,0x18,0x0C,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    /* 97 'a' */
    {0x00,0x00,0x00,0x00,0x3C,0x06,0x3E,0x66,0x66,0x66,0x66,0x3E,0x00,0x00,0x00,0x00},
    /* 98 'b' */
    {0x00,0xC0,0xC0,0xC0,0xFC,0xC6,0xC3,0xC3,0xC3,0xC3,0xC6,0xFC,0x00,0x00,0x00,0x00},
    /* 99 'c' */
    {0x00,0x00,0x00,0x00,0x3C,0x66,0xC0,0xC0,0xC0,0xC0,0x66,0x3C,0x00,0x00,0x00,0x00},
    /* 100 'd' */
    {0x00,0x06,0x06,0x06,0x3E,0x66,0xC3,0xC3,0xC3,0xC3,0x66,0x3E,0x00,0x00,0x00,0x00},
    /* 101 'e' */
    {0x00,0x00,0x00,0x00,0x3C,0x66,0xC3,0xFF,0xC0,0xC0,0x66,0x3C,0x00,0x00,0x00,0x00},
    /* 102 'f' */
    {0x00,0x0E,0x1B,0x18,0x18,0x7E,0x18,0x18,0x18,0x18,0x18,0x18,0x00,0x00,0x00,0x00},
    /* 103 'g' */
    {0x00,0x00,0x00,0x00,0x3E,0x66,0x66,0x66,0x3E,0x06,0x06,0x3C,0x60,0x60,0x3C,0x00},
    /* 104 'h' */
    {0x00,0xC0,0xC0,0xC0,0xDC,0xE6,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0x00,0x00,0x00,0x00},
    /* 105 'i' */
    {0x00,0x18,0x18,0x00,0x38,0x18,0x18,0x18,0x18,0x18,0x18,0x3C,0x00,0x00,0x00,0x00},
    /* 106 'j' */
    {0x00,0x0C,0x0C,0x00,0x1C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0xCC,0xCC,0x78,0x00},
    /* 107 'k' */
    {0x00,0xC0,0xC0,0xC0,0xC6,0xCC,0xD8,0xF0,0xD8,0xCC,0xC6,0xC3,0x00,0x00,0x00,0x00},
    /* 108 'l' */
    {0x00,0x38,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x3C,0x00,0x00,0x00,0x00},
    /* 109 'm' */
    {0x00,0x00,0x00,0x00,0xEC,0xFE,0xDB,0xDB,0xDB,0xDB,0xC3,0xC3,0x00,0x00,0x00,0x00},
    /* 110 'n' */
    {0x00,0x00,0x00,0x00,0xFC,0x66,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0x00,0x00,0x00,0x00},
    /* 111 'o' */
    {0x00,0x00,0x00,0x00,0x3C,0x66,0xC3,0xC3,0xC3,0xC3,0x66,0x3C,0x00,0x00,0x00,0x00},
    /* 112 'p' */
    {0x00,0x00,0x00,0x00,0xFC,0x66,0x66,0x66,0x7C,0x60,0x60,0x60,0x60,0xF0,0x00,0x00},
    /* 113 'q' */
    {0x00,0x00,0x00,0x00,0x3E,0x66,0x66,0x66,0x3E,0x06,0x06,0x06,0x06,0x1E,0x00,0x00},
    /* 114 'r' */
    {0x00,0x00,0x00,0x00,0xFC,0x66,0x60,0x60,0x60,0x60,0x60,0xF0,0x00,0x00,0x00,0x00},
    /* 115 's' */
    {0x00,0x00,0x00,0x00,0x3C,0x66,0xC0,0x3C,0x06,0x03,0x66,0x3C,0x00,0x00,0x00,0x00},
    /* 116 't' */
    {0x00,0x18,0x18,0x18,0x7E,0x18,0x18,0x18,0x18,0x18,0x1B,0x0E,0x00,0x00,0x00,0x00},
    /* 117 'u' */
    {0x00,0x00,0x00,0x00,0xC3,0xC3,0xC3,0xC3,0xC3,0xC3,0x66,0x3C,0x00,0x00,0x00,0x00},
    /* 118 'v' */
    {0x00,0x00,0x00,0x00,0xC3,0xC3,0xC3,0xC3,0xC3,0x66,0x3C,0x18,0x00,0x00,0x00,0x00},
    /* 119 'w' */
    {0x00,0x00,0x00,0x00,0xC3,0xC3,0xDB,0xDB,0xFF,0xFF,0x66,0x66,0x00,0x00,0x00,0x00},
    /* 120 'x' */
    {0x00,0x00,0x00,0x00,0xC3,0x66,0x3C,0x18,0x18,0x3C,0x66,0xC3,0x00,0x00,0x00,0x00},
    /* 121 'y' */
    {0x00,0x00,0x00,0x00,0xC3,0xC3,0xC3,0xC3,0x66,0x3E,0x06,0x06,0x06,0x3C,0x00,0x00},
    /* 122 'z' */
    {0x00,0x00,0x00,0x00,0xFF,0x03,0x06,0x0C,0x18,0x30,0x60,0xFF,0x00,0x00,0x00,0x00},
    /* 123 '{' */
    {0x00,0x0E,0x18,0x18,0x18,0x70,0x18,0x18,0x18,0x18,0x18,0x0E,0x00,0x00,0x00,0x00},
    /* 124 '|' */
    {0x00,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18},
    /* 125 '}' */
    {0x00,0x70,0x18,0x18,0x18,0x0E,0x18,0x18,0x18,0x18,0x18,0x70,0x00,0x00,0x00,0x00},
    /* 126 '~' */
    {0x00,0x00,0x00,0x00,0x00,0x00,0x33,0x66,0xCC,0x66,0x33,0x00,0x00,0x00,0x00,0x00},
};

/* ================= color parsing ================================== */

static int hexval(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* "#RRGGBB" -> 0x00RRGGBB; anything else (NULL, wrong shape, bad
 * digit) returns fallback. A color the channel cannot parse is a
 * color the channel was not given — it does not guess. */
static uint32_t parse_color(const char *s, uint32_t fallback)
{
    int d[6];
    int i;
    if (!s || s[0] != '#') return fallback;
    for (i = 0; i < 6; i++) {
        if (!s[1 + i]) return fallback;
        d[i] = hexval(s[1 + i]);
        if (d[i] < 0) return fallback;
    }
    if (s[7]) return fallback;
    return ((uint32_t)(d[0] * 16 + d[1]) << 16) |
           ((uint32_t)(d[2] * 16 + d[3]) << 8)  |
           (uint32_t)(d[4] * 16 + d[5]);
}

/* a node's flag value, or NULL when the flag is absent */
static const char *node_flag_get(const world_node *n, const char *key)
{
    int i;
    for (i = 0; i < n->nflags; i++)
        if (strcmp(n->flag_keys[i], key) == 0)
            return n->flag_vals[i];
    return NULL;
}

static uint32_t node_bg(const world_node *n, uint32_t fallback)
{
    return parse_color(node_flag_get(n, "bg"), fallback);
}

/* ================= the raster ===================================== */

struct world_raster {
    int      w, h;               /* DEVICE pixels (ADR-0125): the
                                  * raster is the screen's half; the
                                  * tree's geometry stays LOGICAL,
                                  * and every geometric edge maps
                                  * through the scale below */
    uint32_t *px;    /* w*h pixels, 0x00RRGGBB, row-major, top-down */
    int      snum, sden;          /* the explicit scale, num/den
                                   * (Wayland's fractional scale is
                                   * n/120; Apple and Windows ship
                                   * 1, 2, 3 and 1.25/1.5) */
    double   s;                   /* (double)snum/sden, computed
                                   * once — the ONLY place the
                                   * channel divides */
    /* the transient clip (ADR-0106): render_region narrows every
     * write to a sub-rectangle for the duration of one call; the
     * full render sets it to the whole raster. Not state between
     * calls — the raster's persistent truth is just the pixels. */
    int      cx0, cy0, cx1, cy1;
    /* the frugality probe (ADR-0110): how many nodes the last walk
     * VISITED. Observability for the culling law (the battery and
     * profilers read it); not render state. */
    int      walked;
    /* the text engine (ADR-0127): the consumer's injected contract,
     * attached by world_raster_set_engine — NULL is the built-in
     * 8x16 face. The scratches below are DERIVED artifacts: they
     * exist only while an engine is attached (the glyph array the
     * kernel hands shape, the a8 the kernel hands rasterize), and
     * detach frees them — the raster keeps no residue. The engine
     * never enters the ledger; the walk, the cull, world_hit and
     * the damage box do not move. */
    const world_text_engine *eng;
    world_glyph    *glyphs;    /* WORLD_ENGINE_GLYPHS_MAX entries */
    unsigned char  *a8;        /* INK_MAX^2, stride INK_MAX */
};

static world_raster *raster_new_scaled(int width, int height,
                                       int num, int den);

world_raster *world_raster_new(int width, int height)
{
    return raster_new_scaled(width, height, 1, 1);
}

/* ADR-0125: the raster at an EXPLICIT scale — num/den, both > 0
 * (anything else is a refused construction, NULL). The pixels are
 * DEVICE pixels; the tree's rects, the text anchors, the damage box
 * all stay LOGICAL, and every edge maps by ceil(edge * s) — the
 * containment law SCALED, so a 1/1 scaled raster is byte-identical
 * to the classic one (the degeneracy law) and two logical rects
 * that share an edge paint abutting device ranges at ANY scale
 * (ceil is monotone: the shared edge maps to the shared boundary). */
world_raster *world_raster_new_scaled(int width, int height,
                                      int num, int den)
{
    return raster_new_scaled(width, height, num, den);
}

static world_raster *raster_new_scaled(int width, int height,
                                      int num, int den)
{
    world_raster *r;
    size_t n, i;
    if (width < 1 || height < 1) return NULL;
    if (num < 1 || den < 1) return NULL;
    if ((size_t)width > SIZE_MAX / sizeof(uint32_t) / (size_t)height)
        return NULL;
    r = (world_raster *)malloc(sizeof(*r));
    if (!r) return NULL;
    n = (size_t)width * (size_t)height;
    r->px = (uint32_t *)malloc(n * sizeof(uint32_t));
    if (!r->px) { free(r); return NULL; }
    r->w = width;
    r->h = height;
    r->snum = num;
    r->sden = den;
    r->s = (double)num / (double)den;
    r->cx0 = 0; r->cy0 = 0;
    r->cx1 = width; r->cy1 = height;
    r->walked = 0;
    r->eng = NULL; r->glyphs = NULL; r->a8 = NULL;
    for (i = 0; i < n; i++) r->px[i] = 0x00FFFFFFu;  /* white: the
        unrendered canvas IS a declared default, not garbage */
    return r;
}

void world_raster_free(world_raster *r)
{
    if (!r) return;
    free(r->px);
    free(r->glyphs);               /* the derived scratch (ADR-0127) */
    free(r->a8);
    free(r);
}

int world_raster_width(const world_raster *r)  { return r ? r->w : 0; }
int world_raster_height(const world_raster *r) { return r ? r->h : 0; }

void world_raster_scale(const world_raster *r, int *num, int *den)
{
    if (num) *num = (r && r->px) ? r->snum : 1;
    if (den) *den = (r && r->px) ? r->sden : 1;
}

/* the contract's size: the cell height in DEVICE pixels, 26.6 —
 * (16 << 6) * num / den, the scale's own rule, integer floor,
 * deterministic at every scale. -1 = unrepresentable (a sliver of
 * a scale, or an overflow): the engine cannot be honestly
 * consulted at that size and set_engine refuses the attach. */
static int engine_size_26(const world_raster *r)
{
    long long sz = ((long long)16 << 6) * (long long)r->snum /
                   (long long)r->sden;
    if (sz < 1 || sz > INT_MAX) return -1;
    return (int)sz;
}

/* the subpixel phase of one 26.6 placement, in [0, 63] — what a
 * hinting engine wants to know (FreeType's subpixel phase). The
 * math is fully defined: C's remainder, lifted to [0,63]. */
static int w26_phase(long long v)
{
    int ph = (int)(v % 64);
    return ph < 0 ? ph + 64 : ph;
}

/* floor(v / 64): the device pixel a 26.6 placement lands on. The
 * (v - phase) form keeps the division a multiple-of-64 exact
 * division — defined for negatives, floor by construction. */
static long long w26_px(long long v)
{
    long long ph = v % 64;         /* C remainder: abs < 64 */
    long long mult = v - ph;       /* a multiple of 64, maybe negative */
    return mult / 64;              /* exact — trunc == floor here */
}

/* ADR-0127: attach the consumer's text engine to a caller-owned
 * raster. The scratch (the glyph array shape writes into, the a8
 * rasterize fills) is a DERIVED artifact: allocated at attach,
 * freed at detach, never state between renders beyond its bytes.
 * A refused attach (unrepresentable size at this scale, or the
 * allocation) leaves the raster exactly as it was — the built-in
 * face, world_raster_engine answering NULL. Re-attach replaces
 * the scratch whole; detach (NULL) frees it and leaves no
 * residue: the raster renders the built-in face's pixels again,
 * byte for byte (the law). */
int world_raster_set_engine(world_raster *r,
                            const world_text_engine *e)
{
    if (!r || !r->px) return -1;
    if (!e) {                       /* the detach */
        free(r->glyphs);
        free(r->a8);
        r->glyphs = NULL;
        r->a8 = NULL;
        r->eng = NULL;
        return 0;
    }
    if (engine_size_26(r) < 1) return -1;
    {
        world_glyph *gs = (world_glyph *)malloc(
            (size_t)WORLD_ENGINE_GLYPHS_MAX * sizeof(*gs));
        unsigned char *a8 = (unsigned char *)malloc(
            (size_t)WORLD_ENGINE_INK_MAX *
            (size_t)WORLD_ENGINE_INK_MAX);
        if (!gs || !a8) {
            free(gs);
            free(a8);
            return -1;              /* nothing changed: the engine
                                    * is not attached, the scratch
                                    * not half-built */
        }
        /* the scratch starts ZEROED: a lying engine's count reads
         * the kernel's own defined state (dead glyphs — no ink, no
         * advance), never unallocated garbage. The scratch is a
         * derived artifact; its initial state is part of the
         * contract the kernel keeps. */
        memset(gs, 0, (size_t)WORLD_ENGINE_GLYPHS_MAX * sizeof(*gs));
        memset(a8, 0, (size_t)WORLD_ENGINE_INK_MAX *
                      (size_t)WORLD_ENGINE_INK_MAX);
        free(r->glyphs);            /* the derived scratch is
                                     * disposable — re-attach
                                     * replaces it whole */
        free(r->a8);
        r->glyphs = gs;
        r->a8 = a8;
        r->eng = e;
    }
    return 0;
}

const world_text_engine *world_raster_engine(const world_raster *r)
{
    return r ? r->eng : NULL;
}

uint32_t world_raster_pixel(const world_raster *r, int x, int y)
{
    if (!r || !r->px) return 0x00FFFFFFu;
    if (x < 0 || y < 0 || x >= r->w || y >= r->h) return 0x00FFFFFFu;
    return r->px[(size_t)y * (size_t)r->w + (size_t)x];
}

static void raster_set(world_raster *r, int x, int y, uint32_t c)
{
    if (x < 0 || y < 0 || x >= r->w || y >= r->h) return;
    if (x < r->cx0 || y < r->cy0 || x >= r->cx1 || y >= r->cy1)
        return;                       /* the transient clip (the
                                       * region law: outside the
                                       * region, untouched) */
    r->px[(size_t)y * (size_t)r->w + (size_t)x] = c;
}

/* ceil for non-negative doubles, without libm (the kernel links no
 * -lm; this is the whole floating-point surface of the channel). */
static int iceil_pos(double d)
{
    int i = (int)d;
    return (double)i < d ? i + 1 : i;
}

/* the scaled edge: the device coordinate of a LOGICAL edge is
 * ceil(logical * s) — the containment law scaled (ADR-0125). At
 * s = 1 this is iceil_pos itself: the degenerate raster is the
 * classic one, byte for byte. The product is double math and the
 * law is the double's (deterministic; a decimal's hope is not a
 * rule — the tree stays double, the LayoutUnit refusal stands). */
static int sceil(const world_raster *r, double logical)
{
    return iceil_pos(logical * r->s);
}

/* A rect covers the device pixels whose top-left corner lies in
 * the SCALED rect [rx*s, (rx+rw)*s) x [ry*s, (ry+rh)*s) — the same
 * containment world_hit uses, so what you can hit is what you
 * can see. Adjacent logical rects paint abutting device ranges at
 * any scale (the shared edge maps to the shared boundary). */
static void fill_rect(world_raster *r, double rx, double ry,
                      double rw, double rh, uint32_t c)
{
    int x, y, x0, y0, x1, y1;
    if (rw <= 0.0 || rh <= 0.0) return;
    x0 = rx > 0.0 ? sceil(r, rx) : 0;
    y0 = ry > 0.0 ? sceil(r, ry) : 0;
    x1 = rx + rw > 0.0 ? sceil(r, rx + rw) : 0;
    y1 = ry + rh > 0.0 ? sceil(r, ry + rh) : 0;
    if (x1 > r->w) x1 = r->w;
    if (y1 > r->h) y1 = r->h;
    for (y = y0; y < y1; y++)
        for (x = x0; x < x1; x++)
            raster_set(r, x, y, c);
}

/* ============ the composite face (ADR-0111) =======================
 *
 * A2's residual narrowed: the face is still one 8x16 bitmap, but it
 * reads UTF-8 (one codepoint = one cell — a 2-byte char took 16px
 * before) and SYNTHESIZES the Latin-1 supplement: accented letters
 * render as their base ASCII glyph + a diacritic overlay drawn in
 * the cell's top rows (cedilla below the baseline). The synthesis
 * is structural, not typographic: the mark is present, the kerning
 * is not refined — the honest v1, registered in the ADR. The
 * standalone letters (Æ æ ß Ð ð Þ þ) have no honest ASCII
 * composition: they draw nothing and advance one cell, like every
 * other unsupported codepoint. */

/* the decoder moved house (ADR-0126): ONE decode behind every text
 * surface — the grid here and the positions in textpos.c read the
 * same bytes the same way. The width out-param is the positions'
 * half's; this half walks the NUL-terminated field, as it always
 * has (the void below is that discipline said plainly). */

/* the diacritics, as overlay pixels in the 8-wide cell. The TOP
 * marks live in row 0 — the one row every base glyph leaves empty
 * (an uppercase letter's top bar starts at row 1: the first
 * geometry put the acute at rows 0-1 and the dieresis at row 1,
 * where E's bar hid the whole dieresis of Ë and left Ö/Ï/Ü a single
 * dot — found by the coverage ledger's table walk, ADR-0121). A
 * lowercase letter keeps the second row where its glyph leaves it
 * (lowercase ink starts at row 4), so the mark keeps its stroke.
 * The cedilla sits below the baseline; the slash is a diagonal
 * stroke. Each row list is {row, col} pairs, terminated by
 * {-1,-1}. */
typedef struct { int row, col; } dot;
static const dot D_GRAVE[]  = {{0,2},{0,3},{1,4},{-1,-1}};
static const dot D_ACUTE[]  = {{0,4},{0,5},{1,3},{-1,-1}};
static const dot D_CIRC[]   = {{0,3},{0,4},{1,2},{1,5},{-1,-1}};
static const dot D_DIER[]   = {{0,2},{0,3},{0,5},{0,6},{-1,-1}};
static const dot D_TILDE[]  = {{0,2},{0,3},{0,4},{0,5},{0,6},{-1,-1}};
static const dot D_RING[]   = {{0,3},{0,4},{1,3},{1,5},{2,4},{-1,-1}};
static const dot D_CEDILLA[]= {{13,3},{13,4},{14,4},{15,3},{15,4},{-1,-1}};

/* the slash (Ø/ø): a diagonal stroke over the base — rows 3..12,
 * col walking 6..1 (a stroke the base O does not already paint in
 * its holes; OR-ink with the glyph) */
static const dot D_SLASH[]  = {{3,6},{4,6},{5,5},{6,5},{7,4},{8,4},
                               {9,3},{10,3},{11,2},{12,2},{-1,-1}};

/* the per-codepoint lookup: Latin-1 supplement (U+00C0..U+00FF)
 * minus the math signs (× U+00D7, ÷ U+00F7) and the standalone
 * letters (Æ Ð Þ æ ß ð þ — no honest ASCII composition; they
 * draw nothing, advance one cell). A switch is clearer than a
 * table for the irregular Latin-1 layout. */
static char synth_base(uint32_t cp, const dot **ov)
{
    *ov = NULL;
    switch (cp) {
    /* A-family */ case 0xC0: *ov=D_GRAVE;  return 'A';
                     case 0xC1: *ov=D_ACUTE;  return 'A';
                     case 0xC2: *ov=D_CIRC;   return 'A';
                     case 0xC3: *ov=D_TILDE;  return 'A';
                     case 0xC4: *ov=D_DIER;   return 'A';
                     case 0xC5: *ov=D_RING;   return 'A';
    /* C */         case 0xC7: *ov=D_CEDILLA;return 'C';
    /* E-family */ case 0xC8: *ov=D_GRAVE;  return 'E';
                     case 0xC9: *ov=D_ACUTE;  return 'E';
                     case 0xCA: *ov=D_CIRC;   return 'E';
                     case 0xCB: *ov=D_DIER;   return 'E';
    /* I-family */ case 0xCC: *ov=D_GRAVE;  return 'I';
                     case 0xCD: *ov=D_ACUTE;  return 'I';
                     case 0xCE: *ov=D_CIRC;   return 'I';
                     case 0xCF: *ov=D_DIER;   return 'I';
    /* N */         case 0xD1: *ov=D_TILDE;  return 'N';
    /* O-family */ case 0xD2: *ov=D_GRAVE;  return 'O';
                     case 0xD3: *ov=D_ACUTE;  return 'O';
                     case 0xD4: *ov=D_CIRC;   return 'O';
                     case 0xD5: *ov=D_TILDE;  return 'O';
                     case 0xD6: *ov=D_DIER;   return 'O';
                     case 0xD8: *ov=D_SLASH;  return 'O';
    /* U-family */ case 0xD9: *ov=D_GRAVE;  return 'U';
                     case 0xDA: *ov=D_ACUTE;  return 'U';
                     case 0xDB: *ov=D_CIRC;   return 'U';
                     case 0xDC: *ov=D_DIER;   return 'U';
    /* Y */         case 0xDD: *ov=D_ACUTE;  return 'Y';
    /* a-family */ case 0xE0: *ov=D_GRAVE;  return 'a';
                     case 0xE1: *ov=D_ACUTE;  return 'a';
                     case 0xE2: *ov=D_CIRC;   return 'a';
                     case 0xE3: *ov=D_TILDE;  return 'a';
                     case 0xE4: *ov=D_DIER;   return 'a';
                     case 0xE5: *ov=D_RING;   return 'a';
    /* c */         case 0xE7: *ov=D_CEDILLA;return 'c';
    /* e-family */ case 0xE8: *ov=D_GRAVE;  return 'e';
                     case 0xE9: *ov=D_ACUTE;  return 'e';
                     case 0xEA: *ov=D_CIRC;   return 'e';
                     case 0xEB: *ov=D_DIER;   return 'e';
    /* i-family */ case 0xEC: *ov=D_GRAVE;  return 'i';
                     case 0xED: *ov=D_ACUTE;  return 'i';
                     case 0xEE: *ov=D_CIRC;   return 'i';
                     case 0xEF: *ov=D_DIER;   return 'i';
    /* n */         case 0xF1: *ov=D_TILDE;  return 'n';
    /* o-family */ case 0xF2: *ov=D_GRAVE;  return 'o';
                     case 0xF3: *ov=D_ACUTE;  return 'o';
                     case 0xF4: *ov=D_CIRC;   return 'o';
                     case 0xF5: *ov=D_TILDE;  return 'o';
                     case 0xF6: *ov=D_DIER;   return 'o';
                     case 0xF8: *ov=D_SLASH;  return 'o';
    /* u-family */ case 0xF9: *ov=D_GRAVE;  return 'u';
                     case 0xFA: *ov=D_ACUTE;  return 'u';
                     case 0xFB: *ov=D_CIRC;   return 'u';
                     case 0xFC: *ov=D_DIER;   return 'u';
    /* y */         case 0xFD: *ov=D_ACUTE;  return 'y';
                     case 0xFF: *ov=D_DIER;   return 'y';
    default: return 0;                   /* not synthesizable —
                                          * one cell, no ink */
    }
}

/* one glyph cell: 8x16, clipped to the node's own rect and the
 * raster (text belongs to the box that declares it). */
/* one font pixel, at the LOGICAL grid position (gx, gy): its
 * device block is [ceil(gx*s), ceil((gx+1)*s)) x [ceil(gy*s),
 * ceil((gy+1)*s)) — monotone along the grid, so the blocks abut
 * exactly (no gap, no overlap) at ANY scale, and at s = 1 the
 * block is the single classic pixel. Clipped to the node's own
 * rect — text belongs to the box that declares it — through the
 * scaled containment, and to the raster by raster_set. */
static void glyph_bit(world_raster *r, const world_node *n,
                      int gx, int gy, uint32_t fg)
{
    int x, y, x0, y0, x1, y1;
    x0 = sceil(r, (double)gx);
    x1 = sceil(r, (double)(gx + 1));
    y0 = sceil(r, (double)gy);
    y1 = sceil(r, (double)(gy + 1));
    if (x0 < sceil(r, n->rx))              x0 = sceil(r, n->rx);
    if (y0 < sceil(r, n->ry))              y0 = sceil(r, n->ry);
    if (x1 > sceil(r, n->rx + n->rw))      x1 = sceil(r, n->rx + n->rw);
    if (y1 > sceil(r, n->ry + n->rh))      y1 = sceil(r, n->ry + n->rh);
    for (y = y0; y < y1; y++)
        for (x = x0; x < x1; x++)
            raster_set(r, x, y, fg);
}

/* ---- ADR-0127: the text engine, the shaping half --------------- */

/* the alpha compositing law: c = (fg * a + old * (255 - a)) / 255
 * per channel, integer, floor — ONE formula, deterministic, the
 * same bytes on every platform (the battery pins a=0, 128, 255 by
 * hand). Bounds and the transient clip ride raster_set's own
 * checks (the region law holds with engines: outside the region,
 * untouched). */
static void a8_blend_set(world_raster *r, int x, int y,
                         uint32_t fg, int a)
{
    uint32_t old, nr, ng, nb;
    if (x < 0 || y < 0 || x >= r->w || y >= r->h) return;
    if (x < r->cx0 || y < r->cy0 || x >= r->cx1 || y >= r->cy1) return;
    if (a <= 0) return;
    old = r->px[(size_t)y * (size_t)r->w + (size_t)x];
    nr = ((fg >> 16) & 0xFFu) * (uint32_t)a +
         ((old >> 16) & 0xFFu) * (uint32_t)(255 - a);
    ng = ((fg >> 8) & 0xFFu) * (uint32_t)a +
         ((old >> 8) & 0xFFu) * (uint32_t)(255 - a);
    nb = (fg & 0xFFu) * (uint32_t)a +
         (old & 0xFFu) * (uint32_t)(255 - a);
    r->px[(size_t)y * (size_t)r->w + (size_t)x] =
        0x00000000u | ((nr / 255u) << 16) | ((ng / 255u) << 8) |
        (nb / 255u);
}

/* composite one glyph's ink box: clipped to the node's own scaled
 * rect (text belongs to the box that declares it — the same clip
 * glyph_bit applies) and to the raster by a8_blend_set. The alpha
 * rows come from the engine's a8 (stride WORLD_ENGINE_INK_MAX). */
static void ink_box(world_raster *r, const world_node *n,
                    long long bx, long long by, int w, int h,
                    const unsigned char *a8, uint32_t fg)
{
    long long x0 = bx, y0 = by, x1 = bx + w, y1 = by + h;
    long long xx, yy;
    if (x0 < sceil(r, n->rx)) x0 = sceil(r, n->rx);
    if (y0 < sceil(r, n->ry)) y0 = sceil(r, n->ry);
    if (x1 > sceil(r, n->rx + n->rw)) x1 = sceil(r, n->rx + n->rw);
    if (y1 > sceil(r, n->ry + n->rh)) y1 = sceil(r, n->ry + n->rh);
    for (yy = y0; yy < y1; yy++)
        for (xx = x0; xx < x1; xx++) {
            int a = a8[(size_t)(yy - by) * WORLD_ENGINE_INK_MAX +
                       (size_t)(xx - bx)];
            if (a > 0)
                a8_blend_set(r, (int)xx, (int)yy, fg, a);
        }
}

/* one LINE of the built-in face (ADR-0127's refactor: the same
 * per-codepoint loop draw_text always walked, bounded by the line
 * — an LF never rides a line's run). The anchor and the cursor
 * are the caller's: the fallback discipline is byte-identical to
 * the pre-engine code, pinned by the goldens and the refusal law. */
static void draw_line_builtin(world_raster *r, const world_node *n,
                              const unsigned char *line, size_t len,
                              int lx, int cy, uint32_t fg)
{
    const unsigned char *p = line, *end = line + len;
    int cx = lx;
    size_t w;
    while (p < end) {
        uint32_t cp = world__utf8_next(&p, &w);
        (void)w;                          /* the grid advances by the
                                           * decode's own pointer, the
                                           * position's width is not
                                           * this half's concern */
        {
            char base = 0;
            const dot *ov = NULL;
            if (cp >= 32 && cp <= 126) {
                base = (char)cp;
            } else if (cp != (uint32_t)-1) {
                base = synth_base(cp, &ov);
            }
            if (base) {
                const unsigned char *glyph =
                    k_font8x16[(unsigned char)base - 32];
                int row, col;
                for (row = 0; row < 16; row++)
                    for (col = 0; col < 8; col++)
                        if (glyph[row] &
                            (unsigned char)(0x80 >> col))
                            glyph_bit(r, n, cx + col, cy + row, fg);
                if (ov) {              /* the diacritic overlay:
                                       * OR-ink over/under the
                                       * base cell, same clip, same
                                       * grid */
                    int k;
                    for (k = 0; ov[k].row >= 0; k++)
                        glyph_bit(r, n, cx + ov[k].col,
                                  cy + ov[k].row, fg);
                }
            }
        }
        cx += 8;                       /* every CODEPOINT advances
                                         * one cell, printable or
                                         * not (the cursor is
                                         * layout, the glyph is
                                         * ink — ADR-0111) */
    }
}

/* the built-in face over a whole text: line-walk at the LOGICAL
 * grid — cy steps 16 per LF, cells are 8 wide, exactly the code
 * the channel always had (the degeneracy anchor of ADR-0127: the
 * engine's absence IS this walk). */
static void draw_text_builtin(world_raster *r, const world_node *n,
                              const char *s, uint32_t fg)
{
    /* the anchor: 2 LOGICAL px inside the rect — a margin the
     * channel's law fixes once, deterministically, for every app;
     * the margin scales with the channel (ADR-0125). The cursor
     * walks the LOGICAL grid (8x16 cells); the device grid is
     * derived per font pixel, so the geometry has ONE rule */
    int lx = (int)n->rx + 2, ly = (int)n->ry + 2;
    int cy = ly;
    const unsigned char *p = (const unsigned char *)s;
    for (;;) {
        size_t len = 0;
        while (p[len] && p[len] != '\n') len++;
        draw_line_builtin(r, n, p, len, lx, cy, fg);
        if (!p[len]) break;
        p += len + 1;
        cy += 16;
    }
}

/* shape one LINE RUN through the engine: glyphs composite at the
 * 26.6 pen; a REFUSED run (rc nonzero, no glyphs, nothing
 * consumed) is the built-in face's LINE — drawn from the line's
 * start at the built-in's own logical grid, byte-identical to the
 * fallback (an engine that refuses everything renders exactly the
 * built-in face's pixels — the law). A run longer than the glyph
 * cap is shaped in CHUNKS: consumed bytes advance the pen and the
 * next call shapes the remainder (the shaping context break is
 * the contract's stated approximation — real engines shape most
 * scripts in small windows). */
static void draw_run_engine(world_raster *r, const world_node *n,
                             const world_text_engine *e, world_font f,
                             int size_26, const char *run, size_t len,
                             long long pen_x_26, long long line_y_26,
                             int lx, int cy_builtin, uint32_t fg)
{
    size_t done = 0;
    while (done < len) {
        size_t ng = 0, consumed = 0, i;
        int rc = e->shape(e->ctx, f, size_26, run + done, len - done,
                          r->glyphs, WORLD_ENGINE_GLYPHS_MAX, &ng,
                          &consumed);
        if (rc != 0 || ng == 0 || consumed == 0) {
            draw_line_builtin(r, n, (const unsigned char *)run, len,
                              lx, cy_builtin, fg);
            return;
        }
        if (ng > WORLD_ENGINE_GLYPHS_MAX)      /* a lying engine's
                                                * count clamp: the
                                                * composite stays
                                                * inside the scratch
                                                * the kernel gave */
            ng = WORLD_ENGINE_GLYPHS_MAX;
        for (i = 0; i < ng; i++) {
            world_glyph *gl = &r->glyphs[i];
            long long px26 = pen_x_26 + (long long)gl->x_26_6;
            long long py26 = line_y_26 + (long long)gl->y_26_6;
            if (gl->w > 0 && gl->h > 0 &&
                gl->w <= WORLD_ENGINE_INK_MAX &&
                gl->h <= WORLD_ENGINE_INK_MAX) {
                if (e->rasterize(e->ctx, f, gl->glyph, size_26,
                                 w26_phase(px26), w26_phase(py26),
                                 r->a8, gl->w, gl->h,
                                 WORLD_ENGINE_INK_MAX) == 0)
                    ink_box(r, n, w26_px(px26), w26_px(py26),
                            gl->w, gl->h,
                            (const unsigned char *)r->a8, fg);
            }                       /* an ink box past the carry cap
                                    * draws no ink at all — the
                                    * channel's own refusal (the
                                    * color-parse law's shape) */
            pen_x_26 += (long long)gl->adv_26_6;
        }
        if (consumed > len - done)   /* a lying engine's byte claim,
                                      * clamped the same way: the
                                      * walk stays total */
            consumed = len - done;
        done += consumed;
    }
}

/* the engine's text path: the kernel splits LINES (its own
 * layout discipline — the design cites HarfBuzz's own scope: it
 * does not break lines), the engine shapes each line run; the
 * device pen starts at the anchor mapped by the scale (ceil, the
 * channel's rule) and lines step the metrics' height (default:
 * the size itself — the built-in face's own discipline). The
 * font is chosen ONCE per node text; a font_for that answers NULL
 * keeps the whole text on the built-in face. */
static void draw_text_engine(world_raster *r, const world_node *n,
                             const char *s, uint32_t fg)
{
    const world_text_engine *e = r->eng;
    int lx = (int)n->rx + 2, ly = (int)n->ry + 2;
    int size_26 = engine_size_26(r);
    int line_h_26 = size_26;
    int k = 0;
    size_t tlen = strlen(s);
    world_font f;
    const unsigned char *p = (const unsigned char *)s;
    if (size_26 < 1) {             /* totality: set_engine already
                                    * refused this; the built-in
                                    * face is the honest answer */
        draw_text_builtin(r, n, s, fg);
        return;
    }
    f = e->font_for ? e->font_for(e->ctx, s, tlen) : NULL;
    if (!f) {
        draw_text_builtin(r, n, s, fg);
        return;
    }
    if (e->metrics) {
        world_font_metrics m;
        m.line_height_26_6 = size_26;
        m.ascent_26_6 = 0;
        if (e->metrics(e->ctx, f, size_26, &m) == 0 &&
            m.line_height_26_6 > 0 && m.line_height_26_6 <= INT_MAX / 2)
            line_h_26 = m.line_height_26_6;
    }
    for (;;) {
        size_t len = 0;
        while (p[len] && p[len] != '\n') len++;
        if (len > 0) {
            long long pen_x_26 =
                (long long)sceil(r, (double)lx) << 6;
            long long line_y_26 =
                ((long long)sceil(r, (double)ly) +
                 (long long)k * (line_h_26 >> 6)) << 6;
            draw_run_engine(r, n, e, f, size_26, (const char *)p, len,
                             pen_x_26, line_y_26, lx, ly + k * 16, fg);
        }
        if (!p[len]) break;
        p += len + 1;
        k++;
    }
}

static void draw_text(world_raster *r, const world_node *n,
                      const char *s, uint32_t fg)
{
    if (r->eng) {                  /* ADR-0127: the injected engine
                                    * owns the glyphs; the walk, the
                                    * clip, the anchor discipline
                                    * stay the channel's */
        draw_text_engine(r, n, s, fg);
        return;
    }
    draw_text_builtin(r, n, s, fg);
}

/* the REDUCED rung's placeholder bar (ADR-0110): one rect per
 * text LINE, covering the line's cell extent (cells x 8 by 16) at
 * the same anchor draw_text uses — wireframe honesty: cheaper than
 * glyphs (one fill vs 128 pixel tests per glyph), the same
 * footprint, so the degraded frame's layout is inspectable and the
 * upgrade to FULL repaints exactly the bar area. */
static void draw_text_bars(world_raster *r, const world_node *n,
                           const char *s, uint32_t fg)
{
    int tx = (int)n->rx + 2, ty = (int)n->ry + 2;
    int cy = ty;
    int cells = 0;
    const unsigned char *p = (const unsigned char *)s;
    size_t w;
    while (*p) {
        uint32_t cp = world__utf8_next(&p, &w);
        (void)w;
        if (cp == (uint32_t)'\n') {
            if (cells > 0) {
                /* the bar: the line's extent, clipped to the node's
                 * own rect (text belongs to the box that declares
                 * it — the same law draw_text obeys) */
                double bx0 = (double)tx, by0 = (double)cy;
                double bx1 = (double)(tx + cells * 8);
                double by1 = (double)(cy + 16);
                double nx0 = n->rx, ny0 = n->ry;
                double nx1 = n->rx + n->rw, ny1 = n->ry + n->rh;
                if (bx0 < nx0) bx0 = nx0;
                if (by0 < ny0) by0 = ny0;
                if (bx1 > nx1) bx1 = nx1;
                if (by1 > ny1) by1 = ny1;
                if (bx1 > bx0 && by1 > by0)
                    fill_rect(r, bx0, by0, bx1 - bx0, by1 - by0, fg);
            }
            cy += 16; cells = 0;
            continue;
        }
        cells++;
    }
    if (cells > 0) {
        double bx0 = (double)tx, by0 = (double)cy;
        double bx1 = (double)(tx + cells * 8);
        double by1 = (double)(cy + 16);
        double nx0 = n->rx, ny0 = n->ry;
        double nx1 = n->rx + n->rw, ny1 = n->ry + n->rh;
        if (bx0 < nx0) bx0 = nx0;
        if (by0 < ny0) by0 = ny0;
        if (bx1 > nx1) bx1 = nx1;
        if (by1 > ny1) by1 = ny1;
        if (bx1 > bx0 && by1 > by0)
            fill_rect(r, bx0, by0, bx1 - bx0, by1 - by0, fg);
    }
}

/* ================= law 5: the render ============================== */

/* the walk's detail rung (ADR-0110) */
typedef enum {
    WALK_FULL = 0,      /* fills + text (the declared visuals) */
    WALK_REDUCED,       /* fills + one placeholder bar per line */
    WALK_SKELETAL       /* fills only (bare structure) */
} walk_mode;

/* does the node's SUBTREE bounds miss the clip? (the cull test —
 * ADR-0110). A subtree with no rect anywhere paints nothing: it
 * misses every clip (has_sb false -> cull). */
static int subtree_misses(const world_node *nd,
                          const world_raster *r)
{
    /* the bounds are LOGICAL, the clip is DEVICE: the comparison
     * goes through the scale, keeping today's exact shape (at
     * s = 1 the product is the identity, and the WALKED counts
     * the battery pins do not move). Sound at any scale: ink
     * stays inside [ceil(sb0*s), ceil(sb1*s)), and a bound whose
     * scaled product sits at or beyond the clip bounds a subtree
     * whose ink cannot reach it. */
    if (!nd->has_sb) return 1;
    if (nd->sb_x1 * r->s <= (double)r->cx0) return 1;
    if (nd->sb_y1 * r->s <= (double)r->cy0) return 1;
    if (nd->sb_x0 * r->s >= (double)r->cx1) return 1;
    if (nd->sb_y0 * r->s >= (double)r->cy1) return 1;
    return 0;
}

/* the shared walk (ADR-0106 split it out of render; ADR-0110 gave
 * it the cull and the mode): clear the CLIP to the canvas, then
 * one pass, preorder == paint order — later nodes over earlier
 * (the same rule world_hit's tie-breaking encodes). The root is
 * frame_nodes[0]: its bg sets the canvas, and a root with no rect
 * paints nothing else. Every write funnels through raster_set,
 * which enforces the transient clip: the full render and the
 * region render are the SAME code path, differing only in the
 * clip — the region law (inside the region, identical pixels) is
 * structural, not emergent. Subtrees whose bounds miss the clip
 * are skipped WHOLESALE (advance by nsub — the flat array holds
 * each subtree contiguously): the ink a subtree can produce is
 * exactly within its bounds, so the cull changes the WORK, never
 * the pixels (walked counts the visits — the culling law's
 * observable). */
static void render_walk(const world *a, world_raster *r, walk_mode mode)
{
    size_t i;
    int x, y;
    uint32_t canvas = 0x00FFFFFFu;

    /* the canvas is the root's declared bg (the app themes its own
     * paper); no frame committed yet -> the white default */
    if (a->nframe > 0 && a->frame_nodes)
        canvas = node_bg(a->frame_nodes[0], 0x00FFFFFFu);

    for (y = r->cy0; y < r->cy1; y++)
        for (x = r->cx0; x < r->cx1; x++)
            r->px[(size_t)y * (size_t)r->w + (size_t)x] = canvas;

    /* the frame invariant (nframe > 0 => frame_nodes != NULL) is
     * maintained by present.c's frame_push; restated here as a
     * visible guard so the channel's null-safety does not depend
     * on a cross-file proof (the db93fed lesson: the analyzer
     * reads THIS function, not the invariant's maintainer). */
    if (!a->frame_nodes) { r->walked = 0; return; }

    r->walked = 0;
    i = 0;
    while (i < a->nframe) {
        const world_node *nd = a->frame_nodes[i];
        if (subtree_misses(nd, r)) {
            i += (size_t)(nd->nsub > 0 ? nd->nsub : 1);
            continue;
        }
        r->walked++;
        if (nd->has_rect) {
            fill_rect(r, nd->rx, nd->ry, nd->rw, nd->rh,
                      node_bg(nd, 0x00FFFFFFu));
            if (nd->text && mode != WALK_SKELETAL) {
                uint32_t fg = parse_color(node_flag_get(nd, "fg"),
                                          0x000000u);
                if (mode == WALK_REDUCED)
                    draw_text_bars(r, nd, nd->text, fg);
                else
                    draw_text(r, nd, nd->text, fg);
            }
        }
        i++;
    }
}

void world_raster_render(const world *a, world_raster *r)
{
    if (!a || !r || !r->px) return;
    r->cx0 = 0; r->cy0 = 0;
    r->cx1 = r->w; r->cy1 = r->h;
    render_walk(a, r, WALK_FULL);
}

void world_raster_render_region(const world *a, world_raster *r,
                               int x, int y, int w, int h)
{
    int x1, y1;
    if (!a || !r || !r->px) return;
    /* normalize to raster bounds; an empty or negative-extent
     * region repaints nothing (the caller asked for no ink) */
    x1 = x + w; y1 = y + h;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x1 > r->w) x1 = r->w;
    if (y1 > r->h) y1 = r->h;
    if (x >= x1 || y >= y1) return;
    r->cx0 = x; r->cy0 = y;
    r->cx1 = x1; r->cy1 = y1;
    render_walk(a, r, WALK_FULL);
    /* the clip is transient: the raster's persistent truth is the
     * pixels, and the next full render must not inherit it */
    r->cx0 = 0; r->cy0 = 0;
    r->cx1 = r->w; r->cy1 = r->h;
}

void world_raster_render_lod(const world *a, world_raster *r,
                            int x, int y, int w, int h, world_lod lod)
{
    int x1, y1;
    if (!a || !r || !r->px) return;
    /* STALE drops the frame: the caller keeps the last raster (the
     * ladder's own contract — ADR-0110's header); the probe reads
     * zero visits, honestly */
    if (lod == WORLD_LOD_STALE) { r->walked = 0; return; }
    if (w < 0 || h < 0) {          /* the whole canvas */
        x = 0; y = 0; w = r->w; h = r->h;
    }
    x1 = x + w; y1 = y + h;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x1 > r->w) x1 = r->w;
    if (y1 > r->h) y1 = r->h;
    if (x >= x1 || y >= y1) { r->walked = 0; return; }
    r->cx0 = x; r->cy0 = y;
    r->cx1 = x1; r->cy1 = y1;
    render_walk(a, r,
                lod == WORLD_LOD_SKELETAL ? WALK_SKELETAL :
                lod == WORLD_LOD_REDUCED ? WALK_REDUCED : WALK_FULL);
    /* the clip is transient: the raster's persistent truth is the
     * pixels, and the next render must not inherit it */
    r->cx0 = 0; r->cy0 = 0;
    r->cx1 = r->w; r->cy1 = r->h;
}

int world_raster_walked(const world_raster *r)
{
    return r ? r->walked : 0;
}

/* ================= the BMP writer ================================= */

/* little-endian field writers (the BMP format is LE on every
 * platform; these are byte operations, not type punning) */
static void put16(unsigned char *p, unsigned v)
{
    p[0] = (unsigned char)(v & 0xFFu);
    p[1] = (unsigned char)((v >> 8) & 0xFFu);
}

static void put32(unsigned char *p, unsigned long long v)
{
    p[0] = (unsigned char)(v & 0xFFu);
    p[1] = (unsigned char)((v >> 8) & 0xFFu);
    p[2] = (unsigned char)((v >> 16) & 0xFFu);
    p[3] = (unsigned char)((v >> 24) & 0xFFu);
}

int world_raster_write_bmp(const world_raster *r, const char *path)
{
    FILE *f;
    unsigned char hdr[54];
    unsigned char *row = NULL;
    int rowsize, y, x;
    unsigned long long datasize, filesize;

    if (!r || !path || !r->px || r->w < 1 || r->h < 1) return -1;

    /* 24-bit BGR rows, bottom-up, padded to 4 bytes — the most
     * portable BMP there is (no OS/2 headers, no compression, no
     * color table, no timestamps: byte-deterministic by shape). */
    rowsize = (r->w * 3 + 3) & ~3;
    datasize = (unsigned long long)rowsize * (unsigned long long)r->h;
    filesize = 54ULL + datasize;

    put16(hdr + 0, 'B' | ('M' << 8));        /* "BM" */
    put32(hdr + 2, filesize);
    put32(hdr + 6, 0);                       /* reserved */
    put32(hdr + 10, 54);                     /* pixel data offset */
    put32(hdr + 14, 40);                     /* BITMAPINFOHEADER */
    put32(hdr + 18, (unsigned long long)r->w);
    put32(hdr + 22, (unsigned long long)r->h);
    put16(hdr + 26, 1);                      /* planes */
    put16(hdr + 28, 24);                     /* bpp */
    put32(hdr + 30, 0);                      /* BI_RGB */
    put32(hdr + 34, datasize);
    put32(hdr + 38, 2835);                   /* 72 DPI, meters */
    put32(hdr + 42, 2835);
    put32(hdr + 46, 0);                      /* palette */
    put32(hdr + 50, 0);                      /* important colors */

    f = fopen(path, "wb");
    if (!f) return -1;
    if (fwrite(hdr, 1, sizeof(hdr), f) != sizeof(hdr))
        { fclose(f); return -1; }

    row = (unsigned char *)malloc((size_t)rowsize);
    if (!row) { fclose(f); return -1; }

    for (y = r->h - 1; y >= 0; y--) {       /* bottom-up */
        int pad = rowsize - r->w * 3;
        for (x = 0; x < r->w; x++) {
            uint32_t p = r->px[(size_t)y * (size_t)r->w +
                               (size_t)x];
            row[x * 3 + 0] = (unsigned char)(p & 0xFFu);         /* B */
            row[x * 3 + 1] = (unsigned char)((p >> 8) & 0xFFu);  /* G */
            row[x * 3 + 2] = (unsigned char)((p >> 16) & 0xFFu); /* R */
        }
        for (x = 0; x < pad; x++) row[r->w * 3 + x] = 0;
        if (fwrite(row, 1, (size_t)rowsize, f) != (size_t)rowsize)
            { free(row); fclose(f); return -1; }
    }

    free(row);
    if (fclose(f) != 0) return -1;
    return 0;
}
