#pragma once
#include <windows.h>

// Keep the original frame and bounds for a return to Windowed on this monitor.
struct DesktopWindow {
    HWND owner{};
    LONG frame{};
    RECT bounds{};
    bool zoomed{};

    static constexpr LONG decorations = WS_CAPTION | WS_THICKFRAME;
    static constexpr UINT flags = SWP_FRAMECHANGED | SWP_NOZORDER | SWP_NOACTIVATE;

    static bool style(HWND hwnd, LONG value) {
        SetLastError(0);
        return SetWindowLongW(hwnd, GWL_STYLE, value) || GetLastError() == 0;
    }

    bool restore() {
        if (!owner) return true;
        HWND hwnd = owner;
        if (!IsWindow(hwnd)) { owner = nullptr; return true; }
        if (!style(hwnd, (GetWindowLongW(hwnd, GWL_STYLE) & ~decorations) | frame)) return false;
        if (!SetWindowPos(hwnd, nullptr, bounds.left, bounds.top, bounds.right - bounds.left,
                          bounds.bottom - bounds.top, flags)) return false;
        owner = nullptr;
        if (zoomed) ShowWindow(hwnd, SW_MAXIMIZE);
        return true;
    }

    bool fit(HWND hwnd) {
        MONITORINFO info{};
        info.cbSize = sizeof(info);
        if (!GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &info)) return false;
        const RECT& target = info.rcMonitor;
        if (owner != hwnd) {
            zoomed = IsZoomed(hwnd) != FALSE;
            if (zoomed) ShowWindow(hwnd, SW_RESTORE);
            if (!GetWindowRect(hwnd, &bounds)) return false;
            frame = GetWindowLongW(hwnd, GWL_STYLE) & decorations;
            owner = hwnd;
        }
        const LONG current = GetWindowLongW(hwnd, GWL_STYLE);
        RECT rect{};
        if (!(current & decorations) && GetWindowRect(hwnd, &rect) && EqualRect(&rect, &target)) return true;
        if (!style(hwnd, current & ~decorations) ||
            !SetWindowPos(hwnd, nullptr, target.left, target.top, target.right - target.left,
                          target.bottom - target.top, flags)) {
            restore();
            return false;
        }
        return true;
    }
};
