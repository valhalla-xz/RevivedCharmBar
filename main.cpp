#include <winsock2.h>
#include <ws2tcpip.h>
#define NOMINMAX
#include "metrics.h"
#include "preferences.h"
#include <algorithm>
#include <cmath>
#include <d2d1.h>
#include <dwrite.h>
#include <shellapi.h>
#include <shellscalingapi.h>
#include <string>
#include <windows.h>
#include <windowsx.h>
#include <wrl/client.h>
#pragma comment(lib, "shcore")
using namespace D2D1;
using Microsoft::WRL::ComPtr;
using namespace std;
ComPtr<ID2D1Factory> factory;
ComPtr<IDWriteFactory> fonts;
ComPtr<ID2D1DCRenderTarget> dc;
ComPtr<ID2D1SolidColorBrush> ink;
HWND bar, watch;
float scale = 1;
int height = 768, hover = -1, page = -1;
Preferences prefs;
bool hint = false, jp;
const wchar_t *face = L"Meiryo UI";
const wchar_t *tr(const wchar_t *en, const wchar_t *ja)
{
    return jp ? ja : en;
}
auto color(unsigned rgb)
{
    ink->SetColor(ColorF(rgb));
    return ink.Get();
}
void box(float x, float y, float w, float h, unsigned c)
{
    dc->FillRectangle(RectF(x, y, x + w, y + h), color(c));
}
void label(const wchar_t *t, float x, float y, float w, float h, float size, bool center = false, unsigned c = 0xffffff)
{
    ComPtr<IDWriteTextFormat> f;
    if (FAILED(fonts->CreateTextFormat((*t >= 0xe000 && *t <= 0xf8ff) ? L"Segoe MDL2 Assets" : face, nullptr,
                                       DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                       size, jp ? L"ja-JP" : L"en-US", &f)))
        return;
    f->SetTextAlignment(center ? DWRITE_TEXT_ALIGNMENT_CENTER : DWRITE_TEXT_ALIGNMENT_LEADING);
    f->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    f->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
    dc->DrawText(t, (UINT)wcslen(t), f.Get(), RectF(x, y, x + w, y + h), color(c), D2D1_DRAW_TEXT_OPTIONS_CLIP);
}
void icon(int i, float x, float y, unsigned c)
{
    auto b = color(c);
    auto ring = [&](float a, float d, float r, float s) {
        dc->DrawEllipse(Ellipse(Point2F(x + a, y + d), r, r), b, s);
    };
    auto line = [&](float a, float d, float u, float v, float s) {
        dc->DrawLine(Point2F(x + a, y + d), Point2F(x + u, y + v), b, s);
    };
    auto poly = [&](const D2D1_POINT_2F *pts, UINT n) {
        ComPtr<ID2D1PathGeometry> path;
        ComPtr<ID2D1GeometrySink> sink;
        if (FAILED(factory->CreatePathGeometry(&path)) || FAILED(path->Open(&sink)))
            return;
        sink->BeginFigure(pts[0], D2D1_FIGURE_BEGIN_FILLED);
        sink->AddLines(pts + 1, n - 1);
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
        if (SUCCEEDED(sink->Close()))
            dc->FillGeometry(path.Get(), b);
    };
    auto base = Matrix3x2F::Scale(glyph / 40.f, glyph / 40.f) * Matrix3x2F::Translation(x, y);
    switch (i)
    {
    case 0:
        ring(5, -5, 12.5f, 4);
        line(-4, 4, -17.5f, 17.5f, 6);
        break;
    case 1: {
        // Four open arcs, tangent to the circles at the compass points.
        for (int j = 0; j < 4; j++)
        {
            dc->SetTransform(Matrix3x2F::Rotation(j * 90.f) * base);
            dc->DrawEllipse(Ellipse(Point2F(0, -14), 4.5f, 4.5f), b, 3);
            ComPtr<ID2D1PathGeometry> path;
            ComPtr<ID2D1GeometrySink> sink;
            if (FAILED(factory->CreatePathGeometry(&path)) || FAILED(path->Open(&sink)))
                break;
            sink->BeginFigure(Point2F(4.5f, -13.5f), D2D1_FIGURE_BEGIN_HOLLOW);
            sink->AddBezier(BezierSegment(Point2F(10, -12), Point2F(13, -8), Point2F(13.8f, -4.5f)));
            sink->EndFigure(D2D1_FIGURE_END_OPEN);
            if (SUCCEEDED(sink->Close()))
                dc->DrawGeometry(path.Get(), b, 3);
        }
        break;
    }
    case 2:
        dc->SetTransform(base);
        for (int j : {-1, 1})
        {
            const D2D1_POINT_2F leftPane[] = {{-20, j * 14.f}, {-4, j * 16.4f}, {-4, j * 1.f}, {-20, j * 1.f}};
            const D2D1_POINT_2F large[] = {{-2, j * 16.7f}, {20, j * 20.f}, {20, j * 1.f}, {-2, j * 1.f}};
            poly(leftPane, 4);
            poly(large, 4);
        }
        break;
    case 3:
        box(x - 20, y - 16, 36, 3, c);
        box(x - 20, y - 13, 3, 23, c);
        box(x + 13, y - 13, 3, 6, c);
        box(x - 17, y + 7, 20, 3, c);
        box(x - 11, y + 12, 14, 3, c);
        dc->DrawRectangle(RectF(x + 6.5f, y - 3.5f, x + 18.5f, y + 16.5f), b, 3);
        box(x + 8, y + 12, 9, 3, c);
        break;
    case 4:
        ring(0, 0, 10.5f, 7);
        for (int j = 0; j < 8; j++)
        {
            dc->SetTransform(Matrix3x2F::Rotation(j * 45.f) * base);
            const D2D1_POINT_2F tooth[] = {{-5, -12}, {-3, -20}, {3, -20}, {5, -12}};
            poly(tooth, 4);
        }
    }
    dc->SetTransform(Matrix3x2F::Identity());
}
const wchar_t *nameOf(int i)
{
    static const wchar_t *en[] = {L"Search", L"Share", L"Start", L"Devices", L"Settings"};
    static const wchar_t *ja[] = {L"検索", L"共有", L"スタート", L"デバイス", L"設定"};
    return jp ? ja[i] : en[i];
}
float slide = 0, reveal = 1;
float easeOut(float v)
{
    v = clamp(v, 0.f, 1.f);
    return 1 - (1 - v) * (1 - v) * (1 - v);
}
float smooth(float v)
{
    v = clamp(v, 0.f, 1.f);
    return v * v * (3 - 2 * v);
}
void drawRail()
{
    if (!hint)
    {
        ink->SetOpacity(.96f * easeOut(reveal));
        box(slide, 0, rail, (float)height, 0);
        ink->SetOpacity(1);
    }
    for (int i = 0; i < 5; i++)
    {
        float y = float(first(height) + rowPitch * i);
        if (!hint && hover == i)
        {
            ink->SetOpacity(reveal);
            box(slide, y, rail, rowPitch, 0x404040);
            ink->SetOpacity(1);
        }
        if (hint)
        {
            ink->SetOpacity(.58f);
            for (int offset : {-1, 1})
            {
                icon(i, rail / 2 + slide + offset, y + 40, 0x333333);
                icon(i, rail / 2 + slide, y + 40 + offset, 0x333333);
            }
            ink->SetOpacity(1);
        }
        icon(i, rail / 2 + slide, y + 40, !hint && i == 2 ? 0x00b7f1 : 0xffffff);
        if (!hint)
        {
            ink->SetOpacity(smooth((reveal - .15f) / .85f));
            label(nameOf(i), slide, y + 62, rail, 25, 14.667f, true);
            ink->SetOpacity(1);
        }
    }
}
bool capture = false;
void snapshot(int width, int rows, void *bits, const BITMAPINFOHEADER &info)
{
    const wchar_t *path = width == lround(scale * clockW) ? L"clock.bmp"
                          : page < 0                      ? L"bar.bmp"
                          : page == 4                     ? L"settings.bmp"
                                                          : L"flyout.bmp";
    FILE *f = nullptr;
    if (_wfopen_s(&f, path, L"wb"))
        return;
    DWORD len = DWORD(width * rows * 4);
    BITMAPFILEHEADER header{0x4d42, 54 + len, 0, 0, 54};
    fwrite(&header, 14, 1, f);
    fwrite(&info, 40, 1, f);
    fwrite(bits, 1, len, f);
    fclose(f);
}
bool paint(HWND wnd, int w, int h, int x, int y, BYTE alpha, void (*draw)())
{
    SIZE sz{lround(w * scale), lround(h * scale)};
    BITMAPINFO bi{{sizeof(BITMAPINFOHEADER), sz.cx, -sz.cy, 1, 32, BI_RGB}};
    void *bits = nullptr;
    auto mem = CreateCompatibleDC(nullptr);
    auto bmp = CreateDIBSection(mem, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    auto old = SelectObject(mem, bmp);
    RECT r{0, 0, sz.cx, sz.cy};
    bool ok = false;
    if (!dc)
    {
        auto props = RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE,
                                            PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
        factory->CreateDCRenderTarget(&props, &dc);
    }
    if (bmp && dc && SUCCEEDED(dc->BindDC(mem, &r)))
    {
        dc->SetDpi(96 * scale, 96 * scale);
        dc->BeginDraw();
        dc->Clear(ColorF(0u, 0.f));
        dc->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
        if (SUCCEEDED(dc->CreateSolidColorBrush(ColorF(0xffffff), ink.ReleaseAndGetAddressOf())))
            draw();
        dc->SetTransform(Matrix3x2F::Identity());
        auto hr = dc->EndDraw();
        if (SUCCEEDED(hr))
        {
            POINT dest{x, y}, src{};
            BLENDFUNCTION blend{AC_SRC_OVER, 0, alpha, AC_SRC_ALPHA};
            if (capture && alpha == 255 && !hint)
                snapshot(sz.cx, sz.cy, bits, bi.bmiHeader);
            ok = UpdateLayeredWindow(wnd, nullptr, &dest, &sz, mem, &src, 0, &blend, ULW_ALPHA) != 0;
        }
        else
            dc.Reset();
    }
    SelectObject(mem, old);
    DeleteObject(bmp);
    DeleteDC(mem);
    return ok;
}
bool init()
{

    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    return SUCCEEDED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, factory.GetAddressOf())) &&
           SUCCEEDED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                                         (IUnknown **)fonts.GetAddressOf()));
}

