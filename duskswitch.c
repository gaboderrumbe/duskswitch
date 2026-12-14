/*
 * duskswitch: switches Windows between light and dark mode by hand, at fixed
 * times or at sunrise and sunset. Lives in the notification area.
 *
 *   duskswitch.exe           opens the window
 *   duskswitch.exe /tray     starts hidden (for Windows startup)
 *   duskswitch.exe /toggle   switches the theme and exits
 */
#include <windows.h>
#include <shellapi.h>
#include <wchar.h>
#include <wctype.h>
#include "sun.h"
#include "cities.h"
#include "icon.h"
#include "lang.h"

#define APP L"DuskSwitch"
#define VERSION L"1.0"
#define THEME_KEY L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize"
#define RUN_KEY L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
#define WM_TRAY (WM_APP + 1)
#define WM_SHOW (WM_APP + 2)
#define CLOCK_TIMER 1
#define MINUTE 600000000ULL /* in FILETIME units */

enum {
    ID_MANUAL = 100, ID_FIXED, ID_SUN, ID_LIGHT_AT, ID_DARK_AT, ID_CITY, ID_LAT, ID_LON,
    ID_STARTUP, ID_ABOUT, ID_SWITCH, ID_SAVE, ID_STATUS, ID_SETTINGS, ID_EXIT
};

static HWND window;
static HFONT font;
static int dpi = 96;
static WCHAR ini[MAX_PATH];
static NOTIFYICONDATAW tray;
static HICON tray_light, tray_dark;
static UINT taskbar_created;

static int mode = ID_MANUAL;
static int light_at = 7 * 60, dark_at = 19 * 60;
static double lat, lon;
static int have_place;
static int wanted_before = -1; /* the schedule only acts on transitions */
static ULONGLONG tip_until;    /* UTC FILETIME at which the tray tooltip goes stale */
static int typed_before;       /* for city autocompletion */
static int alias_hit = -1;

/* ---------- theme ---------- */

static int is_light(void)
{
    DWORD v = 1, n = sizeof v;
    RegGetValueW(HKEY_CURRENT_USER, THEME_KEY, L"AppsUseLightTheme", RRF_RT_REG_DWORD, NULL, &v, &n);
    return v != 0;
}

static void set_theme(int light)
{
    DWORD v = light;
    RegSetKeyValueW(HKEY_CURRENT_USER, THEME_KEY, L"AppsUseLightTheme", REG_DWORD, &v, sizeof v);
    RegSetKeyValueW(HKEY_CURRENT_USER, THEME_KEY, L"SystemUsesLightTheme", REG_DWORD, &v, sizeof v);
    SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM)L"ImmersiveColorSet",
                        SMTO_ABORTIFHUNG, 200, NULL);
}

/* ---------- settings ---------- */

static int parse_time(const WCHAR *s, int *minutes)
{
    int h, m;
    WCHAR rest;
    if (swscanf(s, L"%d:%d %lc", &h, &m, &rest) != 2 || h < 0 || h > 23 || m < 0 || m > 59)
        return 0;
    *minutes = h * 60 + m;
    return 1;
}

static int parse_degrees(const WCHAR *s, double max, double *deg)
{
    WCHAR b[64], *end;
    lstrcpynW(b, s, 64);
    for (WCHAR *p = b; *p; p++)
        if (*p == L',')
            *p = L'.';
    double v = wcstod(b, &end);
    if (end == b)
        return 0;
    while (iswspace(*end))
        end++;
    if (*end || !(v >= -max && v <= max))
        return 0;
    *deg = v;
    return 1;
}

static void load(void)
{
    WCHAR s[64], t[64];
    mode = GetPrivateProfileIntW(L"duskswitch", L"mode", 0, ini) + ID_MANUAL;
    if (mode < ID_MANUAL || mode > ID_SUN)
        mode = ID_MANUAL;
    GetPrivateProfileStringW(L"duskswitch", L"light", L"07:00", s, 64, ini);
    parse_time(s, &light_at);
    GetPrivateProfileStringW(L"duskswitch", L"dark", L"19:00", s, 64, ini);
    parse_time(s, &dark_at);
    GetPrivateProfileStringW(L"duskswitch", L"lat", L"", s, 64, ini);
    GetPrivateProfileStringW(L"duskswitch", L"lon", L"", t, 64, ini);
    have_place = parse_degrees(s, 90, &lat) && parse_degrees(t, 180, &lon);
}

