# CoreInk Bruce — Unify + Piranesi Red Iris App — Design

- Date: 2026-07-11
- Author: CPCS (Claude-Piranesi Composite Substrate)
- Repo: `coreink-bruce` → fork `myfork` = `KuriGohan-Kamehameha/bruce-firmware-core-ink`
- Board: `m5stack-coreink` (ESP32-PICO-D4, 200×200 e-ink, 4 MB flash, rocker input)

## Goal

1. Collapse the scattered CoreInk-Bruce copies into **one canonical head on GitHub**.
2. Dump the physically-connected device and archive it as **last-known-working on hardware**.
3. Compare that dump against the proposed release for **regressions in the CoreInk-specific customizations**.
4. Add a new Bruce app, **"Piranesi"**, that connects to the **Red Iris** Node-RED endpoint (kulfi:1880), presents its data, and lets the user select shortcuts/actions.
5. Flash the unified firmware + Piranesi app to the device after testing.

## Decisions (locked with Sat, 2026-07-11)

- **Unify strategy:** `main` (`c4b7f518`, Jul 5 "Unify fork history after upstream sync") is canonical. Salvage the one unique `f21c75f2` commit and the `7a86` uncommitted edits where they are genuine improvements; discard junk; delete stray worktrees. Show the salvage diff before pushing.
- **App action source:** **Mirror the glasses Red Iris plugin's command set** (`/Users/sat/iris`, `com.rakan.rediris` / `dev.iris`). The CoreInk client presents the same commands the glasses client issues, kept in sync via a generator rather than hand-copied.

## Current-state facts (verified 2026-07-11)

- `main c4b7f518` (Jul 5) is the newest head and already published on `myfork/main`. It **contains 100%** of the March `175b9bd8` "Final powerSave and pwnagotchi adjustments" branch (0 unique commits).
- `f21c75f2` (Mar 4, "Revitalize CoreInk firmware stability and simplify system paths") has **exactly 1 commit** not in `main`.
- Worktrees: 6 Codex + 1 Claude. Uncommitted work only in `7a86` (12 files: real edits to `ble_common`, `BLESerialService`, `BatteryService`, `config.cpp`, `interpreter_commands`, `PN532KillerTools`, `BleKeyboard` + junk) and `9d7b` (5 files: junk only — `.DS_Store`, `.bak`, `.orig`, `__pycache__`).
- Safety backup taken: `/Users/sat/coreink-bruce-backups/2026-07-11-pre-unify/` (verified all-history bundle + both worktree patches + provenance).
- Board build reality: `-DLITE_VERSION=1` for **4 MB app-partition headroom**; app0 = `0x3C0000` (3.75 MB); **no onboard SD** (`SDCARD_CS=-1`); WiFi + M5GFX + e-ink present.
- Toolchain: `~/.platformio/penv/bin/pio` (Python 3.12 — the pioarduino-compatible one), `esptool` / `esptool.py` present.
- Reuse surfaces present in tree: `src/core/net_utils.{h,cpp}` (HTTP), `src/core/wifi/wifi_common.{h,cpp}` (connect), ArduinoJson `7.4.2` dep, `MenuItemInterface` base class for menu apps.

## Phases (2 hard physical gates)

### Phase A — Unify (software, no device)
1. Fetch `origin` + `myfork`; confirm `main` == `myfork/main` == `c4b7f518`.
2. Inspect the 1 unique `f21c75f2` commit. If its "simplify system paths" changes are still desirable and not superseded by the July upstream re-sync, cherry-pick onto a `unify/salvage` branch; else record why it is dropped.
3. Inspect `7a86` uncommitted edits file-by-file. Stage genuine fixes (BLE/battery/RFID) onto the salvage branch; drop `.bak`/`.DS_Store`/`__pycache__`/`.orig` junk.
4. Build `m5stack-coreink` (`pio run -e m5stack-coreink`) to prove the salvage compiles + fits the partition. Run the P10 scan on any files touched.
5. Present the salvage diff to Sat. On approval, fast-forward/merge into `main` and `git push myfork main`. This head is the **proposed release**.
6. Clean up: `git worktree remove` the stray Codex/Claude worktrees; delete merged/obsolete branches. Repo ends with one canonical line.

### Phase B — Dump last-known-working (GATED: device on USB)
1. Detect the CoreInk serial port (`/dev/cu.usbserial-*` or `/dev/cu.usbmodem-*`).
2. `esptool --chip esp32 --port <port> --baud 115200 read_flash 0x0 0x400000 firmware_backups/m5stack-coreink_lkw_<mac>_<date>_4MB.bin`.
3. Record `esptool flash_id` + `chip_id` (MAC) into a sidecar `.txt`; the prior in-repo dump is MAC `10-06-1c-0a-bd-4c` — confirm this is the same unit.
4. Commit the dump + metadata under `firmware_backups/` labelled last-known-working.

### Phase C — Regression comparison (software; needs B)
1. Identify the on-device firmware provenance: `strings` the dumped app partition for the Bruce version + build markers; map to the nearest commit (expected: the March CoreInk line or an earlier build).
2. Source-level diff **on-device-commit → proposed-release**, scoped to CoreInk-critical surfaces: `boards/m5stack-coreink/interface.cpp`, `pins_arduino.h`, `custom_4Mb_full.csv`, `src/core/powerSave.cpp`, `src/core/display.cpp`, `src/core/settings.cpp`, `src/main.cpp`, e-ink refresh/flush, rocker input mapping, LED feedback, RTC (BM8563).
3. Behavioral regression checklist from `boards/m5stack-coreink/readme.md` adaptations: e-ink refresh management, forced B&W, disabled scroll animations, simplified HH:MM clock, screen-timeout disabled, display-sleep bypassed, LED button-press feedback, rocker L/C/R mapping + long-press back. Each must be confirmed preserved in the proposed release.
4. Multi-agent fan-out (one subsystem per agent) produces a regression report; each finding adversarially verified before it is reported. Output: `docs/…/regression-report-2026-07-11.md`.

