// Piranesi Red Iris client for M5Stack CoreInk.
//
// P10 RELAXATIONS: interactive UI loops (menu / key-wait) are event-driven and
// terminate on user input; each carries an explicit hard iteration ceiling as a
// runaway guard, satisfying "fixed upper bound on loops" in spirit for a UI.
#include "rediris_app.h"

#include "core/display.h"
#include "core/mykeyboard.h"
#include "core/wifi/wifi_common.h"
#include "rediris_commands.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <LittleFS.h>
#include <WiFi.h>
#include <globals.h>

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
static const uint32_t KEYWAIT_MAX_TICKS = 600000UL; // 10ms each => ~100 min guard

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

// ---- entry ---------------------------------------------------------------
void redirisApp(void) {
    loadConfig();
    // The menu always opens; each network action ensures WiFi lazily (see
    // ensureWifi) so a stale wifiConnected flag can never block the whole app.
    bool done = false;
    for (uint8_t guard = 0; guard < 250 && !done && !returnToMenu; guard++) {
        std::vector<Option> options = {
            {"Data (/info)",     []() { showInfo(); }      },
            {"Status (/status)", []() { showStatus(); }    },
            {"Actions",          []() { actionsMenu(); }   },
            {"Set Host/IP",      []() { setHostMenu(); }   },
            {"Back",             [&done]() { done = true; }},
        };
        // loopOptions returns -1 when Esc / long-press back is pressed;
        // exit the app to the home carousel instead of re-showing the menu.
        if (loopOptions(options) < 0) done = true;
    }
}
