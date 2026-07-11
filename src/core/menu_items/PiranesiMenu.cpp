#include "PiranesiMenu.h"

#include "modules/piranesi/rediris_app.h"

void PiranesiMenu::optionsMenu(void) { redirisApp(); }

void PiranesiMenu::drawIcon(float scale) {
    clearIconArea();
    int r = (int)(iconAreaH * 0.32);
    if (r < 6) r = 6;
    // Stylized iris: outer ring, inner ring, filled pupil (B&W friendly).
    tft.drawCircle(iconCenterX, iconCenterY, r, bruceConfig.priColor);
    tft.drawCircle(iconCenterX, iconCenterY, (int)(r * 0.66), bruceConfig.priColor);
    tft.fillCircle(iconCenterX, iconCenterY, (int)(r * 0.30), bruceConfig.priColor);
}