RECT screen{}, work{};
HMONITOR monitor;
int px(int v)
{
    return lround(v * scale);
}
void locate(HMONITOR m)
{
    MONITORINFO info{};
    info.cbSize = sizeof(info);
    GetMonitorInfo(m, &info);
    monitor = m;
    screen = info.rcMonitor;
    work = info.rcWork;
    UINT dpi = 96, d = 96;
    GetDpiForMonitor(m, MDT_EFFECTIVE_DPI, &dpi, &d);
    scale = min(dpi / 96.f, (screen.bottom - screen.top) / 520.f);
    height = lround((screen.bottom - screen.top) / scale);
}
int edge(POINT p)
{
    if (p.x < screen.right - px(corner) || p.x >= screen.right)
        return 0;
    return p.y < screen.top + px(corner) ? 1 : p.y >= screen.bottom - px(corner) ? -1 : 0;
}
int direction = 0;
bool promote(POINT p)
{
    return p.x >= screen.right - px(rail) && p.x < screen.right &&
           (direction > 0 ? p.y - screen.top : screen.bottom - 1 - p.y) >= px(travel);
}
float opacity = 0;
bool active = false;
ULONGLONG lastTick = 0, away = 0;
float advance(float a, int ms, bool show)
{
    return clamp(a + (show ? float(ms) / fadeIn : -float(ms) / fadeOut), 0.f, 1.f);
}
#include <iphlpapi.h>
bool connected = false;
SYSTEM_POWER_STATUS power{};
void status()
{
    GetSystemPowerStatus(&power);
    connected = false;
    MIB_IF_TABLE2 *table = nullptr;
    if (GetIfTable2(&table) == NO_ERROR)
    {
        for (ULONG i = 0; i < table->NumEntries; i++)
        {
            auto &a = table->Table[i];
            if (a.OperStatus == IfOperStatusUp && a.InterfaceAndOperStatusFlags.HardwareInterface)
                connected = true;
        }
        FreeMibTable(table);
    }
}
void drawClock()
{
    box(0, 0, clockW, clockH, 0);
    wchar_t time[64]{}, day[64]{}, date[96]{};
    GetTimeFormatEx(nullptr, 0, nullptr, L"H':'mm", time, 64);
    GetDateFormatEx(tr(L"en-US", L"ja-JP"), 0, nullptr, L"dddd", day, 64, nullptr);
    GetDateFormatEx(tr(L"en-US", L"ja-JP"), 0, nullptr, jp ? L"M'月'd'日'" : L"MMM d", date, 96, nullptr);
    label(time, 48, 0, 177, 116, wcslen(time) > 4 ? 55.f : 64.f, true);
    label(day, 226, 25, 120, 32, jp ? 20.f : 17.f);
    label(date, 226, 55, 120, 32, 19);
    box(19, 42, 24, 16, 0xffffff);
    box(21, 44, 20, 12, 0);
    box(29, 58, 4, 4, 0xffffff);
    box(24, 62, 14, 2, 0xffffff);
    if (!connected)
        label(L"×", 31, 44, 20, 24, 22, true, 0xff4422);
    if (power.BatteryFlag != 255 && !(power.BatteryFlag & 128))
    {
        box(20, 72, 22, 11, 0xffffff);
        box(42, 75, 2, 5, 0xffffff);
        box(21, 73, 20, 9, 0);
        if (power.BatteryLifePercent <= 100)
            box(22, 74, 18.f * power.BatteryLifePercent / 100, 7, 0xffffff);
    }
}
struct Entry
{
    const wchar_t *en, *ja, *symbol, *uri;
};
Entry shareItems[] = {{L"Share copied text", L"コピーしたテキストを共有", L"\uE8C8", nullptr}};
Entry deviceItems[] = {{L"Project", L"表示画面を選択", L"\uE7F4", nullptr},
                       {L"Cast", L"キャスト", L"\uEC15", nullptr},
                       {L"Printers", L"プリンター", L"\uE749", L"ms-settings:printers"},
                       {L"Bluetooth", L"Bluetooth", L"\uE702", L"ms-settings:bluetooth"}};
