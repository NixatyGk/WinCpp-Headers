#ifndef WIN_BOOT_LOG_H
#define WIN_BOOT_LOG_H

#include <windows.h>
#include <winevt.h>
#include <string>
#include <vector>
#include <ostream>
#include <cstdio>

#pragma comment(lib, "wevtapi.lib")

namespace wbl {

    enum EvKind {
        EV_COLD_BOOT = 12,
        EV_FAST_BOOT = 1,
        EV_SHUTDOWN = 1074
    };

    struct LogEntry {
        SYSTEMTIME st;
        EvKind kind;
        std::string sep;

        std::string get_date() const {
            char buf[16];
            std::snprintf(buf, sizeof(buf), "%02d.%02d.%04d", st.wDay, st.wMonth, st.wYear);
            return std::string(buf);
        }

        std::string get_time() const {
            char buf[16];
            std::snprintf(buf, sizeof(buf), "%02d:%02d:%02d", st.wHour, st.wMinute, st.wSecond);
            return std::string(buf);
        }

        std::string to_str() const {
            const char* label = "unknown";
            if (kind == EV_COLD_BOOT) label = "boot (cold)";
            else if (kind == EV_FAST_BOOT) label = "boot (fast)";
            else if (kind == EV_SHUTDOWN) label = "shutdown";

            return get_date() + " " + get_time() + sep + label;
        }
    };

    inline std::ostream& operator<<(std::ostream& out, const LogEntry& item) {
        return out << item.to_str();
    }

    inline std::vector<LogEntry> fetch_boot_logs(
        int days_back = 7,
        const std::string& day_filter = "",
        bool want_fast_boot = true,
        bool want_shutdown = true,
        const std::string& sep = " | ",
        DWORD* last_err = nullptr
    ) {
        std::vector<LogEntry> out;
        if (days_back < 1) days_back = 1;

        unsigned long long span_ms = static_cast<unsigned long long>(days_back) * 86400000ULL;

        std::wstring xpath = L"*[System[((EventID=1074) or "
            L"(EventID=12 and Provider[@Name='Microsoft-Windows-Kernel-General']) or "
            L"(EventID=1 and Provider[@Name='Microsoft-Windows-Power-Troubleshooter'])) and "
            L"TimeCreated[timediff(@SystemTime) <= " + std::to_wstring(span_ms) + L"]]]";

        EVT_HANDLE hQuery = EvtQuery(NULL, L"System", xpath.c_str(), EvtQueryChannelPath | EvtQueryReverseDirection);
        if (!hQuery) {
            if (last_err) *last_err = GetLastError();
            return out;
        }

        LPCWSTR fields[] = { L"Event/System/EventID", L"Event/System/TimeCreated/@SystemTime" };
        EVT_HANDLE hCtx = EvtCreateRenderContext(2, fields, EvtRenderContextValues);
        if (!hCtx) {
            if (last_err) *last_err = GetLastError();
            EvtClose(hQuery);
            return out;
        }

        EVT_HANDLE batch[64];
        DWORD count = 0;

        while (EvtNext(hQuery, 64, batch, INFINITE, 0, &count)) {
            for (DWORD i = 0; i < count; ++i) {
                DWORD needed = 0, props = 0;
                EvtRender(hCtx, batch[i], EvtRenderEventValues, 0, NULL, &needed, &props);

                if (needed > 0) {
                    std::vector<BYTE> raw_buf(needed);
                    PEVT_VARIANT vals = reinterpret_cast<PEVT_VARIANT>(raw_buf.data());

                    if (EvtRender(hCtx, batch[i], EvtRenderEventValues, needed, vals, &needed, &props)) {
                        unsigned int id = vals[0].UInt16Val;

                        if ((id == 1 && !want_fast_boot) || (id == 1074 && !want_shutdown)) {
                            EvtClose(batch[i]);
                            continue;
                        }

                        LogEntry entry;
                        entry.kind = static_cast<EvKind>(id);
                        entry.sep = sep;

                        FILETIME ft_utc, ft_loc;
                        ft_utc.dwLowDateTime = static_cast<DWORD>(vals[1].FileTimeVal);
                        ft_utc.dwHighDateTime = static_cast<DWORD>(vals[1].FileTimeVal >> 32);
                        FileTimeToLocalFileTime(&ft_utc, &ft_loc);
                        FileTimeToSystemTime(&ft_loc, &entry.st);

                        if (day_filter.empty() || entry.get_date() == day_filter) {
                            out.push_back(entry);
                        }
                    }
                }
                EvtClose(batch[i]);
            }
        }

        EvtClose(hCtx);
        EvtClose(hQuery);
        if (last_err) *last_err = ERROR_SUCCESS;
        return out;
    }

    inline std::vector<std::string> get_day_strings(
        const std::string& day_filter,
        int days_back = 30,
        bool want_fast_boot = true,
        bool want_shutdown = true,
        const std::string& sep = " | "
    ) {
        std::vector<std::string> lines;
        auto list = fetch_boot_logs(days_back, day_filter, want_fast_boot, want_shutdown, sep);
        for (size_t i = 0; i < list.size(); ++i) {
            lines.push_back(list[i].to_str());
        }
        return lines;
    }

}

/*
// USAGE EXAMPLE:
#include <iostream>
#include "win_boot_log.h"

int main() {
    // 1. Print all boot/shutdown events for the last 7 days
    for (const auto& e : wbl::fetch_boot_logs(7)) {
        std::cout << e << "\n";
    }

    // 2. Get string logs for a single specific date ("DD.MM.YYYY")
    auto day_logs = wbl::get_day_strings("13.12.2026", 30, true, true, " -> ");
    for (const auto& line : day_logs) {
        std::cout << line << "\n";
    }
    return 0;
}
*/

#endif
