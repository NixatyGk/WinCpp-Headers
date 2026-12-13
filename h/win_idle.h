#ifndef WIN_IDLE_H
#define WIN_IDLE_H

#include <windows.h>
#include <string>
#include <cstdio>

namespace win_idle {

    struct IdleInfo {
        unsigned long long total_ms;
        unsigned int hours;
        unsigned int minutes;
        unsigned int seconds;

        std::string str() const {
            char buf[32];
            std::snprintf(buf, sizeof(buf), "%02u:%02u:%02u", hours, minutes, seconds);
            return std::string(buf);
        }
    };

    inline IdleInfo get_idle_time(DWORD* err_code = nullptr) {
        IdleInfo info{};
        LASTINPUTINFO lii{};
        lii.cbSize = sizeof(LASTINPUTINFO);

        if (!GetLastInputInfo(&lii)) {
            if (err_code) *err_code = GetLastError();
            return info;
        }

        // GetTickCount64 avoids the 49.7-day wrap-around bug of GetTickCount
        unsigned long long now = GetTickCount64();
        unsigned long long last = static_cast<unsigned long long>(lii.dwTime);

        if (now >= last) {
            info.total_ms = now - last;
        }
        else {
            info.total_ms = (0xFFFFFFFFULL - last) + now;
        }

        unsigned long long total_sec = info.total_ms / 1000ULL;
        info.hours = static_cast<unsigned int>(total_sec / 3600ULL);
        info.minutes = static_cast<unsigned int>((total_sec % 3600ULL) / 60ULL);
        info.seconds = static_cast<unsigned int>(total_sec % 60ULL);

        if (err_code) *err_code = ERROR_SUCCESS;
        return info;
    }

    inline bool is_afk(unsigned int threshold_seconds) {
        return (get_idle_time().total_ms / 1000ULL) >= threshold_seconds;
    }

}

/*
// USAGE EXAMPLE:
#include <iostream>
#include "win_idle.h"

int main() {
    auto info = win_idle::get_idle_time();
    std::cout << "Idle: " << info.str() << " (" << info.total_ms << " ms)\n";

    if (win_idle::is_afk(60)) {
        std::cout << "User has been AFK for at least 1 minute\n";
    }
    return 0;
}
*/

#endif
