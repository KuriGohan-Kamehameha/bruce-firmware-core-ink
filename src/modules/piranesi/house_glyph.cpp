#include "house_glyph.h"
#if defined(PIRANESI_APP) // personal app — excluded from default/public builds

#include "core/display.h"
#include <globals.h>

// SVG content: x19..67 (w48), y28..72, centered at (43,50). Segment endpoints
// and vertex list (for round caps/joins) in SVG user units.
static const float kSeg[6][4] = {
    {23, 39, 43, 28}, {43, 28, 63, 39}, {30, 45, 30, 69},
    {43, 45, 43, 69}, {56, 45, 56, 69}, {19, 72, 67, 72},
};
static const float kCap[11][2] = {
    {23, 39}, {43, 28}, {63, 39}, {30, 45}, {30, 69}, {43, 45},
    {43, 69}, {56, 45}, {56, 69}, {19, 72}, {67, 72},
};

void drawHouseGlyph(int cx, int cy, int glyphW, int lw, uint16_t fg, uint16_t bg, bool flip) {
    if (lw < 2) lw = 2;
    float s = glyphW / 48.0f; // 48 = SVG content width
    // 180 rotation about (cx,cy) negates both offsets.
    auto MX = [&](float px) {
        float d = (px - 43.0f) * s;
        return cx + (int)(flip ? -d : d);
    };
    auto MY = [&](float py) {
        float d = (py - 50.0f) * s;
        return cy + (int)(flip ? -d : d);
    };
    for (int i = 0; i < 6; i++) {
        tft.drawWideLine(MX(kSeg[i][0]), MY(kSeg[i][1]), MX(kSeg[i][2]), MY(kSeg[i][3]), lw, fg, bg);
    }
    int r = lw / 2;
    for (int i = 0; i < 11; i++) tft.fillCircle(MX(kCap[i][0]), MY(kCap[i][1]), r, fg);
}

#endif // PIRANESI_APP
