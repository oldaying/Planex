# Platform Support Status

> Last updated: v0.11.0 (2026-12-28, ADR-0098)
> This document tracks what runs where on the world tree.

## The world kernel (v0.11.0)

Portable C17, zero external dependencies (libc only — not even `-lm`), stdout-only by design. What "platform support" means on this tree:

| Platform | Compiles | The battery (53 laws) | The tour + golden | CI |
|---|---|---|---|---|
| **Linux (GCC/Clang)** | ✅ | ✅ | ✅ | ✅ every push (`ci.yml` linux-cmake + strict-warnings, sanitizers in `static-analysis.yml`) |
| **Windows (MSVC)** | ✅ `/WX` clean | ✅ | ✅ | ✅ every push (`ci.yml` windows job) |
| **macOS (Clang)** | ✅ | ✅ (local) | ✅ (local) | — (no runner configured; the kernel is plain C17 + libc) |
| **Sanitizers** | — | ✅ ASan + UBSan strict | ✅ | ✅ every push (Gates 3/5) |

The kernel's determinism contract (identical scripts → identical canonical dumps, wall time excluded) makes the tour itself the cross-platform test: the golden pins bytes, not pixels.

## The archived platform stack (v0.10 and earlier)

The x11 / win32 / cocoa / headless backends, the shaped-text and IME layers, and the AT-SPI2 a11y bridge (including the verified orca end-to-end pass, v0.8 Cross-cutting A) were part of the legacy line removed by [ADR-0098](docs/decisions/proposed/ADR-0098-removal-leg-legacy-line-retires.md). They are preserved, working, at the archive tag:

```bash
git checkout legacy-band-kernel-2026-12-28   # the last green tree carrying the backends
```

| Backend (archived tree) | Status at archive time |
|---|---|
| `x11` | ✅ Working — Xvfb-verified in CI, orca-verified a11y |
| `headless` | ✅ Working (BMP output) |
| `win32` | ✅ Compiles in CI |
| `cocoa` | ⚠️ Code complete, untested on hardware |

**The registered future leg** (ADR-0097/0098): the window-backend leg absorbs these capabilities from the archive tag into the world presentation tree's channel model (L5) — one canonical serialization, many drains. Until that leg lands, `main` cannot open a window, and this page is the honest record of that fact.