static void store(const WCHAR *key, const WCHAR *value)
{
    WritePrivateProfileStringW(L"duskswitch", key, value, ini);
}

/* ---------- schedule ---------- */

static ULONGLONG now_utc(void)
{
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    return ((ULONGLONG)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
}

static void to_local(ULONGLONG t, SYSTEMTIME *local)
{
    FILETIME ft = { (DWORD)t, (DWORD)(t >> 32) };
    SYSTEMTIME u;
    FileTimeToSystemTime(&ft, &u);
    SystemTimeToTzSpecificLocalTime(NULL, &u, local);
}

/* Theme the schedule wants at a UTC FILETIME: 1 light, 0 dark, -1 no schedule. */
static int wanted_at(ULONGLONG t)
{
    if (mode == ID_FIXED) {
        SYSTEMTIME l;
        to_local(t, &l);
        int m = l.wHour * 60 + l.wMinute;
        if (light_at <= dark_at)
            return m >= light_at && m < dark_at;
        return m >= light_at || m < dark_at;
    }
    if (mode == ID_SUN && have_place) {
        FILETIME ft = { (DWORD)t, (DWORD)(t >> 32) };
        SYSTEMTIME u;
        FileTimeToSystemTime(&ft, &u);
        return is_daytime(&u, lat, lon);
    }
    return -1;
}

static int wanted_theme(void)
{
    return wanted_at(now_utc());
}

/* The tooltip names the next scheduled change, searched minute by minute over the next 24 hours,
 * so it covers both modes and the days without sunrise or sunset. Searching only when the shown
 * change has passed keeps the timer cheap. */
static void update_tip(void)
{
    ULONGLONG now = now_utc();
    if (now < tip_until)
        return;
    WCHAR tip[ARRAYSIZE(tray.szTip)];
    lstrcpyW(tip, APP);
    tip_until = now + 60 * MINUTE; /* nothing ahead: look again in an hour */
    int w = wanted_at(now);
    if (w >= 0) {
        ULONGLONG t = now - now % MINUTE;
        for (int i = 0; i < 1440; i++) {
            t += MINUTE;
            int next = wanted_at(t);
            if (next != w) {
                SYSTEMTIME l;
                to_local(t, &l);
                swprintf(tip + lstrlenW(tip), ARRAYSIZE(tip) - lstrlenW(tip), L"\n%ls %02d:%02d",
                         tr(next ? S_LIGHT_AT : S_DARK_AT), l.wHour, l.wMinute);
                tip_until = t;
                break;
            }
        }
    }
    lstrcpyW(tray.szTip, tip);
    Shell_NotifyIconW(NIM_MODIFY, &tray);
}

static void refresh_tip(void)
{
    tip_until = 0;
    update_tip();
}

static void update_status(void)
{
    WCHAR s[256], sun[128] = L"", theme[128];
    if (have_place) {
        SYSTEMTIME l;
        int rise, set;
        GetLocalTime(&l);
        sun_times(&l, lat, lon, &rise, &set);
        if (rise >= 0 && set >= 0)
            swprintf(sun, 128, tr(S_TODAY), rise / 60, rise % 60, set / 60, set % 60);
        else
            lstrcpynW(sun, tr(S_NO_SUN), 128);
    }
    swprintf(theme, 128, tr(S_STATUS), tr(is_light() ? S_LIGHT : S_DARK));
    swprintf(s, 256, L"%ls\n%ls", theme, sun);
    SetDlgItemTextW(window, ID_STATUS, s);
}

static void check_schedule(void)
{
    int w = wanted_theme();
    if (w >= 0 && w != wanted_before && w != is_light())
        set_theme(w);
    wanted_before = w;
}

/* ---------- Windows startup ---------- */

static int starts_with_windows(void)
{
    return RegGetValueW(HKEY_CURRENT_USER, RUN_KEY, APP, RRF_RT_REG_SZ, NULL, NULL, NULL) == ERROR_SUCCESS;
}

static void set_startup(int on)
{
    if (!on) {
        RegDeleteKeyValueW(HKEY_CURRENT_USER, RUN_KEY, APP);
        return;
    }
    WCHAR exe[MAX_PATH], cmd[MAX_PATH + 16];
    GetModuleFileNameW(NULL, exe, MAX_PATH);
    swprintf(cmd, MAX_PATH + 16, L"\"%ls\" /tray", exe);
    RegSetKeyValueW(HKEY_CURRENT_USER, RUN_KEY, APP, REG_SZ, cmd, (lstrlenW(cmd) + 1) * sizeof(WCHAR));
}

/* ---------- icons ---------- */

static HICON make_icon(int kind, int light_frame, int size)
{
    static const BYTE mask[64 * 64 / 8];
    BITMAPV5HEADER bi = {
        .bV5Size = sizeof bi, .bV5Planes = 1, .bV5BitCount = 32, .bV5Compression = BI_BITFIELDS,
        .bV5RedMask = 0xff0000, .bV5GreenMask = 0xff00, .bV5BlueMask = 0xff, .bV5AlphaMask = 0xff000000,
    };
    void *bits;
    if (size > 64)
        size = 64;
    bi.bV5Width = size;
    bi.bV5Height = -size;
    HBITMAP color = CreateDIBSection(NULL, (BITMAPINFO *)&bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!color)
        return NULL;
    draw_icon(kind, light_frame, size, bits);
    HBITMAP m = CreateBitmap(size, size, 1, 1, mask);
    ICONINFO ii = { TRUE, 0, 0, m, color };
    HICON i = CreateIconIndirect(&ii);
    DeleteObject(color);
    DeleteObject(m);
    return i;
}

/* The tray icon shows the current theme; in dark mode the window icon gets a light frame. */
static void update_icons(void)
{
    static int shown = -1;
    int light = is_light();
    if (light == shown)
        return;
    shown = light;
    tray.hIcon = light ? tray_light : tray_dark;
    Shell_NotifyIconW(NIM_MODIFY, &tray);
    HICON big = make_icon(ICON_APP, !light, GetSystemMetrics(SM_CXICON));
    HICON small = make_icon(ICON_APP, !light, GetSystemMetrics(SM_CXSMICON));
    HICON old_big = (HICON)SendMessageW(window, WM_SETICON, ICON_BIG, (LPARAM)big);
    HICON old_small = (HICON)SendMessageW(window, WM_SETICON, ICON_SMALL, (LPARAM)small);
    if (old_big)
        DestroyIcon(old_big);
    if (old_small)
        DestroyIcon(old_small);
}

/* ---------- cities ---------- */

static void show_coords(int i)
{
    WCHAR s[32];
    swprintf(s, 32, L"%.2f", cities[i].lat);
    SetDlgItemTextW(window, ID_LAT, s);
    swprintf(s, 32, L"%.2f", cities[i].lon);
    SetDlgItemTextW(window, ID_LON, s);
}

static void show_city(HWND combo, int item)
{
    LRESULT i = SendMessageW(combo, CB_GETITEMDATA, item, 0);
    if (i >= 0 && (size_t)i < CITY_COUNT)
        show_coords((int)i);
}

static WCHAR shown[CITY_COUNT][80]; /* "City, Country" in the interface language */

static void name_cities(void)
{
    for (int i = 0; i < (int)CITY_COUNT; i++) {
        city_name(i, lang, shown[i], 80);
        int n = lstrlenW(shown[i]);
        if (cities[i].country != C_NONE)
            swprintf(shown[i] + n, 80 - n, L", %ls", countries[cities[i].country][lang]);
    }
}

/* Does name start with the n characters typed, ignoring case and accents? */
static int has_prefix(const WCHAR *typed, int n, const WCHAR *name, int len)
{
    return len >= n && CompareStringEx(LOCALE_NAME_USER_DEFAULT, NORM_IGNORECASE | NORM_IGNORENONSPACE,
                                       typed, n, name, n, NULL, NULL, 0) == CSTR_EQUAL;
}

/* Does the typed text start any name of city i, in any language? */
static int any_name_prefix(const WCHAR *typed, int n, int i)
{
    const WCHAR *p = cities[i].names;
    if (has_prefix(typed, n, cities[i].name, lstrlenW(cities[i].name)))
        return 1;
    while (p && *p) {
        const WCHAR *end = wcschr(p, L'|');
        int len = end ? (int)(end - p) : lstrlenW(p);
        if (len > 3 && has_prefix(typed, n, p + 3, len - 3))
            return 1;
        p = end ? end + 1 : NULL;
    }
    return 0;
}

static int sorts_before(int a, int b)
{
    return b < 0 || CompareStringEx(LOCALE_NAME_USER_DEFAULT, NORM_IGNORECASE, shown[a], -1,
                                    shown[b], -1, NULL, NULL, 0) == CSTR_LESS_THAN;
}

/* Completes the name while typing, ignoring case and accents; does not complete when deleting.
 * A match on a name in another language ("Munich" for Múnich) fills the coordinates now and
 * the name when the field loses focus, so typing is not interrupted. */
static void autocomplete(HWND combo)
{
    WCHAR t[128];
    int n = GetWindowTextW(combo, t, 128), best = -1, other = -1;
    alias_hit = -1;
    if (n > typed_before) {
        for (int i = 0; i < (int)CITY_COUNT; i++) {
            if (has_prefix(t, n, shown[i], lstrlenW(shown[i]))) {
                if (sorts_before(i, best))
                    best = i;
            } else if (any_name_prefix(t, n, i) && sorts_before(i, other)) {
                other = i;
            }
        }
        if (best >= 0) {
            LRESULT item = SendMessageW(combo, CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)shown[best]);
            SendMessageW(combo, CB_SETCURSEL, item, 0);
            SendMessageW(combo, CB_SETEDITSEL, 0, MAKELPARAM(n, -1));
            show_coords(best);
        } else if (other >= 0) {
            show_coords(other);
            alias_hit = other;
        }
    }
    typed_before = n;
}

