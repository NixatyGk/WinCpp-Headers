#ifndef UI_WIDGETS_H
#define UI_WIDGETS_H

#include <string>
#include <cmath>
#include "ui_core.h"

namespace ui {

    /// Text label widget
    struct Label {
        int x, y;
        std::string text;
        Color color;
        int font_size;
        bool bold;

        Label(int x, int y, const std::string& text, Color color = Color(230, 235, 245), int font_size = 17, bool bold = false)
            : x(x), y(y), text(text), color(color), font_size(font_size), bold(bold) {}
    };

    /// Rounded or circular button
    struct Button {
        int x, y, w, h;
        std::string text;
        int radius = 8;
        bool circle = false;

        Color bg_normal = Color(38, 64, 105);
        Color bg_hover = Color(50, 84, 138);
        Color bg_pressed = Color(28, 48, 80);
        Color border = Color(0, 0, 0);
        bool has_border = false;
        Color text_color = Color(240, 245, 255);
        int font_size = 16;

        bool hovered = false;
        bool pressed = false;
        bool is_clicked = false;

        Button(int x, int y, int w, int h, const std::string& text, int radius = 8, Color bg = Color(38, 64, 105))
            : x(x), y(y), w(w), h(h), text(text), radius(radius), bg_normal(bg) {
            bg_hover = Color(
                (unsigned char)clamp_val(bg.r + 18, 0, 255),
                (unsigned char)clamp_val(bg.g + 22, 0, 255),
                (unsigned char)clamp_val(bg.b + 30, 0, 255)
            );
            bg_pressed = Color(
                (unsigned char)clamp_val(bg.r - 12, 0, 255),
                (unsigned char)clamp_val(bg.g - 15, 0, 255),
                (unsigned char)clamp_val(bg.b - 20, 0, 255)
            );
        }

        bool clicked() const { return is_clicked; }
        Button& set_border(Color c) { border = c; has_border = true; return *this; }
        Button& set_circle(bool enable = true) { circle = enable; return *this; }
    };

    /// Container panel with smooth height animation
    struct Panel {
        int x, y, w;
        float h;
        int radius = 12;
        Color bg = Color(20, 25, 36);
        Color border = Color(85, 185, 185);
        bool has_border = true;

        Panel(int x, int y, int w, float h, int radius = 12, Color bg = Color(20, 25, 36), Color border = Color(85, 185, 185))
            : x(x), y(y), w(w), h(h), radius(radius), bg(bg), border(border) {}

        void animate(bool is_open, float open_h, float closed_h = 36.0f, float speed = 0.22f) {
            h = lerp(h, is_open ? open_h : closed_h, speed);
        }

        int height_int() const { return (int)std::round(h); }
    };

    /// Horizontal value slider
    struct Slider {
        int x, y, w, h;
        int min_val, max_val, value;
        bool show_value = true;
        bool dragging = false;

        Color track_color = Color(26, 30, 42);
        Color thumb_color = Color(65, 130, 240);
        Color text_color = Color(240, 245, 255);

        Slider(int x, int y, int w, int h, int min_val, int max_val, int initial_val)
            : x(x), y(y), w(w), h(h), min_val(min_val), max_val(max_val), value(initial_val) {}
    };

    /// Checkbox toggle widget
    struct CheckBox {
        int x, y;
        std::string text;
        bool checked;
        bool is_clicked = false;
        Color active_color = Color(56, 118, 225);

        CheckBox(int x, int y, const std::string& text, bool initial = false)
            : x(x), y(y), text(text), checked(initial) {}

        bool toggled() const { return is_clicked; }
    };

}

#endif
