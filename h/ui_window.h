#ifndef UI_WINDOW_H
#define UI_WINDOW_H

#include "ui_core.h"
#include "ui_widgets.h"

#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")

namespace ui {

    /// Main application window with double-buffered rendering
    class Window {
    private:
        HWND hwnd = nullptr;
        HDC mem_dc = nullptr;
        HBITMAP mem_bmp = nullptr;
        int width = 0, height = 0;
        bool open = false, polled = false;

        int mx = -1, my = -1;
        bool m_down = false, m_press = false, m_rel = false;
        bool dragging = false;
        POINT drag_off{};

        static LRESULT CALLBACK wnd_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
            Window* self = (Window*)GetWindowLongPtrW(h, GWLP_USERDATA);
            if (self) {
                if (msg == WM_CLOSE || msg == WM_DESTROY) { self->open = false; return 0; }
                if (msg == WM_MOUSEMOVE) {
                    self->mx = (short)LOWORD(lp);
                    self->my = (short)HIWORD(lp);
                    if (self->dragging) {
                        POINT pt; GetCursorPos(&pt);
                        SetWindowPos(h, nullptr, pt.x - self->drag_off.x, pt.y - self->drag_off.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
                    }
                    return 0;
                }
                if (msg == WM_LBUTTONDOWN) { self->m_down = self->m_press = true; SetCapture(h); return 0; }
                if (msg == WM_LBUTTONUP && self->m_down) {
                    self->m_down = self->dragging = false;
                    self->m_rel = true;
                    ReleaseCapture();
                    return 0;
                }
            }
            return DefWindowProcW(h, msg, wp, lp);
        }

        void poll() {
            if (polled) return;
            polled = true;
            m_press = m_rel = false;
            MSG msg;
            while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
                if (msg.message == WM_QUIT) open = false;
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
            if (open) Sleep(8);
        }

    public:
        /// Creates a window (borderless = true hides standard Windows frame)
        Window(const std::string& title, int w, int h, bool borderless = false, bool topmost = false) : width(w), height(h) {
            WNDCLASSEXW wc{ sizeof(wc), 0, wnd_proc, 0, 0, GetModuleHandleW(nullptr), nullptr, LoadCursorW(nullptr, IDC_ARROW), nullptr, nullptr, L"WinUiHubClass", nullptr };
            RegisterClassExW(&wc);

            DWORD style = borderless ? WS_POPUP : (WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX);
            DWORD ex = topmost ? WS_EX_TOPMOST : 0;
            RECT rc = { 0, 0, w, h };
            AdjustWindowRectEx(&rc, style, FALSE, ex);

            hwnd = CreateWindowExW(ex, wc.lpszClassName, to_wide(title).c_str(), style, CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top, nullptr, nullptr, wc.hInstance, nullptr);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)this);

            HDC sdc = GetDC(hwnd);
            mem_dc = CreateCompatibleDC(sdc);
            mem_bmp = CreateCompatibleBitmap(sdc, w, h);
            SelectObject(mem_dc, mem_bmp);
            SetBkMode(mem_dc, TRANSPARENT);
            ReleaseDC(hwnd, sdc);