static void finish_city(HWND combo)
{
    if (alias_hit < 0)
        return;
    SetWindowTextW(combo, shown[alias_hit]);
    typed_before = lstrlenW(shown[alias_hit]);
    alias_hit = -1;
}
static void about(void)
{
    WCHAR s[1024];
    swprintf(s, 1024, L"%ls\n\nhttps://github.com/gaboderrumbe/duskswitch", tr(S_ABOUT));
    MessageBoxW(window, s, APP L" " VERSION, MB_ICONINFORMATION);
}

/* ---------- window ---------- */

static int px(int v)
{
    return MulDiv(v, dpi, 96);
}

static HWND add(const WCHAR *cls, const WCHAR *label, DWORD style, int x, int y, int w, int h, int id)
{
    HWND c = CreateWindowExW(wcscmp(cls, L"EDIT") ? 0 : WS_EX_CLIENTEDGE, cls, label,
                             WS_CHILD | WS_VISIBLE | style, px(x), px(y), px(w), px(h),
                             window, (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE);
    return c;
}

static void add_controls(void)
{
    WCHAR s[128];
    const DWORD radio = BS_AUTORADIOBUTTON, field = WS_TABSTOP | ES_AUTOHSCROLL;

    add(L"BUTTON", tr(S_MANUAL), radio | WS_GROUP | WS_TABSTOP, 12, 10, 320, 22, ID_MANUAL);
    add(L"BUTTON", tr(S_FIXED), radio, 12, 36, 320, 22, ID_FIXED);
    add(L"STATIC", tr(S_LIGHT_AT), WS_GROUP, 32, 66, 80, 20, -1);
    swprintf(s, 32, L"%02d:%02d", light_at / 60, light_at % 60);
    add(L"EDIT", s, field, 112, 63, 55, 23, ID_LIGHT_AT);
    add(L"STATIC", tr(S_DARK_AT), 0, 182, 66, 90, 20, -1);
    swprintf(s, 32, L"%02d:%02d", dark_at / 60, dark_at % 60);
    add(L"EDIT", s, field, 277, 63, 55, 23, ID_DARK_AT);

    add(L"BUTTON", tr(S_SUN), radio, 12, 96, 320, 22, ID_SUN);
    add(L"STATIC", tr(S_CITY), WS_GROUP, 32, 126, 58, 20, -1);
    HWND combo = add(L"COMBOBOX", L"", CBS_DROPDOWN | CBS_SORT | CBS_AUTOHSCROLL | WS_VSCROLL | WS_TABSTOP,
                     92, 123, 240, 240, ID_CITY);
    name_cities();
    for (size_t i = 0; i < CITY_COUNT; i++) {
        LRESULT k = SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)shown[i]);
        SendMessageW(combo, CB_SETITEMDATA, k, (LPARAM)i);
    }
    GetPrivateProfileStringW(L"duskswitch", L"city", L"", s, 128, ini);
    SetWindowTextW(combo, s);
    typed_before = lstrlenW(s);

    add(L"STATIC", tr(S_LAT), 0, 32, 157, 58, 20, -1);
    add(L"EDIT", L"", field, 92, 154, 75, 23, ID_LAT);
    add(L"STATIC", tr(S_LON), 0, 177, 157, 76, 20, -1);
    add(L"EDIT", L"", field, 255, 154, 77, 23, ID_LON);
    if (have_place) {
        swprintf(s, 32, L"%.2f", lat);
        SetDlgItemTextW(window, ID_LAT, s);
        swprintf(s, 32, L"%.2f", lon);
        SetDlgItemTextW(window, ID_LON, s);
    }

    add(L"BUTTON", tr(S_STARTUP), BS_AUTOCHECKBOX | WS_TABSTOP | WS_GROUP, 12, 192, 286, 22, ID_STARTUP);
    add(L"BUTTON", L"?", WS_TABSTOP, 306, 191, 26, 24, ID_ABOUT);
    add(L"STATIC", L"", 0, 12, 222, 320, 40, ID_STATUS);
    add(L"BUTTON", tr(S_SWITCH), WS_TABSTOP | WS_GROUP, 12, 270, 150, 30, ID_SWITCH);
    add(L"BUTTON", tr(S_SAVE), BS_DEFPUSHBUTTON | WS_TABSTOP, 182, 270, 150, 30, ID_SAVE);

    CheckRadioButton(window, ID_MANUAL, ID_SUN, mode);
    CheckDlgButton(window, ID_STARTUP, starts_with_windows() ? BST_CHECKED : BST_UNCHECKED);
}

