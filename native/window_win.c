// Native Windows desktop surface (Win32 + DWM + GDI) for Marrow.
// All domain data, spatial layout, and accessibility logic stay in BLOOD.
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <dwmapi.h>
#include <stdint.h>
#include <windowsx.h>
#include <wchar.h>

static HWND frame, field;
static HDC surface;
static HBITMAP bitmap, original;
static int width, height, ready, search_changed, dpi, dragging, drag_x, drag_y;
static HFONT fonts[64][2];
static HBRUSH edit_background;
static COLORREF background, foreground;

static int px(int v) { return MulDiv(v, dpi, 96); }
static int units(int v) { return MulDiv(v, 96, dpi); }
static COLORREF color(uint32_t rgb) { return RGB(rgb >> 16, (rgb >> 8) & 255, rgb & 255); }

static HFONT font(int size, int bold) {
    if (size > 63 || size < 1) size = 14;
    HFONT *f = &fonts[size][bold != 0];
    if (!*f) *f = CreateFontW(-px(size), 0, 0, 0, bold ? 600 : 400, 0, 0, 0, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    return *f;
}

static WCHAR *wide(const uint8_t *s, size_t n) {
    if (n > INT_MAX) return NULL;
    int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)s, (int)n, NULL, 0);
    if (!count && n) return NULL;
    WCHAR *w = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, (count + 1) * sizeof(WCHAR));
    if (w && count) MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)s, (int)n, w, count);
    return w;
}

static LRESULT CALLBACK events(HWND hwnd, UINT message, WPARAM w, LPARAM l) {
    switch (message) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC out = BeginPaint(hwnd, &ps);
        if (surface && bitmap) BitBlt(out, 0, 0, width, height, surface, 0, 0, SRCCOPY);
        EndPaint(hwnd, &ps); return 0;
    }
    case WM_ERASEBKGND: return 1;
    case WM_GETMINMAXINFO: {
        MINMAXINFO *a = (MINMAXINFO *)l;
        a->ptMinTrackSize.x = px(980); a->ptMinTrackSize.y = px(700); return 0;
    }
    case WM_SIZE: if (w != SIZE_MINIMIZED) ready = 1; return 0;
    case WM_CTLCOLOREDIT: SetTextColor((HDC)w, foreground); SetBkColor((HDC)w, background); return (LRESULT)edit_background;
    case WM_COMMAND:
        if ((HWND)l == field && HIWORD(w) == EN_CHANGE) {
            search_changed = 1; PostMessageW(hwnd, WM_APP, 0, 0);
        }
        return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd, message, w, l);
}

int32_t mrw_open(const uint8_t *s, size_t n, uint64_t bg, uint64_t fg) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    dpi = GetDpiForSystem();
    HINSTANCE inst = GetModuleHandleW(NULL);
    WNDCLASSW cls = { 0 };
    cls.hInstance = inst; cls.lpfnWndProc = events; cls.lpszClassName = L"BigBellLab.Marrow.Desktop";
    cls.hCursor = LoadCursorW(NULL, IDC_ARROW);
    if (!RegisterClassW(&cls)) return 0;
    WCHAR *title = wide(s, n);
    if (!title) return 0;
    RECT area;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
    dpi = min(dpi, min((area.right - area.left) * 96 / 980, (area.bottom - area.top) * 96 / 750));
    int w = min(px(1190), area.right - area.left), h = min(px(810), area.bottom - area.top);
    frame = CreateWindowExW(0, cls.lpszClassName, title, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        area.left + (area.right - area.left - w) / 2, area.top + (area.bottom - area.top - h) / 2, w, h, NULL, NULL, inst, NULL);
    HeapFree(GetProcessHeap(), 0, title);
    if (!frame) return 0;
    BOOL dark = TRUE; DwmSetWindowAttribute(frame, 20, &dark, sizeof(dark));
    background = color(bg); foreground = color(fg); edit_background = CreateSolidBrush(background);
    field = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | WS_TABSTOP,
        0, 0, 1, 1, frame, (HMENU)101, inst, NULL);
    if (!field) return 0;
    SendMessageW(field, WM_SETFONT, (WPARAM)font(15, 0), TRUE);
    SendMessageW(field, EM_SETLIMITTEXT, 2048, 0);
    SendMessageW(field, 0x1501, TRUE, (LPARAM)L"Name, path, capability or ID");
    surface = CreateCompatibleDC(NULL);
    if (!surface) return 0;
    ready = 1;
    return 1;
}

int32_t mrw_tick(uint64_t ms) {
    if (!ms) { KillTimer(frame, 1); return 1; }
    return SetTimer(frame, 1, (UINT)ms, NULL) != 0;
}

