#ifndef UI_CORE_H
#define UI_CORE_H

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <string>
#include <cmath>

namespace ui {

    inline std::wstring to_wide(const std::string& s) {
        if (s.empty()) return L"";
        int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
        std::wstring out(len - 1, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &out[0], len);
        return out;
    }

    inline float lerp(float current, float target, float speed = 0.2f) {
        if (std::fabs(target - current) < 0.5f) return target;
        return current + (target - current) * speed;
    }

    template <typename T>
    inline T clamp_val(T val, T lo, T hi) {
        return (val < lo) ? lo : ((val > hi) ? hi : val);
    }

    /// RGB color helper
    struct Color {
        unsigned char r, g, b;
        Color(unsigned char r = 255, unsigned char g = 255, unsigned char b = 255) : r(r), g(g), b(b) {}
        COLORREF ref() const { return RGB(r, g, b); }
    };

    namespace gdi {
        inline void round_box(HDC dc, int x, int y, int w, int h, int rad, Color fill, Color stroke, bool circle = false) {
            HBRUSH br = CreateSolidBrush(fill.ref());
            HPEN pen = CreatePen(PS_SOLID, 1, stroke.ref());
            HGDIOBJ old_b = SelectObject(dc, br);
            HGDIOBJ old_p = SelectObject(dc, pen);

            if (circle) Ellipse(dc, x, y, x + w, y + h);
            else RoundRect(dc, x, y, x + w, y + h, rad, rad);

            SelectObject(dc, old_b);
            SelectObject(dc, old_p);
            DeleteObject(br);
            DeleteObject(pen);
        }

        inline void fill_box(HDC dc, int x, int y, int w, int h, Color fill) {
            HBRUSH br = CreateSolidBrush(fill.ref());
            RECT rc = { x, y, x + w, y + h };
            FillRect(dc, &rc, br);
            DeleteObject(br);
        }

        inline void text(HDC dc, const std::string& str, RECT rc, Color col, int size, bool bold, UINT fmt) {
            if (str.empty()) return;
            HFONT f = CreateFontW(size, 0, 0, 0, bold ? FW_SEMIBOLD : FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            HGDIOBJ old_f = SelectObject(dc, f);
            SetTextColor(dc, col.ref());

            std::wstring ws = to_wide(str);
            DrawTextW(dc, ws.c_str(), (int)ws.size(), &rc, fmt);

            SelectObject(dc, old_f);
            DeleteObject(f);
        }
    }

}

#endif
