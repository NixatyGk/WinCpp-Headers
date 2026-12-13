#ifndef WIN_PROCCES_H
#define WIN_PROCCES_H

#include <windows.h>
#include <tlhelp32.h>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>

namespace win_procces {

    struct ProcInfo {
        DWORD pid;
        std::string name;
    };

    inline std::wstring to_wide(const std::string& s) {
        if (s.empty()) return L"";
        int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
        std::wstring res(len - 1, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &res[0], len);
        return res;
    }

    inline std::string to_utf8(const std::wstring& ws) {
        if (ws.empty()) return "";
        int len = WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), -1, nullptr, 0, nullptr, nullptr);
        std::string res(len - 1, '\0');
        WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), -1, &res[0], len, nullptr, nullptr);
        return res;
    }

    inline std::string to_lower(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
            });
        return s;
    }

    // Pass empty filter to list all running processes
    inline std::vector<ProcInfo> find(const std::string& filter = "", bool exact_match = false) {
        std::vector<ProcInfo> list;
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE) return list;

        PROCESSENTRY32W pe{};
        pe.dwSize = sizeof(pe);

        std::string target = to_lower(filter);

        if (Process32FirstW(snap, &pe)) {
            do {
                std::string exe = to_utf8(pe.szExeFile);
                if (target.empty()) {
                    list.push_back({ pe.th32ProcessID, exe });
                }
                else {
                    std::string low = to_lower(exe);
                    bool match = exact_match ? (low == target) : (low.find(target) != std::string::npos);
                    if (match) {
                        list.push_back({ pe.th32ProcessID, exe });
                    }
                }
            } while (Process32NextW(snap, &pe));
        }

        CloseHandle(snap);
        return list;
    }

    inline bool is_running(const std::string& exe_name) {
        return !find(exe_name, true).empty();
    }

    inline bool kill_pid(DWORD pid, UINT exit_code = 1) {
        HANDLE hProc = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
        if (!hProc) return false;
        BOOL ok = TerminateProcess(hProc, exit_code);
        CloseHandle(hProc);
        return ok != 0;
    }

    inline int kill_name(const std::string& exe_name, bool exact_match = true) {
        auto matches = find(exe_name, exact_match);
        int killed = 0;
        for (const auto& p : matches) {
            if (kill_pid(p.pid)) ++killed;
        }
        return killed;
    }

    inline bool start(
        const std::string& cmd_line,
        bool hidden = false,
        bool wait = false,
        DWORD* out_pid = nullptr
    ) {
        std::wstring wcmd = to_wide(cmd_line);
        if (wcmd.empty()) return false;

        STARTUPINFOW si{};
        si.cb = sizeof(si);
        if (hidden) {
            si.dwFlags = STARTF_USESHOWWINDOW;
            si.wShowWindow = SW_HIDE;
        }

        PROCESS_INFORMATION pi{};
        // CreateProcessW requires a modifiable buffer for command line
        std::vector<wchar_t> buf(wcmd.begin(), wcmd.end());
        buf.push_back(L'\0');

        if (!CreateProcessW(nullptr, buf.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
            return false;
        }

        if (out_pid) *out_pid = pi.dwProcessId;
        if (wait) WaitForSingleObject(pi.hProcess, INFINITE);

        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        return true;
    }

}

/*
// USAGE EXAMPLE:
#include <iostream>
#include "win_procces.h"

int main() {
    // Start a process (cmd_line, hidden, wait, out_pid)
    DWORD pid = 0;
    win_procces::start("notepad.exe", false, false, &pid);

    // Search processes by partial name (or pass "" for all)
    for (const auto& p : win_procces::find("note")) {
        std::cout << p.name << " -> PID: " << p.pid << "\n";
    }

    // Check & kill by name
    if (win_procces::is_running("notepad.exe")) {
        int closed = win_procces::kill_name("notepad.exe");
        std::cout << "Closed: " << closed << "\n";
    }
    return 0;
}
*/

#endif
