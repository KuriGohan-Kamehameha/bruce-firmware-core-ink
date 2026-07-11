#include "PiranesiMenu.h"

#include "modules/piranesi/rediris_app.h"

void PiranesiMenu::optionsMenu(void) { redirisApp(); }

void PiranesiMenu::drawIcon(float scale) {
    clearIconArea();
    // House of Piranesi glyph (House_of_Piranesi.svg): roof peak, three pillars,
    // base line. SVG content spans x19..67 / y28..72, centered at (43,50), with
    // stroke-width 5.5 and round caps/joins. Rendered faithful to those
    // proportions, scaled + centered; B&W on e-ink.
    const float cx = 43.0f, cy = 50.0f;
    // Scale off the SVG *viewBox* (86x112), not the glyph bbox (48x44): the SVG's
    // stroke-width 5.5 is relative to the full frame. Fitting only the glyph bbox
    // inflated the stroke. Fit viewBox height to the icon, then thin for the
    // low-res e-ink panel (0.75x of the vector weight) so it doesn't read heavy.
    float s = (iconAreaH * 0.95f * scale) / 112.0f;
    int lw = (int)(5.5f * 0.75f * s);
    if (lw < 2) lw = 2;
    const uint16_t fg = bruceConfig.priColor, bg = bruceConfig.bgColor;
    auto X = [&](float px) { return (int)(iconCenterX + (px - cx) * s); };
    auto Y = [&](float py) { return (int)(iconCenterY + (py - cy) * s); };
    tft.drawWideLine(X(23), Y(39), X(43), Y(28), lw, fg, bg); // roof left
    tft.drawWideLine(X(43), Y(28), X(63), Y(39), lw, fg, bg); // roof right
    tft.drawWideLine(X(30), Y(45), X(30), Y(69), lw, fg, bg); // pillar 1
    tft.drawWideLine(X(43), Y(45), X(43), Y(69), lw, fg, bg); // pillar 2
    tft.drawWideLine(X(56), Y(45), X(56), Y(69), lw, fg, bg); // pillar 3
    tft.drawWideLine(X(19), Y(72), X(67), Y(72), lw, fg, bg); // base
    // round caps + joins (stroke-linecap/linejoin: round)
    const int caps[][2] = {{23, 39}, {43, 28}, {63, 39}, {30, 45}, {30, 69}, {43, 45},
                           {43, 69}, {56, 45}, {56, 69}, {19, 72}, {67, 72}};
    int r = lw / 2;
    for (int i = 0; i < 11; i++) tft.fillCircle(X(caps[i][0]), Y(caps[i][1]), r, fg);
}