Entry settings[] = {{L"Network", L"ネットワーク", L"\uE701", L"ms-settings:network-status"},
                    {L"Volume", L"音量", L"\uE767", L"ms-settings:sound"},
                    {L"Brightness", L"明るさ", L"\uE706", L"ms-settings:display"},
                    {L"Notifications", L"通知", L"\uE7E7", nullptr},
                    {L"Power", L"電源", L"\uE7E8", nullptr},
                    {L"Keyboard", L"キーボード", L"\uE765", L"ms-settings:typing"},
                    {L"Change PC settings", L"PC 設定の変更", L"", L"ms-settings:"}};
Entry extra[] = {{L"Control Panel", L"コントロール パネル", L"", L"ms-settings:"},
                 {L"Personalization", L"個人用設定", L"", L"ms-settings:personalization"},
                 {L"PC info", L"PC 情報", L"", L"ms-settings:about"}};
int pointerRow(int x, int y)
{
    if (x < 0 || x >= (page < 0 ? rail : pane) || y < 0 || y >= height)
        return -1;
    if (page < 0)
        return hit(y, height);
    if (y < 90)
        return x < 64 && y >= 15 && y < 77 ? 99 : -1;
    if (page == 4)
    {
        if (y >= height - 55)
            return 6;
        if (y >= height - 239)
            return (y - height + 239) / 92 * 3 + x * 3 / pane;
        if (y < 225)
            return 7 + (y - 90) / 45;
    }
    else if (y < 90 + (page == 1 ? 1 : 4) * 68)
        return (y - 90) / 68;
    return -1;
}
void drawPane()
{
    dc->SetTransform(Matrix3x2F::Translation(slide, 0));
    unsigned bg = page == 4 ? 0x5133ab : 0x252525;
    box(0, 0, pane, (float)height, bg);
    if (hover == 99)
        dc->FillEllipse(Ellipse(Point2F(38, 46), 17, 17), color(0xffffff));
    unsigned arrow = hover == 99 ? bg : 0xffffff;
    dc->DrawEllipse(Ellipse(Point2F(38, 46), 16, 16), color(arrow), 1.8f);
    dc->DrawLine(Point2F(30, 46), Point2F(46, 46), color(arrow), 2);
    dc->DrawLine(Point2F(30, 46), Point2F(37, 39), color(arrow), 2);
    dc->DrawLine(Point2F(30, 46), Point2F(37, 53), color(arrow), 2);
    label(nameOf(page), 66, 20, 270, 52, 32);
    if (page == 4)
    {
        for (int i = 0; i < 3; i++)
        {
            auto a = extra[i];
            float y = 90.f + i * 45;
            if (hover == 7 + i)
                box(0, y, pane, 45, 0x684cc0);
            label(tr(a.en, a.ja), 38, y, 300, 45, 16);
        }
        box(32, float(height - 248), 282, 1, 0x957fce);
        for (int i = 0; i < 6; i++)
        {
            auto a = settings[i];
            float x = (i % 3) * pane / 3.f, y = float(height - 239 + (i / 3) * 92);
            if (hover == i)
                box(x, y, pane / 3.f, 92, 0x684cc0);
            label(a.symbol, x, y + 5, pane / 3.f, 49, 30, true);
            label(tr(a.en, a.ja), x, y + 52, pane / 3.f, 26, 13, true);
        }
        if (hover == 6)
            box(0, float(height - 55), pane, 55, 0x684cc0);
        label(tr(settings[6].en, settings[6].ja), 36, float(height - 55), 280, 55, 16);
    }
    else
        for (int i = 0; i < (page == 1 ? 1 : 4); i++)
        {
            auto a = page == 1 ? shareItems[i] : deviceItems[i];
            float y = 90.f + i * 68;
            if (hover == i)
                box(0, y, pane, 68, 0x444444);
            label(a.symbol, 22, y, 55, 68, 26, true);
            label(tr(a.en, a.ja), 84, y, 254, 68, 17);
        }
}
bool render()
{
    if (active && !prefs.animations)
        opacity = reveal = 1;
    // One curve in both directions keeps interrupted fades continuous.
    float t = smooth(opacity);
    slide = (active ? (hint ? hintOffset : railOffset) : exitOffset) * (1 - t);
    if (reveal < 1 && active)
        slide = 0;
    if (page >= 0)
        slide = paneOffset * (1 - easeOut(opacity));
    float clockPhase = smooth((min(reveal, opacity) - .15f) / .85f);
    int w = page < 0 ? rail : pane;
    int x = screen.right - px(w);
    BYTE alpha = BYTE(t * 255);
    bool ok = paint(bar, w, height, x, screen.top, alpha, page < 0 ? drawRail : drawPane);
    if (prefs.clockVisible && !hint && page < 0)
    {
        ok = paint(watch, clockW, clockH,
                   max(work.left, screen.left + px(inset) - lround(scale * clockOffset * (1 - clockPhase))),
                   min(work.bottom, screen.bottom - px(inset)) - px(clockH), BYTE(clockPhase * 255), drawClock) &&
             ok;
        ShowWindow(watch, SW_SHOWNOACTIVATE);
    }
    else
        ShowWindow(watch, SW_HIDE);
    ShowWindow(bar, SW_SHOWNOACTIVATE);
    return ok;
}

