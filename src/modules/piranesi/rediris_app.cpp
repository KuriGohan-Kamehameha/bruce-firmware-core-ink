// Piranesi Red Iris client for M5Stack CoreInk.
//
// P10 RELAXATIONS: interactive UI loops (menu / key-wait) are event-driven and
// terminate on user input; each carries an explicit hard iteration ceiling as a
// runaway guard, satisfying "fixed upper bound on loops" in spirit for a UI.
#include "rediris_app.h"

#include "core/display.h"
#include "core/mykeyboard.h"
#include "core/wifi/wifi_common.h"
#include "house_glyph.h"
#include "modules/others/audio.h"
#include "rediris_commands.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <LittleFS.h>
#include <M5Unified.h>
#include <WiFi.h>
#include <globals.h>
#include <interface.h>

#ifndef REDIRIS_HOST
#define REDIRIS_HOST "kulfi"
#endif
#ifndef REDIRIS_PORT
#define REDIRIS_PORT 1880
#endif

static const char *REDIRIS_CFG_PATH = "/rediris.json";
static const uint16_t REDIRIS_TIMEOUT_MS = 6000;
static const size_t REDIRIS_MAX_INFO = 8;    // Red Iris home-grid cap
static const size_t REDIRIS_MAX_STATUS_LINES = 12;
static const uint32_t KEYWAIT_MAX_TICKS = 600000UL;  // 10ms each => ~100 min guard
static const uint32_t ALERT_POLL_TICKS = 300;        // poll /alert ~every 30s (100ms/tick)
static const uint32_t IDLE_MAX_TICKS = 0xFFFFFF00UL; // idle-loop runaway guard
static const int QUIET_START_HOUR = 10;              // no attention before 10:00
static const int QUIET_END_HOUR = 21;                // ... nor at/after 21:00

static String g_host = REDIRIS_HOST;
static uint16_t g_port = REDIRIS_PORT;
static bool g_loaded = false;

// ---- config persistence (LittleFS /rediris.json) -------------------------
static void loadConfig(void) {
    if (g_loaded) return;
    g_loaded = true;
    if (!LittleFS.exists(REDIRIS_CFG_PATH)) return;
    File f = LittleFS.open(REDIRIS_CFG_PATH, "r");
    if (!f) return;
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, f);
    f.close();
    if (err) return;
    String h = doc["host"].as<String>();
    if (h.length() > 0 && h.length() < 64) g_host = h;
    uint32_t p = doc["port"].as<uint32_t>();
    if (p > 0 && p <= 65535) g_port = (uint16_t)p;
}

static bool saveConfig(void) {
    JsonDocument doc;
    doc["host"] = g_host;
    doc["port"] = g_port;
    File f = LittleFS.open(REDIRIS_CFG_PATH, "w");
    if (!f) return false;
    size_t n = serializeJson(doc, f);
    f.close();
    return n > 0;
}

static String baseUrl(void) { return "http://" + g_host + ":" + String(g_port); }

// ---- WiFi readiness. Trust the radio, not the (often stale) global flag.
// If already associated, just sync the flag; otherwise offer the connect menu.
static bool ensureWifi(void) {
    if (WiFi.isConnected()) {
        wifiConnected = true; // radio is up; correct a stale flag
        return true;
    }
    wifiConnectMenu();
    wifiConnected = WiFi.isConnected();
    return wifiConnected;
}

// ---- HTTP GET (plain text). true on 2xx; body always set. ----------------
static bool httpGetText(const String &path, String &body) {
    if (path.length() == 0) return false;
    if (!ensureWifi()) {
        body = "no wifi";
        return false;
    }
    HTTPClient http;
    http.setConnectTimeout(REDIRIS_TIMEOUT_MS);
    http.setTimeout(REDIRIS_TIMEOUT_MS);
    if (!http.begin(baseUrl() + path)) {
        body = "bad url";
        return false;
    }
    int code = http.GET();
    bool ok = (code >= 200 && code < 300);
    body = ok ? http.getString() : ("HTTP " + String(code));
    http.end();
    return ok;
}

// ---- bounded wait for Select/Escape --------------------------------------
static void waitExitKey(void) {
    for (uint32_t i = 0; i < KEYWAIT_MAX_TICKS; i++) {
        if (check(SelPress) || check(EscPress) || returnToMenu) return;
        delay(10);
    }
}

// ---- screens -------------------------------------------------------------
static void showInfo(void) {
    String body;
    bool ok = httpGetText("/info", body);
    drawMainBorderWithTitle("Red Iris - Data");
    padprintln("");
    if (!ok) {
        padprintln("unreachable:");
        padprintln(baseUrl());
        padprintln(body);
        displayRedStripe("Sel/Esc to exit");
        waitExitKey();
        return;
    }
    JsonDocument doc;
    if (deserializeJson(doc, body)) {
        padprintln("bad JSON from /info");
        displayRedStripe("Sel/Esc to exit");
        waitExitKey();
        return;
    }
    size_t shown = 0;
    for (JsonObject e : doc.as<JsonArray>()) {
        if (shown >= REDIRIS_MAX_INFO) break;
        padprintln(e["name"].as<String>() + ": " + e["state"].as<String>());
        shown++;
    }
    if (shown == 0) padprintln("(no entries)");
    displayInfo("Sel/Esc to exit");
    waitExitKey();
}

