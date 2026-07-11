#include "PiranesiMenu.h"
#if defined(PIRANESI_APP) // personal app — excluded from default/public builds

#include "modules/piranesi/house_glyph.h"
#include "modules/piranesi/rediris_app.h"

void PiranesiMenu::optionsMenu(void) { redirisApp(); }

void PiranesiMenu::drawIcon(float scale) {
    clearIconArea();
    int glyphW = (int)(iconAreaH * 0.66f * scale);  // large house, per photo
    int lw = (int)(iconAreaH * 0.040f * scale) + 1; // one point thicker
    if (lw < 3) lw = 3;
    drawHouseGlyph(iconCenterX, iconCenterY, glyphW, lw, bruceConfig.priColor, bruceConfig.bgColor, false);
}

#endif // PIRANESI_APP