int32_t mrw_next(uint64_t *args, size_t len) {
    if (len < 6) return 0;
    MSG msg;
    for (;;) {
        RECT r; GetClientRect(frame, &r);
        args[0] = units(r.right); args[1] = units(r.bottom);
        if (ready && r.right && r.bottom) {
            ready = 0;
            if (width != r.right || height != r.bottom) {
                if (bitmap) { SelectObject(surface, original); DeleteObject(bitmap); }
                HDC dc = GetDC(frame);
                bitmap = CreateCompatibleBitmap(dc, r.right, r.bottom); ReleaseDC(frame, dc);
                if (!bitmap) return 0;
                original = SelectObject(surface, bitmap); width = r.right; height = r.bottom;
                SetBkMode(surface, TRANSPARENT);
            }
            return 1;
        }
        if (search_changed && r.right && r.bottom) { search_changed = 0; return 2; }
        if (GetMessageW(&msg, NULL, 0, 0) <= 0) return 0;
        if (msg.message == WM_TIMER && msg.hwnd == frame && msg.wParam == 1) return 12;
        if (msg.message == WM_LBUTTONDOWN && msg.hwnd == frame) {
            int lx = units(GET_X_LPARAM(msg.lParam)), ly = units(GET_Y_LPARAM(msg.lParam));
            dragging = 1; drag_x = lx; drag_y = ly;
            args[2] = lx; args[3] = ly; return 3;
        }
        if (msg.message == WM_LBUTTONUP && msg.hwnd == frame) { dragging = 0; continue; }
        if (msg.message == WM_MOUSEMOVE && msg.hwnd == frame && dragging && (msg.wParam & MK_LBUTTON)) {
            int lx = units(GET_X_LPARAM(msg.lParam)), ly = units(GET_Y_LPARAM(msg.lParam));
            if (lx != drag_x || ly != drag_y) {
                args[2] = lx; args[3] = ly; args[4] = drag_x; args[5] = drag_y;
                drag_x = lx; drag_y = ly; return 28;
            }
            continue;
        }
        if (msg.message == WM_MOUSEWHEEL) return GET_WHEEL_DELTA_WPARAM(msg.wParam) > 0 ? 4 : 5;
        if (msg.message == WM_KEYDOWN) {
            int ctrl = GetKeyState(VK_CONTROL) < 0;
            int in_search = (GetFocus() == field);
            if (ctrl && msg.wParam == 'F') { SetFocus(field); SendMessageW(field, EM_SETSEL, 0, -1); continue; }
            if (ctrl && msg.wParam == 'P') return 13;
            if (ctrl && msg.wParam == 'R') return 14;
            if (ctrl && msg.wParam == '5') return 15;
            if (ctrl && msg.wParam == '6') return 16;
            if (ctrl && msg.wParam == '7') return 17;
            if (ctrl && msg.wParam == '8') return 18;
            if (ctrl && msg.wParam == '9') return 22;
            if (ctrl && msg.wParam == 'A' && !in_search) return 19;
            if (ctrl && msg.wParam == 'X' && !in_search) return 20;
            if (ctrl && msg.wParam == 'Z' && !in_search) return 21;
            if (!in_search && (msg.wParam == VK_OEM_PLUS || msg.wParam == VK_ADD)) return 23;
            if (!in_search && (msg.wParam == VK_OEM_MINUS || msg.wParam == VK_SUBTRACT)) return 24;
            if (!in_search && (msg.wParam == '0' || msg.wParam == VK_NUMPAD0)) return 25;
            if (!in_search && msg.wParam == VK_LEFT) return 26;
            if (!in_search && msg.wParam == VK_RIGHT) return 27;
            if (msg.wParam == VK_ESCAPE) { SetWindowTextW(field, L""); continue; }
            if (msg.wParam == VK_DOWN) return 6;
            if (msg.wParam == VK_UP) return 7;
            if (msg.wParam == VK_NEXT) return 8;
            if (msg.wParam == VK_PRIOR) return 9;
            if (ctrl && msg.wParam >= '1' && msg.wParam <= '4') { args[4] = msg.wParam - '1'; return 10; }
            if (msg.wParam == VK_RETURN) return 11;
            if (msg.wParam == VK_TAB) { SetFocus(field); continue; }
        }
        TranslateMessage(&msg); DispatchMessageW(&msg);
    }
}

