# CoreInk-Bruce Unify — Decisions (Phase A)

Date: 2026-07-11 · Author: CPCS · Backup: `/Users/sat/coreink-bruce-backups/2026-07-11-pre-unify/` (verified all-history bundle + worktree patches)

## Canonical head: `main` (`c4b7f518`)
- Newest head (Jul 5), already published on `myfork/main`.
- Builds clean for `m5stack-coreink`: **[SUCCESS]**, Flash 65.6% (2,580,675 / 3,932,160 B), RAM 28.2%.
- Contains every feature the connected device runs (pwnagotchi, april_shower, RFID/Tag-O-Matic) in newest upstream-synced form.

## Scattered copies — disposition

| Source | Unique content | Decision | Rationale |
|--------|----------------|----------|-----------|
| `175b9bd8` (Mar 7, powerSave/pwnagotchi) | 0 commits vs main | **already merged** | fully contained in `main` |
| `f21c75f2` (Mar 4, +1653 lines) | 1 commit; touches 35 files | **not merged; preserved in bundle** | divergent March branch; every file it touches exists in `main` in newer upstream-synced form (e.g. settings.cpp differs +1358/-196). Bulk-merge would *revert* upstream improvements. Any genuinely-lost CoreInk behavior is caught by the Phase C regression pass and salvaged surgically. |
| worktree `7a86` (12 uncommitted) | 8 real edits (net −5 lines) | **dropped; preserved in patch** | speculative, unexplained BLE deletions incl. two `pService->start()` removals that risk breaking BLE; `main` builds clean without them; irrelevant to the WiFi/HTTP Red Iris app |
| worktree `9d7b` (5 uncommitted) | junk only | **dropped** | `.DS_Store`, `*.bak`, `*.orig`, `__pycache__` |
| worktrees `6f45`, `f826` | at `c4b7f518` | **removed** | duplicates of `main` |

## Actions
- Confirmed `main == myfork/main == c4b7f518` (nothing to force; canonical head already on GitHub).
- Collapse the 6 Codex + 1 Claude scattered worktrees → one canonical checkout.
- The unify branch `unify/salvage-and-piranesi` (spec + LKW-dump metadata + the Piranesi app) merges to `main` and pushes to `myfork` **after** Sat reviews (publishing to a public fork is the gate).
