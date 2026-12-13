#ifndef UI_MAIN_H
#define UI_MAIN_H

#include "ui_core.h"
#include "ui_widgets.h"
#include "ui_window.h"

/*
// USAGE EXAMPLE:
#include "ui_main.h"

using namespace ui;

int main() {
    Window win("Hub", 400, 380, true, true);

    bool open = true;
    Panel card(20, 20, 340, 250, 14);
    Button toggle(32, 28, 22, 22, "v", 6);
    Label title(62, 29, "Автокликер", Color(235, 240, 250), 17, true);
    Slider cps(32, 80, 316, 22, 1, 200, 150);

    while (true) {
        if (win.closed()) break;
        win.drag_area(60, 20, 260, 36);

        if (toggle.clicked()) {
            open = !open;
            toggle.text = open ? "v" : ">";
        }
        card.animate(open, 250.0f, 38.0f);

        win.clear();
        win.draw(card);
        win.begin_clip(card.x, card.y, card.w, card.height_int());
        win.draw(toggle);
        win.draw(title);
        win.draw(cps);
        win.end_clip();
        win.display();
    }
    return 0;
}
*/

#endif
