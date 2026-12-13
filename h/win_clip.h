#ifndef WIN_CLIP_H
#define WIN_CLIP_H

#include <windows.h>
#include <string>

namespace win_clip {

    inline bool set_text(const std::string& utf8_text) {
        if (!OpenClipboard(nullptr)) return false;
        EmptyClipboard();

        int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8_text.c_str(), -1, nullptr, 0);
        if (wlen <= 0) {
            CloseClipboard();
            return false;
        }

        HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, wlen * sizeof(wchar_t));
        if (!hMem) {
            CloseClipboard();
            return false;
        }

        wchar_t* ptr = static_cast<wchar_t*>(GlobalLock(hMem));
        if (ptr) {
            MultiByteToWideChar(CP_UTF8, 0, utf8_text.c_str(), -1, ptr, wlen);
            GlobalUnlock(hMem);
            SetClipboardData(CF_UNICODETEXT, hMem);
        }
        else {
            GlobalFree(hMem);
        }

        CloseClipboard();
        return ptr != nullptr;
    }

    inline std::string get_text() {
        if (!IsClipboardFormatAvailable(CF_UNICODETEXT)) return "";
        if (!OpenClipboard(nullptr)) return "";

        std::string result;
        HANDLE hData = GetClipboardData(CF_UNICODETEXT);
        if (hData) {
            const wchar_t* ptr = static_cast<const wchar_t*>(GlobalLock(hData));
            if (ptr) {
                int len = WideCharToMultiByte(CP_UTF8, 0, ptr, -1, nullptr, 0, nullptr, nullptr);
                if (len > 1) {
                    result.resize(len - 1);
                    WideCharToMultiByte(CP_UTF8, 0, ptr, -1, &result[0], len, nullptr, nullptr);
                }
                GlobalUnlock(hData);
            }
        }

        CloseClipboard();
        return result;
    }

    inline bool clear() {
        if (!OpenClipboard(nullptr)) return false;
        BOOL ok = EmptyClipboard();
        CloseClipboard();
        return ok != 0;
    }

    // Increments every time clipboard contents change; useful for lightweight polling
    inline DWORD sequence_number() {
        return GetClipboardSequenceNumber();
    }

}

/*
// USAGE EXAMPLE:
#include <iostream>
#include "win_clip.h"

int main() {
    DWORD seq = win_clip::sequence_number();

    win_clip::set_text("Hello from C++!");

    if (win_clip::sequence_number() != seq) {
        std::cout << "Clipboard text: " << win_clip::get_text() << "\n";
    }

    win_clip::clear();
    return 0;
}
*/

#endif