#include <roapi.h>
#include <shldisp.h>
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "uuid.lib")
bool setupShare(HWND);
void releaseShare();
bool share(HWND);

bool blocked = false;
int pressed = -1, pressedPage = -1;
UINT taskbar;
unsigned winCCount = 0;
constexpr UINT trayMsg = WM_APP + 1;
NOTIFYICONDATA ni{};
void tray()
{
    ni.cbSize = sizeof(ni);
    ni.hWnd = bar;
    ni.uID = 1;
    ni.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    ni.uCallbackMessage = trayMsg;
    ni.hIcon = LoadIcon(GetModuleHandle(nullptr), MAKEINTRESOURCE(101));
    wcscpy_s(ni.szTip, L"RevivedCharmBar  •  Win+C  /  Ctrl+Alt+C");
    if (!Shell_NotifyIcon(NIM_ADD, &ni))
        Shell_NotifyIcon(NIM_MODIFY, &ni);
}
void interval(UINT ms)
{
    SetTimer(bar, 1, ms, nullptr);
}
void dismiss(bool immediate = false)
{
    pressed = -1;
    active = false;
    away = 0;
    if (immediate || !prefs.animations)
    {
        opacity = 0;
        ShowWindow(bar, SW_HIDE);
        ShowWindow(watch, SW_HIDE);
        interval(32);
    }
    else
    {
        lastTick = GetTickCount64();
        interval(15);
    }
}
void openBar(bool preview)
{
    reveal = active && hint && !preview ? 0.f : 1.f;
    hint = preview;
    page = hover = -1;
    away = 0;
    active = true;
    SetWindowLongPtr(bar, GWL_EXSTYLE,
                     WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW |
                         (preview ? WS_EX_TRANSPARENT | WS_EX_NOACTIVATE : 0));
    if (!preview)
    {
        status();
        hover = 0;
    }
    lastTick = GetTickCount64();
    interval(15);
    render();
    if (!preview)
        SetForegroundWindow(bar);
}
void toggle()
{
    if (active && !hint)
    {
        dismiss();
        return;
    }
    POINT p;
    GetCursorPos(&p);
    locate(MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST));
    openBar(false);
}
UINT chord(WORD key, INPUT (&a)[4])
{
    UINT count = key ? 4 : 2;
    for (UINT i = 0; i < count; i++)
    {
        a[i].type = INPUT_KEYBOARD;
        a[i].ki.wVk = i == 0 || i == count - 1 ? VK_LWIN : key;
        a[i].ki.dwFlags = (i >= count / 2 ? KEYEVENTF_KEYUP : 0) | (a[i].ki.wVk == VK_LWIN ? KEYEVENTF_EXTENDEDKEY : 0);
    }
    return count;
}
void keys(WORD key)
{
    INPUT inputs[4]{};
    auto count = chord(key, inputs);
    SendInput(count, inputs, sizeof(INPUT));
}
// Restrict maximize to the visible Settings app, including hosted UWP windows.
bool isSettings(HWND hwnd)
{
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process)
        return false;
    wchar_t path[MAX_PATH]{};
    DWORD size = MAX_PATH;
    bool ok = QueryFullProcessImageName(process, 0, path, &size) != 0;
    CloseHandle(process);
    auto leaf = wcsrchr(path, L'\\');
    return ok && leaf && !_wcsicmp(leaf, L"\\SystemSettings.exe");
}
BOOL CALLBACK findSettingsChild(HWND child, LPARAM arg)
{
    if (!isSettings(child))
        return TRUE;
    *reinterpret_cast<bool *>(arg) = true;
    return FALSE;
}
BOOL CALLBACK findFrame(HWND target, LPARAM result)
{
    if (!IsWindowVisible(target))
        return TRUE;
    bool matched = isSettings(target);
    wchar_t cls[128]{};
    GetClassName(target, cls, 128);
    if (!matched && !wcscmp(cls, L"ApplicationFrameWindow"))
        EnumChildWindows(target, findSettingsChild, reinterpret_cast<LPARAM>(&matched));
    if (!matched)
        return TRUE;
    *reinterpret_cast<HWND *>(result) = target;
    return FALSE;
}
bool settingsVisible()
{
    HWND target = nullptr;
    EnumWindows(findFrame, reinterpret_cast<LPARAM>(&target));
    if (!target)
        return false;
    if (!IsZoomed(target))
        ShowWindowAsync(target, SW_MAXIMIZE);
    return IsZoomed(target) != FALSE;
}
ULONGLONG settingsDeadline = 0;
void showSettings(const wchar_t *uri)
{
    dismiss(true);
    if ((INT_PTR)ShellExecute(nullptr, L"open", uri, nullptr, nullptr, SW_SHOWMAXIMIZED) <= 32)
    {
        MessageBox(nullptr, tr(L"Could not open Settings.", L"Windows の設定を開けませんでした。"), L"Charms",
                   MB_OK | MB_ICONWARNING);
        return;
    }
    settingsDeadline = GetTickCount64() + 5000;
    SetTimer(bar, 3, 100, nullptr);
}
enum class TileAction
{
    Settings,
    NotificationCenter,
    PowerMenu
};
TileAction tileAction(int i)
{
    return i == 3 ? TileAction::NotificationCenter : i == 4 ? TileAction::PowerMenu : TileAction::Settings;
}
HRESULT shellObject(ComPtr<IShellDispatch> &shell)
{
    return CoCreateInstance(CLSID_Shell, nullptr, CLSCTX_INPROC_SERVER | CLSCTX_LOCAL_SERVER,
                            IID_PPV_ARGS(shell.GetAddressOf()));
}
void runTile(int i)
{
    if (i < 0 || i >= 10)
        return;
    switch (tileAction(i))
    {
    case TileAction::NotificationCenter:
        dismiss(true);
        keys('N');
        break;
    case TileAction::PowerMenu: {
        // Display the shell's chooser only. Do not send Alt+F4 to an arbitrary app.
        dismiss(true);
        ComPtr<IShellDispatch> shell;
        if (FAILED(shellObject(shell)) || FAILED(shell->ShutdownWindows()))
            MessageBox(nullptr, tr(L"Cannot open the power menu.", L"電源メニューを開けませんでした。"), L"Charms",
                       MB_OK | MB_ICONWARNING);
        break;
    }
    default:
        showSettings(i < 7 ? settings[i].uri : extra[i - 7].uri);
    }
}
void invoke(int i)
{
    if (i < 0)
        return;
    away = 0;
    if (i == 99)
    {
        hover = page;
        page = -1;
        render();
        return;
    }
    if (page < 0)
    {

        if (i == 0 || i == 2)
        {
            dismiss(true);
            keys(i == 0 ? 'S' : 0);
            return;
        }
        page = i;
        hover = -1;
        opacity = 0;
        lastTick = GetTickCount64();
        interval(15);
        render();
        return;
    }
    if (page == 4)
    {
        runTile(i);
        return;
    }
    if (page == 1)
    {
        if (!IsClipboardFormatAvailable(CF_UNICODETEXT) || !share(bar))
            MessageBox(bar,
                       tr(L"Copy text first or check Windows sharing.",
                          L"テキストをコピーし、Windows の共有機能を確認してください。"),
                       L"Charms", MB_OK);
        dismiss(true);
        return;
    }
    dismiss(true);
    if (page == 3 && i < 2)
    {
        keys(i ? 'K' : 'P');
        return;
    }
    showSettings(deviceItems[i].uri);
}
// A flyout keeps its parent charm selected even over empty space.
void updateLeaveTimer(bool inside, ULONGLONG now)
{
    if (inside)
    {
        away = 0;
        return;
    }
    if (!away)
        away = now;
    const int delay = hint ? hintLeave : (page >= 0 || hover >= 0) ? selectedLeaveDelay : leaveDelay;
    if (now - away >= static_cast<ULONGLONG>(delay))
        dismiss();
}
void step(POINT p)
{
    auto m = MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST);
    if (!active && opacity == 0)
    {
        if (!prefs.corners)
            return;
        if (m != monitor)
            locate(m);
        static bool fast = false;
        bool nearCorner =
            screen.right - p.x <= px(rail) && (p.y - screen.top <= px(rail) || screen.bottom - p.y <= px(rail));
        if (nearCorner != fast)
        {
            interval(nearCorner ? 15 : 32);
            fast = nearCorner;
        }
        direction = edge(p);
        if (!direction)
            blocked = false;
        else if (!blocked && !(GetAsyncKeyState(VK_LBUTTON) & 0x8000))
        {
            blocked = true;
            openBar(true);
        }
        return;
    }
    auto now = GetTickCount64();
    bool dirty = false;
    static ULONGLONG refresh = 0;
    if (active)
    {
        bool inside = m == monitor && p.x >= screen.right - px(page < 0 ? rail : pane);
        if (hint && (GetAsyncKeyState(VK_LBUTTON) & 0x8000))
        {
            dismiss(true);
            return;
        }
        if (hint && inside && promote(p))
        {
            openBar(false);
            hover = hit(int((p.y - screen.top) / scale), height);
            dirty = true;
        }
        updateLeaveTimer(inside, now);
        if (active && prefs.clockVisible && !hint && page < 0 && now >= refresh)
        {
            status();
            refresh = now + 2000;
            dirty = true;
        }
    }
    now = GetTickCount64();
    if (reveal < 1 && active)
    {
        reveal = min(1.f, reveal + float(now - lastTick) / backgroundIn);
        dirty = true;
    }
    auto next = active && page >= 0 ? min(1.f, opacity + float(now - lastTick) / paneIn)
                                    : advance(opacity, int(now - lastTick), active);
    lastTick = now;
    if (next != opacity)
    {
        opacity = next;
        dirty = true;
    }
    if (!opacity && !active)
    {
        dismiss(true);
        return;
    }
    if (dirty)
        render();
    if (opacity == 1 && reveal == 1 && active)
        interval(32);
}
// Only track the Win+C chord. Keep the hook independent of shell and drawing stalls.
enum class KeyDecision
{
    Pass,
    Consume,
    Toggle
};
struct Shortcut
{
    bool held = false;
    KeyDecision handle(bool released, bool win, bool modified)
    {
        if (held)
        {
            if (released)
                held = false;
            return KeyDecision::Consume;
        }
        if (released || !win || modified)
            return KeyDecision::Pass;
        held = true;
        return KeyDecision::Toggle;
    }
};
bool down(int vk)
{
    return (GetAsyncKeyState(vk) & 0x8000) != 0;
}
LRESULT CALLBACK keyboard(int n, WPARAM w, LPARAM l)
{
    static Shortcut shortcut;
    if (n == HC_ACTION)
    {
        auto k = reinterpret_cast<KBDLLHOOKSTRUCT *>(l);
        if (k->vkCode == 'C')
        {
            auto result = shortcut.handle((k->flags & LLKHF_UP) != 0, down(VK_LWIN) || down(VK_RWIN),
                                          down(VK_CONTROL) || down(VK_MENU) || down(VK_SHIFT));
            if (result == KeyDecision::Toggle)
                PostMessage(bar, WM_APP + 2, 0, 0);
            if (result != KeyDecision::Pass)
                return 1;
        }
    }
    return CallNextHookEx(nullptr, n, w, l);
}
struct ShortcutWorker
{
    HANDLE thread = nullptr, ready = nullptr;
    DWORD id = 0;
    bool installed = false;
    static DWORD WINAPI run(void *arg)
    {
        auto &self = *static_cast<ShortcutWorker *>(arg);
        MSG msg{};
        PeekMessage(&msg, nullptr, 0, 0, PM_NOREMOVE);
        auto hook = SetWindowsHookEx(WH_KEYBOARD_LL, keyboard, GetModuleHandle(nullptr), 0);
        self.installed = hook != nullptr;
        SetEvent(self.ready);
        if (!hook)
            return 1;
        while (GetMessage(&msg, nullptr, 0, 0) > 0)
            DispatchMessage(&msg);
        UnhookWindowsHookEx(hook);
        return 0;
    }
    bool start()
    {
        ready = CreateEvent(nullptr, TRUE, FALSE, nullptr);
        if (!ready)
            return false;
        thread = CreateThread(nullptr, 0, run, this, 0, &id);
        if (thread)
            WaitForSingleObject(ready, INFINITE);
        return installed;
    }
    ~ShortcutWorker()
    {
        if (thread)
        {
            PostThreadMessage(id, WM_QUIT, 0, 0);
            WaitForSingleObject(thread, INFINITE);
            CloseHandle(thread);
        }
        if (ready)
            CloseHandle(ready);
    }
};
LRESULT CALLBACK proc(HWND h, UINT msg, WPARAM w, LPARAM l)
{
    if (msg == taskbar && taskbar)
    {
        tray();
        return 0;
    }
    switch (msg)
    {
    case WM_APP + 2: {
        ++winCCount;
        // Prevent a bare Win release from opening Start without emitting an unassigned key.
        if ((down(VK_LWIN) || down(VK_RWIN)) && !down(VK_CONTROL))
        {
            INPUT mask[2]{};
            mask[0].type = mask[1].type = INPUT_KEYBOARD;
            mask[0].ki.wVk = mask[1].ki.wVk = VK_LCONTROL;
            mask[1].ki.dwFlags = KEYEVENTF_KEYUP;
            SendInput(2, mask, sizeof(INPUT));
        }
        toggle();
        return 0;
    }
    case WM_HOTKEY:
        if (w == 1)
            ++winCCount;
        toggle();
        return 0;
    case WM_TIMER: {
        if (w == 3)
        {
            if (GetTickCount64() >= settingsDeadline || settingsVisible())
                KillTimer(bar, 3);
            return 0;
        }
        if (w == 2)
        {
            PostQuitMessage(0);
            return 0;
        }
        POINT p;
        if (GetCursorPos(&p))
            step(p);
        return 0;
    }
    case WM_DPICHANGED:
        // Monitor geometry is selected before UpdateLayeredWindow.
        if (!active)
            monitor = nullptr;
        return 0;
    case WM_DISPLAYCHANGE:
    case WM_SETTINGCHANGE:
        if (bar)
        {
            monitor = nullptr;
            dismiss(true);
        }
        return 0;
    case WM_ACTIVATE:
        if (LOWORD(w) == WA_INACTIVE && active && !hint)
            dismiss();
        return 0;
    case WM_LBUTTONDOWN:
    case WM_MOUSEMOVE:
    case WM_LBUTTONUP:
        if (active && !hint)
        {
            float localX = GET_X_LPARAM(l) / scale - slide;
            int i = localX < 0 ? -1 : pointerRow(int(localX), int(GET_Y_LPARAM(l) / scale));
            away = 0;
            if (i != hover)
            {
                hover = i;
                render();
            }
            if (msg == WM_LBUTTONDOWN)
            {
                pressed = i;
                pressedPage = page;
            }
            if (msg == WM_LBUTTONUP)
            {
                bool matched = pressed == i && pressedPage == page;
                pressed = -1;
                if (matched)
                    invoke(i);
            }
        }
        return 0;
    case WM_KEYDOWN: {
        if (!active)
            return 0;
        if (w == VK_ESCAPE)
        {
            dismiss();
            return 0;
        }
        if (w == VK_BACK && page >= 0)
        {
            invoke(99);
            return 0;
        }
        if (w == VK_RETURN)
        {
            if (!(l & (1LL << 30)))
                invoke(hover);
            return 0;
        }
        int count = page < 0 ? 5 : page == 4 ? 10 : page == 1 ? 1 : 4;
        if (page == 4 && (w == VK_DOWN || w == VK_UP || w == VK_TAB || w == VK_LEFT || w == VK_RIGHT))
        {
            constexpr int order[] = {7, 8, 9, 0, 1, 2, 3, 4, 5, 6};
            auto pos = find(begin(order), end(order), hover) - begin(order);
            bool back = w == VK_UP || w == VK_LEFT || (w == VK_TAB && down(VK_SHIFT));
            away = 0;
            if (hover >= 0 && hover < 6 && (w == VK_UP || w == VK_DOWN))
            {
                if (w == VK_UP)
                    hover = hover >= 3 ? hover - 3 : 9;
                else
                    hover = hover < 3 ? hover + 3 : 6;
            }
            else
                hover = order[pos == 10 ? (back ? 9 : 0) : (pos + (back ? 9 : 1)) % 10];
            render();
            return 0;
        }
        if (w == VK_DOWN || w == VK_UP || w == VK_TAB)
        {
            away = 0;
            bool backwards = w == VK_UP || (w == VK_TAB && down(VK_SHIFT));
            hover = hover < 0 || hover >= count ? (backwards ? count - 1 : 0)
                                                : (hover + count + (backwards ? -1 : 1)) % count;
            render();
        }
        return 0;
    }
    case trayMsg:
        if (l == WM_LBUTTONUP)
            toggle();
        if (l == WM_RBUTTONUP)
        {
            POINT p;
            GetCursorPos(&p);
            HMENU menu = CreatePopupMenu();
            wchar_t indicator[96]{};
            swprintf_s(indicator, tr(L"Win+C detected this session: %u", L"Win+C 受信回数（起動後）  %u"), winCCount);
            AppendMenu(menu, MF_STRING | MF_DISABLED, 0, indicator);
            AppendMenu(menu, MF_SEPARATOR, 0, nullptr);
            AppendMenu(menu, MF_STRING, 1, tr(L"Show charms", L"チャームを表示"));
            AppendMenu(menu, MF_SEPARATOR, 0, nullptr);
            HMENU langs = CreatePopupMenu();
            AppendMenu(langs, MF_STRING, 10, tr(L"System default", L"Windows に合わせる"));
            AppendMenu(langs, MF_STRING, 11, L"English");
            AppendMenu(langs, MF_STRING, 12, L"日本語");
            CheckMenuRadioItem(langs, 10, 12, 10 + prefs.language, MF_BYCOMMAND);
            AppendMenu(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(langs), L"Language / 言語");
            auto option = [&](int id, bool checked, const wchar_t *title) {
                AppendMenu(menu, MF_STRING | (checked ? MF_CHECKED : MF_UNCHECKED), id, title);
            };
            option(13, prefs.corners, tr(L"Hot corners", L"ホットコーナー"));
            option(14, prefs.animations, tr(L"Animations", L"アニメーション"));
            option(15, prefs.clockVisible, tr(L"Show clock", L"時計を表示"));
            AppendMenu(menu, MF_SEPARATOR, 0, nullptr);
            AppendMenu(menu, MF_STRING, 16, tr(L"Restore defaults", L"既定値に戻す"));
            AppendMenu(menu, MF_STRING, 2, tr(L"Exit", L"終了"));
            SetForegroundWindow(h);
            int id = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0, h, nullptr);
            DestroyMenu(menu);
            PostMessage(bar, WM_NULL, 0, 0);
            if (id >= 10 && id <= 16)
            {
                dismiss(true);
                if (id <= 12)
                    prefs.language = id - 10;
                if (id == 13)
                    prefs.corners = !prefs.corners;
                if (id == 14)
                    prefs.animations = !prefs.animations;
                if (id == 15)
                    prefs.clockVisible = !prefs.clockVisible;
                if (id == 16)
                    prefs = {};
                jp = prefs.japanese();
                if (!prefs.save())
                    MessageBox(nullptr, tr(L"Preferences could not be saved.", L"設定を保存できませんでした。"),
                               L"RevivedCharmBar", MB_OK | MB_ICONWARNING);
            }
            if (id == 2)
                PostQuitMessage(0);
            if (id == 1)
                toggle();
        }
        return 0;
    case WM_CLOSE:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(h, msg, w, l);
}

