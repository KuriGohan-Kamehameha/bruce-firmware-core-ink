#ifndef __PIRANESI_MENU_H__
#define __PIRANESI_MENU_H__

#include "MenuItemInterface.h"

class PiranesiMenu : public MenuItemInterface {
public:
    PiranesiMenu() : MenuItemInterface("Piranesi") {}

    void optionsMenu(void);
    void drawIcon(float scale);
    bool hasTheme() { return false; }
    String themePath() { return ""; }
};

#endif // __PIRANESI_MENU_H__