void mrw_clear_search(void) { SetWindowTextW(field, L""); search_changed = 0; }
uint64_t mrw_query(uint8_t *out, size_t cap) {
    WCHAR w[2049]; int n = GetWindowTextW(field, w, 2049);
    return n ? WideCharToMultiByte(CP_UTF8, 0, w, n, (char *)out, (int)cap, NULL, NULL) : 0;
}
void mrw_rect(uint64_t x, uint64_t y, uint64_t w, uint64_t h, uint64_t rgb, uint64_t radius) {
    HBRUSH b = CreateSolidBrush(color(rgb));
    HGDIOBJ old = SelectObject(surface, b), pen = SelectObject(surface, GetStockObject(NULL_PEN));
    RoundRect(surface, px(x), px(y), px(x + w) + 1, px(y + h) + 1, px(radius), px(radius));
    SelectObject(surface, old); SelectObject(surface, pen); DeleteObject(b);
}
void mrw_stroke_rect(uint64_t x, uint64_t y, uint64_t w, uint64_t h, uint64_t rgb, uint64_t radius, uint64_t stroke_w) {
    HPEN p = CreatePen(PS_SOLID, max(1, px((int)stroke_w)), color(rgb));
    HGDIOBJ old_p = SelectObject(surface, p), old_b = SelectObject(surface, GetStockObject(NULL_BRUSH));
    RoundRect(surface, px(x), px(y), px(x + w) + 1, px(y + h) + 1, px(radius), px(radius));
    SelectObject(surface, old_p); SelectObject(surface, old_b); DeleteObject(p);
}
void mrw_line(int64_t x1, int64_t y1, int64_t x2, int64_t y2, uint64_t rgb, uint64_t stroke_w) {
    HPEN p = CreatePen(PS_SOLID, max(1, px((int)stroke_w)), color(rgb));
    HGDIOBJ old = SelectObject(surface, p);
    MoveToEx(surface, px((int)x1), px((int)y1), NULL);
    LineTo(surface, px((int)x2), px((int)y2));
    SelectObject(surface, old); DeleteObject(p);
}
void mrw_clip(uint64_t x, uint64_t y, uint64_t w, uint64_t h) {
    HRGN rgn = CreateRectRgn(px((int)x), px((int)y), px((int)(x + w)), px((int)(y + h)));
    SelectClipRgn(surface, rgn);
    DeleteObject(rgn);
}
void mrw_unclip(void) { SelectClipRgn(surface, NULL); }
void mrw_text(uint64_t x, uint64_t y, uint64_t w, uint64_t h, uint64_t rgb, uint64_t size, uint64_t flags, const uint8_t *s, size_t n) {
    WCHAR *txt = wide(s, n); if (!txt) return;
    RECT rect = { px(x), px(y), px(x + w), px(y + h) };
    UINT format = DT_NOPREFIX | DT_END_ELLIPSIS;
    format |= (flags & 2) ? (DT_WORDBREAK | DT_EDITCONTROL) : (DT_SINGLELINE | DT_VCENTER);
    if (flags & 4) format |= DT_RIGHT;
    HGDIOBJ old = SelectObject(surface, font(size, flags & 1));
    SetTextColor(surface, color(rgb)); DrawTextW(surface, txt, -1, &rect, format);
    SelectObject(surface, old); HeapFree(GetProcessHeap(), 0, txt);
}
void mrw_field(uint64_t x, uint64_t y, uint64_t w, uint64_t h) {
    RECT r; GetWindowRect(field, &r); MapWindowPoints(NULL, frame, (POINT *)&r, 2);
    if (r.left != px(x) || r.top != px(y) || r.right - r.left != px(w) || r.bottom - r.top != px(h))
        MoveWindow(field, px(x), px(y), px(w), px(h), TRUE);
}
void mrw_present(void) {
    if (!IsWindowVisible(frame)) { ShowWindow(frame, SW_SHOWNOACTIVATE); }
    InvalidateRect(frame, NULL, FALSE); UpdateWindow(frame);
}
int32_t mrw_copy(const uint8_t *s, size_t n) {
    WCHAR *txt = wide(s, n); if (!txt) return 0;
    SIZE_T bytes = (wcslen(txt) + 1) * sizeof(WCHAR);
    HGLOBAL data = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!data) { HeapFree(GetProcessHeap(), 0, txt); return 0; }
    void *dst = GlobalLock(data); if (!dst) { GlobalFree(data); HeapFree(GetProcessHeap(), 0, txt); return 0; }
    memcpy(dst, txt, bytes); GlobalUnlock(data); HeapFree(GetProcessHeap(), 0, txt);
    if (OpenClipboard(frame)) {
        if (EmptyClipboard() && SetClipboardData(CF_UNICODETEXT, data)) { CloseClipboard(); return 1; }
        CloseClipboard();
    }
    GlobalFree(data); return 0;
}