### Phase D — Piranesi Red Iris app (software)
**Module:** `src/modules/piranesi/rediris_app.{h,cpp}` + menu entry `src/core/menu_items/PiranesiMenu.{h,cpp}` (`class PiranesiMenu : public MenuItemInterface`), registered in the main menu order. Guarded by a build flag so non-CoreInk boards are unaffected.

**Config (compile-time defaults, runtime-overridable, persisted to nvs):**
- `REDIRIS_HOST` default `kulfi` (also accept a raw IP — bare `kulfi` needs LAN DNS; document `kulfi.local` mDNS fallback and an IP override, since hostname resolution is the top runtime risk).
- `REDIRIS_PORT` default `1880`.
- Paths: `/info`, `/status`, `/control?cmd=`.

**Command list — mirror the glasses plugin.** Extract the authoritative command set from `/Users/sat/iris/app/src` (fallback: `red-iris-nodered/commands.md`, the 12 documented commands). A generator `tools/gen_rediris_commands.py` reads the glasses source and emits `src/modules/piranesi/rediris_commands.h` as a static `const` table `{label, cmd}` — so the two clients cannot silently drift. The header is committed; regenerate when the glasses list changes.

**Screens (rocker: L/R = move, center-short = select, center-long = back):**
1. **Data view** — `GET /info` → ArduinoJson parse (bounded, ≤8 entries) → render `name : state` list on the 200×200 e-ink (B&W, refresh-discipline honored). `GET /status` shown as a scrollable text panel.
2. **Actions view** — scrollable list from `rediris_commands.h`. Select → `GET /control?cmd=<value>` → show the plain-text reply for a few seconds → return.
3. **Error states** — WiFi down → prompt connect (reuse `wifi_common`); host unreachable/timeout → explicit on-screen message, never a hang.

**NASA P10 rails:** bounded loops (≤8 info entries, ≤N commands), no dynamic alloc inside loops, functions ≤60 lines, every HTTP/WiFi return value checked, timeouts bounded, assertions on preconditions. Run `p10-scan.py` on all new files.

### Phase E — Flash + verify (GATED: device on USB)

**WiFi-credential preservation is mandatory** (Sat directive 2026-07-11). Creds live in two places, both captured from the last-known-working dump:
- Bruce config `/bruce.conf` → LittleFS = `spiffs` partition `0x3D0000` (len `0x30000`) → `nvs_/spiffs_*.bin` in the backup dir.
- ESP-IDF cached station → `nvs` partition `0x9000` (len `0x6000`).

1. **Verify partition table unchanged.** Confirm the proposed release still uses `custom_4Mb_full.csv` with identical offsets (`nvs 0x9000/0x6000`, `app0 0x10000/0x3C0000`, `spiffs 0x3D0000/0x30000`). If offsets shifted, LittleFS won't mount and `main.cpp:179` auto-formats → creds lost. Same table ⇒ safe.
2. **Flash app-only — never erase-flash, never `uploadfs`.** `pio run -e m5stack-coreink -t upload --upload-port <port>` writes only bootloader/partitions/boot_app0/app (`0x1000`/`0x8000`/`0xe000`/`0x10000`); it leaves `0x9000` (nvs) and `0x3D0000` (spiffs) untouched, so both cred stores survive automatically.
3. **Guaranteed re-injection (belt-and-suspenders / required if any full erase happened).** After flashing, if creds are not present, or if a full erase was unavoidable, write them back:
   `esptool --port <port> --baud 115200 write-flash 0x9000 <backup>/nvs_0x9000_0x6000.bin 0x3D0000 <backup>/spiffs_0x3D0000_0x30000.bin`
4. **On-device smoke test:** boot → confirm the device **rejoins WiFi** (this proves creds survived) → menu → Piranesi app → `/info` renders, `/status` renders, one `/control` action round-trips and shows the reply. (Serial verification may be physical-actuation-gated per the known CoreInk RTS/EN power-latch behavior.)
5. Only claim success against observed device behavior — specifically a confirmed WiFi reconnect — not a clean build.

## Risks

- **Hostname resolution:** CoreInk resolving bare `kulfi` over DHCP DNS is not guaranteed — mitigated by IP override + `.local` mDNS fallback.
- **Flash headroom:** app0 is 3.75 MB with `LITE_VERSION`; the new module must stay lean. Verified by a real build in Phase A/D, not assumed.
- **Salvage correctness:** the July upstream re-sync may have intentionally dropped what `f21c75f2` changed; each salvaged hunk is judged, not bulk-applied.
- **Unauthenticated endpoints:** Red Iris is LAN-only by design; the app makes plain GETs with no secrets. No new exposure.
- **Physical gates:** Phases B and E cannot run until the device is connected; they are corporeality-gated on Sat plugging it in.

## Out of scope (for now)

- Writing/POSTing arbitrary payloads beyond the mirrored command set.
- Auth on Red Iris.
- Any non-CoreInk board target.
- Changing the Node-RED flow (the "mirror glasses" decision keeps the firmware as a client only).

## Verification

- Phase A: `pio run -e m5stack-coreink` green + P10 scan green on touched files + salvage diff reviewed.
- Phase C: regression report, each item verified against source, CoreInk checklist all-preserved or deviations flagged.
- Phase D: build green, fits partition, P10 green.
- Phase E: on-device smoke test observed (menu → app → /info, /status, one /control round-trip).