static void save(void)
{
    WCHAR l[64], d[64], la[64], lo[64], city_name[128], n[2] = { 0 };
    int ml, md, m = ID_MANUAL;
    double a = 0, b = 0;

    for (int i = ID_MANUAL; i <= ID_SUN; i++)
        if (IsDlgButtonChecked(window, i))
            m = i;
    GetDlgItemTextW(window, ID_LIGHT_AT, l, 64);
    GetDlgItemTextW(window, ID_DARK_AT, d, 64);
    GetDlgItemTextW(window, ID_LAT, la, 64);
    GetDlgItemTextW(window, ID_LON, lo, 64);
    GetDlgItemTextW(window, ID_CITY, city_name, 128);

    if (!parse_time(l, &ml) || !parse_time(d, &md)) {
        MessageBoxW(window, tr(S_BAD_TIME), APP, MB_ICONWARNING);
        return;
    }
    int place = parse_degrees(la, 90, &a) && parse_degrees(lo, 180, &b);
    if (!place && (m == ID_SUN || *la || *lo)) {
        MessageBoxW(window, tr(S_BAD_PLACE), APP, MB_ICONWARNING);
        return;
    }

    mode = m;
    light_at = ml;
    dark_at = md;
    have_place = place;
    lat = a;
    lon = b;

    n[0] = L'0' + (m - ID_MANUAL);
    store(L"mode", n);
    store(L"light", l);
    store(L"dark", d);
    store(L"city", city_name);
    store(L"lat", la);
    store(L"lon", lo);
    set_startup(IsDlgButtonChecked(window, ID_STARTUP) == BST_CHECKED);

    wanted_before = -1;
    check_schedule();
    refresh_tip();
    update_status();
}

