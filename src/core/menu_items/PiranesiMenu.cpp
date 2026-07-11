#include "PiranesiMenu.h"

#include "modules/piranesi/rediris_app.h"

void PiranesiMenu::optionsMenu(void) { redirisApp(); }

void PiranesiMenu::drawIcon(float scale) {
    clearIconArea();
    // House of Piranesi glyph (House_of_Piranesi.svg): roof peak, three pillars,
    // base line. SVG content spans x19..67 / y28..72, centered at (43,50).
    // Mapped into the icon area, scaled + centered; B&W-friendly on e-ink.
    const float cx = 43.0f, cy = 50.0f, span = 48.0f;
    float s = (iconAreaH * 0.62f * scale) / span;
    int lw = (int)(2.4f * s); // thinner stroke than the SVG's bold 5.5
    if (lw < 2) lw = 2;
    if (lw > 5) lw = 5;
    const uint16_t fg = bruceConfig.priColor, bg = bruceConfig.bgColor;
    auto X = [&](float px) { return (int)(iconCenterX + (px - cx) * s); };
    auto Y = [&](float py) { return (int)(iconCenterY + (py - cy) * s); };
    tft.drawWideLine(X(23), Y(39), X(43), Y(28), lw, fg, bg); // roof left
    tft.drawWideLine(X(43), Y(28), X(63), Y(39), lw, fg, bg); // roof right
    tft.drawWideLine(X(30), Y(45), X(30), Y(69), lw, fg, bg); // pillar 1
    tft.drawWideLine(X(43), Y(45), X(43), Y(69), lw, fg, bg); // pillar 2
    tft.drawWideLine(X(56), Y(45), X(56), Y(69), lw, fg, bg); // pillar 3
    tft.drawWideLine(X(19), Y(72), X(67), Y(72), lw, fg, bg); // base
}