int test()
{
    Preferences en, ja;
    en.language = Preferences::English;
    ja.language = Preferences::Japanese;
    if (en.japanese() || !ja.japanese() || wcscmp(nameOf(4), jp ? L"設定" : L"Settings"))
        return 41;
    Shortcut probeKey;
    if (probeKey.handle(false, false, false) != KeyDecision::Pass ||
        probeKey.handle(false, true, true) != KeyDecision::Pass ||
        probeKey.handle(false, true, false) != KeyDecision::Toggle ||
        probeKey.handle(false, true, false) != KeyDecision::Consume ||
        probeKey.handle(true, false, false) != KeyDecision::Consume ||
        probeKey.handle(false, false, false) != KeyDecision::Pass)
        return 38;
    ComPtr<IDWriteFontCollection> families;
    UINT32 familyIndex = 0;
    BOOL installed = FALSE;
    if (FAILED(fonts->GetSystemFontCollection(&families)) ||
        FAILED(families->FindFamilyName(face, &familyIndex, &installed)) || !installed)
        return 34;
    locate(MonitorFromPoint({}, MONITOR_DEFAULTTOPRIMARY));
    status();
    for (float factor : {1.f, 1.25f, 1.5f, 2.f})
    {
        scale = factor;
        height = 768;
        screen = {-px(1366), -px(128), 0, px(640)};
        if (edge({-1, screen.top}) != 1 || edge({-1, screen.bottom - 1}) != -1)
            return 16;
        for (int row = 0; row < 5; row++)
        {
            int center = first(height) + row * rowPitch + 40;
            if (pointerRow(int(px(rail / 2) / scale), int(px(center) / scale)) != row)
                return 17;
        }
        if (pointerRow(-1, 384) != -1 || pointerRow(rail, 384) != -1)
            return 18;
    }
    locate(MonitorFromPoint({}, MONITOR_DEFAULTTOPRIMARY));
    for (int s : {1, -1})
    {
        POINT p{screen.right - 1, s == 1 ? screen.top : screen.bottom - 1};
        blocked = false;
        step(p);
        if (!active || !hint)
            return 8;
        lastTick = GetTickCount64() - fadeIn;
        step(p);
        if (opacity != 1 || !hint)
            return 19;
        direction = edge(p);
        if (direction != s || promote(p))
            return 2;
        p.y += s * px(travel);
        if (!promote(p))
            return 3;
        step(p);
        if (hint || !active)
            return 9;
        lastTick = GetTickCount64() - fadeIn;
        step(p);
        if (reveal != 1 || !IsWindowVisible(watch))
            return 20;
        away = GetTickCount64() - leaveDelay - 1;
        step({screen.left, screen.top});
        if (active)
            return 12;
        dismiss(true);
    }
    prefs.corners = false;
    blocked = false;
    step({screen.right - 1, screen.top});
    if (active)
        return 42;
    prefs.corners = true;
    bool keep = capture;
    capture = false;
    SendMessage(bar, WM_HOTKEY, 1, 0);
    if (!active || hint || winCCount != 1 || page != -1)
        return 21;
    SendMessage(bar, WM_KEYDOWN, VK_DOWN, 0);
    if (hover != 1)
        return 22;
    updateLeaveTimer(false, 100);
    updateLeaveTimer(false, 10099);
    if (!active || hover != 1)
        return 46;
    SendMessage(bar, WM_KEYDOWN, VK_RETURN, 0);
    if (page != 1 || away)
        return 23;
    updateLeaveTimer(false, 10100);
    updateLeaveTimer(false, 20099);
    if (!active)
        return 47;
    SendMessage(bar, WM_KEYDOWN, VK_BACK, 0);
    if (page != -1 || hover != 1 || away)
        return 24;
    updateLeaveTimer(false, 20100);
    SendMessage(bar, WM_KEYDOWN, VK_ESCAPE, 0);
    if (active)
        return 25;
    dismiss(true);
    prefs.animations = false;
    prefs.clockVisible = false;
    openBar(false);
    if (opacity != 1 || IsWindowVisible(watch))
        return 43;
    SendMessage(bar, WM_MOUSEMOVE, 0, MAKELPARAM(px(rail / 2), px(first(height) + 4 * rowPitch + 40)));
    if (hover != 4)
        return 48;
    updateLeaveTimer(false, 100);
    updateLeaveTimer(true, 9900);
    updateLeaveTimer(false, 10000);
    updateLeaveTimer(false, 19999);
    if (!active || away != 10000)
        return 49;
    updateLeaveTimer(false, 20000);
    if (active || IsWindowVisible(bar))
        return 50;
    for (int flyout : {1, 3, 4})
    {
        openBar(false);
        invoke(flyout);
        updateLeaveTimer(false, 1);
        updateLeaveTimer(false, 10000);
        if (!active || page != flyout)
            return 51;
        updateLeaveTimer(false, 10001);
        if (active)
            return 52;
    }
    openBar(false);
    dismiss();
    if (IsWindowVisible(bar))
        return 44;
    prefs.animations = prefs.clockVisible = true;
    capture = keep;
    reveal = 1;
    active = true;
    for (int i = 0; i < 12; i++)
    {
        opacity = advance(opacity, 16, true);
        hint = i < 4;
        if (!render())
            return 4;
    }
    for (int i : {1, 3})
    {
        page = -1;
        invoke(i);
        opacity = 1;
        if (page != i)
            return 35;
        if (!render() || pointerRow(30, 110) != 0)
            return 5;
    }
    for (WORD key : {WORD(0), WORD('S'), WORD('K'), WORD('P'), WORD('N')})
    {
        INPUT a[4]{};
        auto n = chord(key, a);
        for (UINT i = 0; i < n / 2; i++)
            if (!a[i].ki.wVk || a[i].ki.wVk != a[n - 1 - i].ki.wVk || !(a[n - 1 - i].ki.dwFlags & KEYEVENTF_KEYUP))
                return 6;
    }
    page = -1;
    invoke(4);
    opacity = 1;
    if (page != 4 || !render())
        return 30;
    SendMessage(bar, WM_LBUTTONUP, 0, MAKELPARAM(px(280), px(height - 100)));
    if (!active || page != 4)
        return 39;
    for (int i = 0; i < 10; i++)
    {
        int x = i < 6 ? 56 + (i % 3) * 115 : 50;
        int y = i < 6 ? height - 200 + (i / 3) * 92 : i == 6 ? height - 25 : 110 + 45 * (i - 7);
        if (pointerRow(x, y) != i)
            return 31;
        auto uri = i < 7 ? settings[i].uri : extra[i - 7].uri;
        if (i == 3 || i == 4)
        {
            if (uri || tileAction(i) != (i == 3 ? TileAction::NotificationCenter : TileAction::PowerMenu))
                return 36;
        }
        else if (!uri || wcsncmp(uri, L"ms-settings:", 12))
            return 32;
    }
    ComPtr<IShellDispatch> shell;
    if (FAILED(shellObject(shell)))
        return 37;
    for (int i = 0; i <= 100; i++)
    {
        float t = i / 100.f;
        if (easeOut(t) < t - .00001f || smooth(t) < 0 || smooth(t) > 1)
            return 40;
    }
    if (pointerRow(170, 35) != -1 || pointerRow(34, 46) != 99)
        return 45;
    if (!setupShare(bar))
        return 7;
    return opacity != 1 || advance(1, fadeOut, false) != 0;
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR args, int)
{
    bool testing = wcsstr(args, L"--test") != nullptr;
    HANDLE lock = CreateMutex(nullptr, FALSE, L"Local\\CharmRevival_81");
    if (!testing && GetLastError() == ERROR_ALREADY_EXISTS)
        return 0;
    if (FAILED(RoInitialize(RO_INIT_SINGLETHREADED)) || !init())
        return 10;
    if (!testing)
        prefs.load();
    if (wcsstr(args, L"--lang=en"))
        prefs.language = Preferences::English;
    if (wcsstr(args, L"--lang=ja"))
        prefs.language = Preferences::Japanese;
    jp = prefs.japanese();
    ComPtr<IDWriteFontCollection> systemFonts;
    BOOL hasMeiryo = FALSE;
    UINT32 index = 0;
    if (SUCCEEDED(fonts->GetSystemFontCollection(&systemFonts)))
        systemFonts->FindFamilyName(face, &index, &hasMeiryo);
    if (!hasMeiryo)
        face = L"Segoe UI";
    taskbar = RegisterWindowMessage(L"TaskbarCreated");
    WNDCLASS wc{};
    wc.hInstance = instance;
    wc.hIcon = LoadIcon(instance, MAKEINTRESOURCE(101));
    wc.lpfnWndProc = proc;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"CharmRevival";
    RegisterClass(&wc);
    DWORD ex = WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TOOLWINDOW;
    bar = CreateWindowEx(ex, wc.lpszClassName, L"Charms", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, instance, nullptr);
    watch = CreateWindowEx(ex | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT, L"STATIC", L"", WS_POPUP, 0, 0, 0, 0, nullptr,
                           nullptr, instance, nullptr);
    if (!bar || !watch)
        return 11;
    int result = 0;
    if (testing)
    {
        capture = wcsstr(args, L"--capture") != nullptr;
        result = test();
        if (!result && wcsstr(args, L"--shell"))
        {
            tray();
            if (!Shell_NotifyIcon(NIM_DELETE, &ni))
                result = 26;
            SendMessage(bar, taskbar, 0, 0);
            if (!Shell_NotifyIcon(NIM_DELETE, &ni))
                result = 27;
            bool registered = RegisterHotKey(bar, 1, MOD_WIN | MOD_NOREPEAT, 'C') != FALSE;
            if (registered)
                UnregisterHotKey(bar, 1);
            else
            {
                ShortcutWorker probe;
                if (!probe.start())
                    result = 28;
            }
            if (!RegisterHotKey(bar, 2, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'C'))
                result = 29;
            else
                UnregisterHotKey(bar, 2);
            if (capture)
            {
                FILE *log = nullptr;
                if (!_wfopen_s(&log, L"shell-test.txt", L"wt"))
                {
                    fprintf(log, "Font: %ls\nWin+C: %s\nShell test status: %d\n", face,
                            registered ? "RegisterHotKey" : "WH_KEYBOARD_LL fallback", result);
                    fclose(log);
                }
            }
        }
        if (!result && (wcsstr(args, L"--settings") || wcsstr(args, L"--devices")))
        {
            bool devices = wcsstr(args, L"--devices") != nullptr;
            int item = devices ? 3 : 4;
            capture = false;
            page = -1;
            hint = false;
            active = true;
            opacity = reveal = 1;
            render();
            SendMessage(bar, WM_LBUTTONDOWN, 0, MAKELPARAM(px(rail / 2), px(first(height) + item * rowPitch + 40)));
            SendMessage(bar, WM_LBUTTONUP, 0, MAKELPARAM(px(rail / 2), px(first(height) + item * rowPitch + 40)));
            if (page != item)
                return 33;
            opacity = 1;
            render();
            SendMessage(bar, WM_LBUTTONDOWN, 0, MAKELPARAM(px(170), px(devices ? 90 + 68 * 3 + 34 : height - 200)));
            SendMessage(bar, WM_LBUTTONUP, 0, MAKELPARAM(px(170), px(devices ? 90 + 68 * 3 + 34 : height - 200)));
            result = 13;
            for (int i = 0; i < 60; i++)
            {
                if (settingsVisible())
                {
                    result = active ? 14 : IsWindowVisible(bar) ? 15 : 0;
                    break;
                }
                MSG event;
                while (PeekMessage(&event, nullptr, 0, 0, PM_REMOVE))
                    DispatchMessage(&event);
                Sleep(100);
            }
        }
    }
    else
    {
        ShortcutWorker worker;
        tray();
        if (!RegisterHotKey(bar, 1, MOD_WIN | MOD_NOREPEAT, 'C'))
            if (!worker.start())
                MessageBox(
                    nullptr,
                    tr(L"Win+C unavailable. Use Ctrl+Alt+C.", L"Win+C を使用できません。Ctrl+Alt+C をお試しください。"),
                    L"Charms", MB_OK);
        RegisterHotKey(bar, 2, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'C');
        interval(32);
        if (wcsstr(args, L"--bench"))
            SetTimer(bar, 2, 10000, nullptr);
        if (wcsstr(args, L"--show"))
            toggle();
        MSG msg;
        while (GetMessage(&msg, nullptr, 0, 0) > 0)
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        KillTimer(bar, 1);
        UnregisterHotKey(bar, 1);
        UnregisterHotKey(bar, 2);

        Shell_NotifyIcon(NIM_DELETE, &ni);
    }
    releaseShare();
    DestroyWindow(watch);
    DestroyWindow(bar);
    CloseHandle(lock);
    RoUninitialize();
    return result;
}
