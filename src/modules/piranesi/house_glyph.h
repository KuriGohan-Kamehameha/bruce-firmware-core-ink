#ifndef __HOUSE_GLYPH_H__
#define __HOUSE_GLYPH_H__

#include <stdint.h>

// Draw the House of Piranesi glyph (roof peak, three pillars, base) centered at
// (cx,cy), sized so the glyph is glyphW px wide, stroke lw px, with round caps.
// flip=true rotates it 180 (for the port-up charging orientation). Faithful to
// House_of_Piranesi.svg proportions.
void drawHouseGlyph(int cx, int cy, int glyphW, int lw, uint16_t fg, uint16_t bg, bool flip);

#endif // __HOUSE_GLYPH_H__