            ShowWindow(hwnd, SW_SHOW);
            UpdateWindow(hwnd);
            open = true;
        }

        ~Window() {
            if (mem_bmp) DeleteObject(mem_bmp);
            if (mem_dc) DeleteDC(mem_dc);
            if (hwnd) DestroyWindow(hwnd);
        }

        bool is_open() { poll(); return open; }
        bool closed() { poll(); return !open; }
        void close() { open = false; }

        void set_pos(int x, int y) { SetWindowPos(hwnd, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER); }
        void set_topmost(bool on) { SetWindowPos(hwnd, on ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE); }

        void drag_area(int x, int y, int w, int h) {
            if (m_press && mx >= x && mx <= x + w && my >= y && my <= y + h) {
                dragging = true;
                POINT pt; RECT wr;
                GetCursorPos(&pt); GetWindowRect(hwnd, &wr);
                drag_off = { pt.x - wr.left, pt.y - wr.top };
            }
        }

        void begin_clip(int x, int y, int w, int h) {
            HRGN rgn = CreateRectRgn(x, y, x + w, y + h);
            SelectClipRgn(mem_dc, rgn);
            DeleteObject(rgn);
        }
        void end_clip() { SelectClipRgn(mem_dc, nullptr); }

        void clear(Color bg = Color(18, 22, 30)) { gdi::fill_box(mem_dc, 0, 0, width, height, bg); }

        void draw(const Panel& p) {
            if (p.height_int() > 0)
                gdi::round_box(mem_dc, p.x, p.y, p.w, p.height_int(), p.radius, p.bg, p.has_border ? p.border : p.bg);
        }

        void draw(const Label& l) {
            gdi::text(mem_dc, l.text, { l.x, l.y, width, height }, l.color, l.font_size, l.bold, DT_LEFT | DT_TOP | DT_SINGLELINE);
        }

        void draw(Button& b) {
            b.hovered = (mx >= b.x && mx <= b.x + b.w && my >= b.y && my <= b.y + b.h);
            b.pressed = b.hovered && m_down;
            b.is_clicked = b.hovered && m_rel;

            Color c = b.pressed ? b.bg_pressed : (b.hovered ? b.bg_hover : b.bg_normal);
            gdi::round_box(mem_dc, b.x, b.y, b.w, b.h, b.radius, c, b.has_border ? b.border : c, b.circle);
            gdi::text(mem_dc, b.text, { b.x, b.y, b.x + b.w, b.y + b.h }, b.text_color, b.font_size, false, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }

        void draw(Slider& s) {
            bool over = (mx >= s.x && mx <= s.x + s.w && my >= s.y - 4 && my <= s.y + s.h + 4);
            if (over && m_press) s.dragging = true;
            if (!m_down) s.dragging = false;

            if (s.dragging && s.w > 0) {
                float r = clamp_val((float)(mx - s.x) / (float)s.w, 0.0f, 1.0f);
                s.value = s.min_val + (int)std::round(r * (s.max_val - s.min_val));
            }

            gdi::fill_box(mem_dc, s.x, s.y, s.w, s.h, s.track_color);
            float norm = (s.max_val > s.min_val) ? (float)(s.value - s.min_val) / (float)(s.max_val - s.min_val) : 0.0f;
            int tx = s.x + (int)(norm * (s.w - 12));
            gdi::fill_box(mem_dc, tx, s.y, 12, s.h, s.thumb_color);

            if (s.show_value)
                gdi::text(mem_dc, std::to_string(s.value), { s.x, s.y, s.x + s.w, s.y + s.h }, s.text_color, 15, false, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }

        void draw(CheckBox& chk) {
            int sz = 18;
            bool over = (mx >= chk.x && mx <= chk.x + sz + 140 && my >= chk.y && my <= chk.y + sz);
            chk.is_clicked = over && m_rel;
            if (chk.is_clicked) chk.checked = !chk.checked;

            gdi::round_box(mem_dc, chk.x, chk.y, sz, sz, 5, chk.checked ? chk.active_color : Color(32, 38, 52), Color(85, 100, 125));
            if (chk.checked) {
                HPEN pen = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
                HGDIOBJ old = SelectObject(mem_dc, pen);
                MoveToEx(mem_dc, chk.x + 4, chk.y + 9, nullptr);
                LineTo(mem_dc, chk.x + 8, chk.y + 13);
                LineTo(mem_dc, chk.x + 14, chk.y + 5);
                SelectObject(mem_dc, old);
                DeleteObject(pen);
            }
            gdi::text(mem_dc, chk.text, { chk.x + sz + 8, chk.y, width, height }, Color(230, 235, 245), 16, false, DT_LEFT | DT_TOP | DT_SINGLELINE);
        }

        void display() {
            HDC sdc = GetDC(hwnd);
            BitBlt(sdc, 0, 0, width, height, mem_dc, 0, 0, SRCCOPY);
            ReleaseDC(hwnd, sdc);
            polled = false;
        }
    };

}

#endif