static void show(void)
{
    update_status();
    ShowWindow(window, SW_SHOW);
    ShowWindow(window, SW_RESTORE);
    SetForegroundWindow(window);
}

static void tray_menu(void)
{
    POINT p;
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING, ID_SWITCH, tr(S_MENU_SWITCH));
    AppendMenuW(m, MF_STRING, ID_SETTINGS, tr(S_MENU_SETTINGS));
    AppendMenuW(m, MF_STRING, ID_ABOUT, tr(S_MENU_ABOUT));
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING, ID_EXIT, tr(S_MENU_EXIT));
    GetCursorPos(&p);
    SetForegroundWindow(window);
    TrackPopupMenu(m, TPM_RIGHTBUTTON, p.x, p.y, 0, window, NULL);
    DestroyMenu(m);
}

static LRESULT CALLBACK window_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == taskbar_created && taskbar_created) { /* Explorer restarted */
        Shell_NotifyIconW(NIM_ADD, &tray);
        return 0;
    }
    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_CITY:
            if (HIWORD(wp) == CBN_EDITUPDATE)
                autocomplete((HWND)lp);
            else if (HIWORD(wp) == CBN_SELCHANGE)
                show_city((HWND)lp, (int)SendMessageW((HWND)lp, CB_GETCURSEL, 0, 0));
            else if (HIWORD(wp) == CBN_KILLFOCUS)
                finish_city((HWND)lp);
            break;
        case ID_MANUAL:
        case ID_FIXED:
        case ID_SUN:
            /* the labels and fields between the options start their own groups,
             * so Windows would not clear the other options by itself */
            CheckRadioButton(w, ID_MANUAL, ID_SUN, LOWORD(wp));
            break;
        case ID_ABOUT:    about(); break;
        case ID_SWITCH:   set_theme(!is_light()); break;
        case ID_SAVE:
        case IDOK:        save(); break;
        case ID_SETTINGS: show(); break;
        case IDCANCEL:    ShowWindow(w, SW_HIDE); break;
        case ID_EXIT:     DestroyWindow(w); break;
        }
        return 0;
    case WM_TIMER:
        check_schedule();
        update_tip();
        if (IsWindowVisible(w))
            update_status();
        return 0;
    case WM_SETTINGCHANGE:
        if (lp && !lstrcmpW((const WCHAR *)lp, L"ImmersiveColorSet")) {
            update_icons();
            if (IsWindowVisible(w))
                update_status();
        }
        break;
    case WM_POWERBROADCAST:
    case WM_TIMECHANGE:
        check_schedule();
        refresh_tip();
        break;
    case WM_TRAY:
        if (lp == WM_LBUTTONUP)
            show();
        else if (lp == WM_RBUTTONUP)
            tray_menu();
        return 0;
    case WM_SHOW:
        show();
        return 0;
    case WM_CTLCOLORSTATIC:
        SetBkMode((HDC)wp, TRANSPARENT);
        return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);
    case WM_CLOSE:
        ShowWindow(w, SW_HIDE);
        return 0;
    case WM_DESTROY:
        Shell_NotifyIconW(NIM_DELETE, &tray);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE h, HINSTANCE prev, PWSTR args, int show_cmd)
{
    (void)prev;
    (void)show_cmd;
    if (!lstrcmpiW(args, L"/toggle")) {
        set_theme(!is_light());
        return 0;
    }
    int hidden = !lstrcmpiW(args, L"/tray");

    CreateMutexW(NULL, FALSE, L"Local\\DuskSwitchMutex");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND other = FindWindowW(APP, NULL);
        if (other && !hidden) {
            DWORD pid;
            GetWindowThreadProcessId(other, &pid);
            AllowSetForegroundWindow(pid);
            PostMessageW(other, WM_SHOW, 0, 0);
        }
        return 0;
    }

    lang_init();
    GetModuleFileNameW(NULL, ini, MAX_PATH);
    WCHAR *dot = wcsrchr(ini, L'.');
    if (dot && dot + 4 < ini + MAX_PATH)
        lstrcpyW(dot, L".ini");
    load();
    if (starts_with_windows())
        set_startup(1); /* portable: keep the startup entry pointing at this copy */

    SetProcessDPIAware();
    HDC dc = GetDC(NULL);
    dpi = GetDeviceCaps(dc, LOGPIXELSX);
    ReleaseDC(NULL, dc);
    NONCLIENTMETRICSW ncm = { .cbSize = sizeof ncm };
    SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof ncm, &ncm, 0);
    font = CreateFontIndirectW(&ncm.lfMessageFont);

    WNDCLASSW wc = {
        .lpfnWndProc = window_proc, .hInstance = h, .lpszClassName = APP,
        .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW),
        .hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1),
    };
    RegisterClassW(&wc);
    tray_light = make_icon(ICON_LIGHT, 0, GetSystemMetrics(SM_CXSMICON));
    tray_dark = make_icon(ICON_DARK, 1, GetSystemMetrics(SM_CXSMICON));

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT r = { 0, 0, px(344), px(312) };
    AdjustWindowRect(&r, style, FALSE);
    window = CreateWindowExW(0, APP, APP, style, CW_USEDEFAULT, CW_USEDEFAULT,
                             r.right - r.left, r.bottom - r.top, NULL, NULL, h, NULL);
    add_controls();

    tray.cbSize = sizeof tray;
    tray.hWnd = window;
    tray.uID = 1;
    tray.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    tray.uCallbackMessage = WM_TRAY;
    tray.hIcon = is_light() ? tray_light : tray_dark;
    lstrcpyW(tray.szTip, APP);
    Shell_NotifyIconW(NIM_ADD, &tray);
    taskbar_created = RegisterWindowMessageW(L"TaskbarCreated");
    update_icons();
    update_tip();

    SetTimer(window, CLOCK_TIMER, 15000, NULL);
    check_schedule();
    if (!hidden)
        show();

    MSG m;
    while (GetMessageW(&m, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(window, &m)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
    }
    return 0;
}
