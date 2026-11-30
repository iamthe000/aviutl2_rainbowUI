// Rainbow Hell: a deliberately obnoxious, click-through visual overlay for AviUtl2.
// It does not patch AviUtl2, intercept input, persist settings, or run outside AviUtl2.
#include <windows.h>
#include <cmath>
#include <cstdint>

#include "plugin2.h"

namespace {
constexpr wchar_t kName[] = L"Rainbow Hell";
constexpr wchar_t kOverlayClass[] = L"AviUtl2RainbowHellOverlay";
constexpr UINT_PTR kTimerId = 0xBEEF;
constexpr UINT kTimerMs = 33; // 30 FPS is plenty for a bad joke.

HINSTANCE g_module = nullptr;
HWND g_host = nullptr;
HWND g_overlay = nullptr;
bool g_enabled = true;
double g_phase = 0.0;

COMMON_PLUGIN_TABLE g_plugin_table = {
    kName,
    L"Rainbow Hell 1.0 - UI を容赦なく虹色にするジョークプラグイン",
};

double hue_channel(double p, double q, double t) {
    if (t < 0.0) t += 1.0;
    if (t > 1.0) t -= 1.0;
    if (t < 1.0 / 6.0) return p + (q - p) * 6.0 * t;
    if (t < 1.0 / 2.0) return q;
    if (t < 2.0 / 3.0) return p + (q - p) * (2.0 / 3.0 - t) * 6.0;
    return p;
}

void hue_to_rgb(double h, std::uint8_t& r, std::uint8_t& g, std::uint8_t& b) {
    const double q = 0.92; // HSL: saturation 84%, lightness 46%
    const double p = 0.08;
    r = static_cast<std::uint8_t>(255.0 * hue_channel(p, q, h + 1.0 / 3.0));
    g = static_cast<std::uint8_t>(255.0 * hue_channel(p, q, h));
    b = static_cast<std::uint8_t>(255.0 * hue_channel(p, q, h - 1.0 / 3.0));
}

void hide_overlay() {
    if (g_overlay) ShowWindow(g_overlay, SW_HIDE);
}

void paint_overlay() {
    if (!g_overlay || !g_host || !g_enabled) return;
    if (IsIconic(g_host) || !IsWindowVisible(g_host)) {
        hide_overlay();
        return;
    }

    RECT rect{};
    GetWindowRect(g_host, &rect);
    const int width = rect.right - rect.left;
    const int height = rect.bottom - rect.top;
    if (width <= 0 || height <= 0) return;

    HDC screen = GetDC(nullptr);
    HDC memory = CreateCompatibleDC(screen);
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height; // top-down
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void* pixels_void = nullptr;
    HBITMAP bitmap = CreateDIBSection(screen, &info, DIB_RGB_COLORS, &pixels_void, nullptr, 0);
    if (!bitmap || !pixels_void) {
        if (bitmap) DeleteObject(bitmap);
        DeleteDC(memory);
        ReleaseDC(nullptr, screen);
        return;
    }
    HGDIOBJ previous = SelectObject(memory, bitmap);
    auto* pixels = static_cast<std::uint32_t*>(pixels_void);

    // Diagonal rainbow bands, partly transparent so the original controls remain usable.
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            double hue = std::fmod(g_phase + (x * 0.0018) + (y * 0.0011), 1.0);
            std::uint8_t r, g, b;
            hue_to_rgb(hue, r, g, b);
            // UpdateLayeredWindow requires premultiplied-alpha pixels.
            constexpr std::uint32_t alpha = 0x70u;
            r = static_cast<std::uint8_t>((static_cast<std::uint32_t>(r) * alpha) / 255u);
            g = static_cast<std::uint8_t>((static_cast<std::uint32_t>(g) * alpha) / 255u);
            b = static_cast<std::uint8_t>((static_cast<std::uint32_t>(b) * alpha) / 255u);
            pixels[y * width + x] = (alpha << 24) | (static_cast<std::uint32_t>(r) << 16) |
                                    (static_cast<std::uint32_t>(g) << 8) | b;
        }
    }

    SIZE size{width, height};
    POINT source{0, 0};
    POINT destination{rect.left, rect.top};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(g_overlay, screen, &destination, &size, memory, &source, 0, &blend, ULW_ALPHA);
    SetWindowPos(g_overlay, HWND_TOP, rect.left, rect.top, width, height,
                 SWP_NOACTIVATE | SWP_SHOWWINDOW);

    SelectObject(memory, previous);
    DeleteObject(bitmap);
    DeleteDC(memory);
    ReleaseDC(nullptr, screen);
}

LRESULT CALLBACK overlay_proc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam) {
    switch (message) {
    case WM_NCHITTEST:
        return HTTRANSPARENT; // Never steal a click from AviUtl2.
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_TIMER:
        // Emergency off: Ctrl + Alt + Shift + F12. This is intentionally not advertised in the UI.
        if ((GetAsyncKeyState(VK_CONTROL) & 0x8000) && (GetAsyncKeyState(VK_MENU) & 0x8000) &&
            (GetAsyncKeyState(VK_SHIFT) & 0x8000) && (GetAsyncKeyState(VK_F12) & 1)) {
            g_enabled = false;
            hide_overlay();
            return 0;
        }
        g_phase = std::fmod(g_phase + 0.0035, 1.0);
        paint_overlay();
        return 0;
    case WM_DISPLAYCHANGE:
        paint_overlay();
        return 0;
    }
    return DefWindowProcW(hwnd, message, wparam, lparam);
}

void toggle_rainbow(HWND, HINSTANCE) {
    g_enabled = !g_enabled;
    if (g_enabled) paint_overlay();
    else hide_overlay();
    MessageBoxW(g_host,
                g_enabled ? L"虹色地獄を再開しました。" : L"いったん現世へ帰還しました。",
                kName, MB_OK | MB_ICONINFORMATION);
}
} // namespace

extern "C" BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = instance;
        DisableThreadLibraryCalls(instance);
    }
    return TRUE;
}

extern "C" __declspec(dllexport) DWORD RequiredVersion() { return 2003300; }

extern "C" __declspec(dllexport) bool InitializePlugin(DWORD) { return true; }

extern "C" __declspec(dllexport) void UninitializePlugin() {
    if (g_overlay) DestroyWindow(g_overlay);
    g_overlay = nullptr;
}

extern "C" __declspec(dllexport) COMMON_PLUGIN_TABLE* GetCommonPluginTable() {
    return &g_plugin_table;
}

extern "C" __declspec(dllexport) void RegisterPlugin(HOST_APP_TABLE* host) {
    EDIT_HANDLE* edit = host->create_edit_handle();
    g_host = edit ? edit->get_host_app_window() : nullptr;
    if (!g_host) return;

    WNDCLASSEXW window_class{};
    window_class.cbSize = sizeof(window_class);
    window_class.hInstance = g_module;
    window_class.lpszClassName = kOverlayClass;
    window_class.lpfnWndProc = overlay_proc;
    RegisterClassExW(&window_class); // ERROR_CLASS_ALREADY_EXISTS is harmless after reloads.

    g_overlay = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
                                kOverlayClass, kName, WS_POPUP,
                                0, 0, 0, 0, g_host, nullptr, g_module, nullptr);
    if (!g_overlay) return;
    SetTimer(g_overlay, kTimerId, kTimerMs, nullptr);
    host->register_config_menu(L"Rainbow Hell を切替", toggle_rainbow);
    paint_overlay();
}