static void showStatus(void) {
    String body;
    httpGetText("/status", body);
    drawMainBorderWithTitle("Red Iris - Status");
    padprintln("");
    int start = 0;
    size_t lines = 0;
    while (start < (int)body.length() && lines < REDIRIS_MAX_STATUS_LINES) {
        int nl = body.indexOf('\n', start);
        if (nl < 0) nl = body.length();
        padprintln(body.substring(start, nl));
        start = nl + 1;
        lines++;
    }
    displayInfo("Sel/Esc to exit");
    waitExitKey();
}

static void runControl(size_t idx) {
    if (idx >= REDIRIS_COMMANDS_COUNT) return;
    const RedIrisCommand &c = REDIRIS_COMMANDS[idx];
    String body;
    bool ok = httpGetText("/control?cmd=" + String(c.cmd), body);
    drawMainBorderWithTitle("Red Iris - Action");
    padprintln("");
    padprintln(String(c.label));
    padprintln("");
    padprintln(body.length() ? body : (ok ? "OK" : "failed"));
    if (ok) displaySuccess("Sel/Esc to exit");
    else displayError("Sel/Esc to exit");
    waitExitKey();
}

static void actionsMenu(void) {
    std::vector<Option> options;
    for (size_t i = 0; i < REDIRIS_COMMANDS_COUNT; i++) {
        options.push_back({String(REDIRIS_COMMANDS[i].label), [i]() { runControl(i); }});
    }
    options.push_back({"Back", []() {}});
    loopOptions(options);
}

static void setHostMenu(void) {
    String h = keyboard(g_host, 63, "Red Iris host/IP:");
    if (h.length() == 0) return;
    g_host = h;
    String p = keyboard(String(g_port), 5, "Port:");
    uint32_t pv = (uint32_t)p.toInt();
    if (pv > 0 && pv <= 65535) g_port = (uint16_t)pv;
    if (saveConfig()) displaySuccess("Saved", true);
    else displayError("Save failed", true);
}

// ---- main menu (opened from the glyph via Select) ------------------------
static void mainMenuLoop(void) {
    bool done = false;
    for (uint8_t guard = 0; guard < 250 && !done && !returnToMenu; guard++) {
        std::vector<Option> options = {
            {"Data (/info)",     []() { showInfo(); }      },
            {"Status (/status)", []() { showStatus(); }    },
            {"Actions",          []() { actionsMenu(); }   },
            {"Set Host/IP",      []() { setHostMenu(); }   },
            {"Back",             [&done]() { done = true; }},
        };
        // loopOptions returns -1 on Esc/long-press back -> return to the glyph.
        if (loopOptions(options) < 0) done = true;
    }
}

// ---- full-screen House glyph (home view + ambient alert surface) ---------
// Force a FULL refresh (not partial) and flush now.
static void einkFullCommit(void) {
    einkRequestFullRefresh();
    tft.flushEinkIfDirty(0, true);
}

static int glyphSize(void) {
    int dim = (tftWidth < tftHeight) ? tftWidth : tftHeight;
    return (int)(dim * 0.64f);
}
static int glyphStroke(void) {
    int dim = (tftWidth < tftHeight) ? tftWidth : tftHeight;
    return (int)(dim * 0.040f) + 1;
}

// Vector glyph (crisper on this panel than the baked bitmap), forced full refresh.
static void drawGlyphFrame(bool flip, uint16_t fg, uint16_t bg) {
    tft.fillScreen(bg);
    drawHouseGlyph(tftWidth / 2, tftHeight / 2, glyphSize(), glyphStroke(), fg, bg, flip);
    einkFullCommit();
}

// One genuine full-flicker refresh of the current framebuffer. The GDEW0154 panel
// only reloads its flicker LUT (clean invert-several-times update) on a transition
// INTO epd_quality, so we bounce fast->quality to force a real flicker each call.
static void flickerNow(void) {
    M5.Display.setEpdMode(m5gfx::epd_mode_t::epd_fast);
    M5.Display.display(0, 0, 1, 1);
    M5.Display.setEpdMode(m5gfx::epd_mode_t::epd_quality);
    M5.Display.display(0, 0, tftWidth, tftHeight);
}

static bool g_glyphInvert = false; // toggled by power double-click

static void drawFullGlyph(bool flip) {
    // First entry: deep-clean the panel with several REAL flickers (each a mode
    // change) to clear physical image retention in the pillar columns. Subsequent
    // redraws use a single flicker so it doesn't strobe constantly.
    static bool deepCleaned = false;
    if (!deepCleaned) {
        deepCleaned = true;
        for (int i = 0; i < 6; i++) {
            M5.Display.fillScreen((i & 1) ? bruceConfig.bgColor : bruceConfig.priColor);
            flickerNow();
        }
    }
    // Default: white House on black. Inverted: black House on white. The invert
    // itself is a full-flicker refresh, so it doubles as a manual de-ghost.
    uint16_t bg = g_glyphInvert ? bruceConfig.bgColor : bruceConfig.priColor;
    uint16_t fg = g_glyphInvert ? bruceConfig.priColor : bruceConfig.bgColor;
    tft.fillScreen(bg);
    drawHouseGlyph(tftWidth / 2, tftHeight / 2, glyphSize(), glyphStroke(), fg, bg, flip);
    flickerNow();
}

// Device hangs port-up while plugged in -> draw the glyph inverted so it reads
// upright. Uses "external power present" (stays true when the battery is full),
// not isCharging(). Weak symbol; false on boards without power sensing.
static bool safeCharging(void) { return isPluggedIn(); }

// Quiet hours: attention is allowed only in [10:00, 21:00) with a valid clock.
static bool attentionAllowed(void) {
#if defined(HAS_RTC)
    struct tm t = _rtc.getTimeStruct();
#else
    struct tm t = rtc.getTimeStruct();
#endif
    if (t.tm_year + 1900 < 2024) return false; // clock not set -> stay quiet
    return (t.tm_hour >= QUIET_START_HOUR && t.tm_hour < QUIET_END_HOUR);
}

// Poll Red Iris /alert. Non-empty / non-"none" body = an active alert message.
// Never opens the connect menu (idle poll must stay silent when WiFi is down).
static bool pollAlert(String &msg) {
    if (!WiFi.isConnected()) return false;
    String body;
    if (!httpGetText("/alert", body)) return false;
    body.trim();
    if (body.length() == 0 || body == "0" || body.equalsIgnoreCase("none") ||
        body.equalsIgnoreCase("ok") || body.equalsIgnoreCase("false"))
        return false;
    msg = body;
    return true;
}

static void doAttention(const String &msg, bool flip) {
    // e-ink flash: alternate inverted / normal a few times, with beeps.
    for (int k = 0; k < 3; k++) {
        bool inv = (k % 2 == 0);
        drawGlyphFrame(
            flip, inv ? bruceConfig.bgColor : bruceConfig.priColor,
            inv ? bruceConfig.priColor : bruceConfig.bgColor
        );
#if defined(BUZZ_PIN)
        _tone(2200, 160);
#endif
    }
    drawMainBorderWithTitle("Piranesi Alert");
    padprintln("");
    padprintln(msg);
    displayRedStripe("Select to ack");
    waitExitKey();
}

static String g_lastAlerted = "";
static bool maybeAlert(bool flip) {
    String msg;
    if (!pollAlert(msg)) {
        g_lastAlerted = "";
        return false;
    }
    if (!attentionAllowed()) return false;    // quiet hours / unknown clock
    if (msg == g_lastAlerted) return false;   // already alerted for this one
    g_lastAlerted = msg;
    doAttention(msg, flip);
    return true;
}

// ---- entry: launch to the full-screen glyph ------------------------------
// The glyph is the home view and an ambient alert surface: Select opens the
// menu, long-press back exits to the Bruce home carousel. When charging (hung
// port-up) it draws inverted so it reads upright. While idle it polls Red Iris
// /alert and, only between 10:00 and 21:00, flashes + beeps for a serious /
// time-sensitive alert from Piranesi.
void redirisApp(void) {
    loadConfig();
    PwrDoublePress = false; // drop any stale double-click
    bool flip = safeCharging();
    drawFullGlyph(flip);
    uint32_t tick = 0;
    for (uint32_t i = 0; i < IDLE_MAX_TICKS; i++) {
        // Power-button double click: invert the glyph (also a full-flicker refresh).
        if (PwrDoublePress) {
            PwrDoublePress = false;
            g_glyphInvert = !g_glyphInvert;
            drawFullGlyph(flip);
        }
        bool c = safeCharging();
        if (c != flip) {
            flip = c;
            drawFullGlyph(flip);
        }
        if (check(SelPress)) {
            mainMenuLoop();
            check(SelPress);
            check(EscPress); // drain residual presses from the menu
            PwrDoublePress = false;
            flip = safeCharging();
            drawFullGlyph(flip);
        }
        if (check(EscPress) || returnToMenu) return;
        if (tick % ALERT_POLL_TICKS == 0) {
            if (maybeAlert(flip)) drawFullGlyph(flip); // restore glyph after an alert
        }
        tick++;
        delay(100);
    }
}
