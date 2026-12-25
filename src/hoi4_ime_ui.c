/*
 * hoi4_ime_ui.dll - Enables SDL_IME_SHOW_UI=1 in Hearts of Iron IV.
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 COOOER（海藻怡）
 *
 * Loaded by the version.dll proxy from the game's plugins directory.
 * Sets and verifies the process-local SDL hint, reposition the Windows IME
 * candidate window near the mouse cursor (hooking the game's IMM32 calls and
 * refreshing the composition/candidate position with a window timer on the
 * game thread), writes a startup log, and exports
 * Hoi4Plugin_GetStatus for plugin status tools.
 * No CRT dependency; imports only KERNEL32.dll.
 */

typedef unsigned int DWORD;
typedef unsigned short WORD;
typedef unsigned short WCHAR;
typedef int BOOL;
typedef int LONG;
typedef unsigned long long SIZE_T;
typedef void *HANDLE;
typedef void *HMODULE;
typedef void *HINSTANCE;
typedef void *LPVOID;
typedef void *HMONITOR;

typedef struct {
    WORD year;
    WORD month;
    WORD day_of_week;
    WORD day;
    WORD hour;
    WORD minute;
    WORD second;
    WORD milliseconds;
} SYSTEMTIME;

typedef struct {
    int loaded;
    int set_ok;
    int verify_ok;
    int log_ok;
    int ime_candidate_hook;
    int ime_composition_hook;
    int ime_position_ok;
    int config_state;
    int follow_mouse;
    DWORD set_error;
    DWORD log_stage;
    DWORD log_error;
    DWORD ime_error;
    DWORD process_id;
    WCHAR dll_path[520];
    WCHAR log_directory[600];
    WCHAR log_path[640];
    WCHAR config_path[640];
    WCHAR value_before[32];
    WCHAR value_after[32];
} PluginState;

/* Minimal Win32 structures used by the IME positioning hooks. */
typedef struct {
    LONG x;
    LONG y;
} POINT;

typedef struct {
    LONG left;
    LONG top;
    LONG right;
    LONG bottom;
} RECT;

typedef struct {
    DWORD dwIndex;
    DWORD dwStyle;
    POINT ptCurrentPos;
    RECT rcArea;
} CANDIDATEFORM;

typedef struct {
    DWORD dwStyle;
    POINT ptCurrentPos;
    RECT rcArea;
} COMPOSITIONFORM;

typedef struct {
    DWORD cbSize;
    RECT rcMonitor;
    RECT rcWork;
    DWORD dwFlags;
} MONITORINFO;

typedef struct {
    DWORD OriginalFirstThunk;
    DWORD TimeDateStamp;
    DWORD ForwarderChain;
    DWORD Name;
    DWORD FirstThunk;
} IMAGE_IMPORT_DESCRIPTOR;

typedef struct {
    WCHAR *data;
    DWORD length;
    DWORD capacity;
    int overflow;
} WideBuilder;

enum {
    DLL_PROCESS_ATTACH = 1,
    CP_UTF8 = 65001,
    ENV_VALUE_CAPACITY = 32,
    LOG_TEXT_CAPACITY = 2048,
    LOG_UTF8_CAPACITY = 8192,
    FILE_SHARE_READ = 1,
    FILE_SHARE_WRITE = 2,
    GENERIC_WRITE = 0x40000000,
    CREATE_ALWAYS = 2,
    OPEN_EXISTING = 3,
    FILE_ATTRIBUTE_NORMAL = 0x80,
    CONFIG_STATE_DEFAULT = 0,
    CONFIG_STATE_LOADED = 1,
    CONFIG_STATE_CREATED = 2,
    PAGE_EXECUTE_READWRITE = 0x40,
    CFS_RECT = 0x0001,
    CFS_POINT = 0x0002,
    CFS_FORCE_POSITION = 0x0020,
    CFS_CANDIDATEPOS = 0x0040,
    CFS_EXCLUDE = 0x0080,
    MONITOR_DEFAULTTONEAREST = 2,
    LOG_STAGE_PATH = 1,
    LOG_STAGE_CONVERT = 2,
    LOG_STAGE_OPEN = 3,
    LOG_STAGE_BOM = 4,
    LOG_STAGE_BODY = 5
};

#define ENV_NAME L"SDL_IME_SHOW_UI"
#define LOG_DIRECTORY_NAME L"hoi4_ime_ui"
#define LOG_FILE_NAME L"hoi4_ime_ui.log"
#define CONFIG_FILE_NAME L"config.ini"
/* Reserved candidate panel size when keeping it away from work-area edges.
 * Sogou's panel is wider than 360px (about 440px) and needs bottom clearance:
 * if the anchor is left too close to the bottom edge, Sogou internally flips
 * the panel above the anchor once, then ignores later Y updates (Y sticks
 * while X keeps following). Keeping enough clearance avoids that state. */
#define CANDIDATE_SAFE_WIDTH 480
#define CANDIDATE_SAFE_HEIGHT 160
#define GENERIC_READ_VALUE 0x80000000u

typedef void (*FarProc)(void);

__declspec(dllimport) BOOL DisableThreadLibraryCalls(HINSTANCE);
__declspec(dllimport) BOOL SetEnvironmentVariableW(const WCHAR *, const WCHAR *);
__declspec(dllimport) DWORD GetEnvironmentVariableW(const WCHAR *, WCHAR *, DWORD);
__declspec(dllimport) DWORD GetModuleFileNameW(HINSTANCE, WCHAR *, DWORD);
__declspec(dllimport) HMODULE GetModuleHandleW(const WCHAR *);
__declspec(dllimport) HMODULE LoadLibraryW(const WCHAR *);
__declspec(dllimport) FarProc GetProcAddress(HMODULE, const char *);
__declspec(dllimport) BOOL VirtualProtect(LPVOID, SIZE_T, DWORD, DWORD *);
__declspec(dllimport) DWORD GetCurrentProcessId(void);
__declspec(dllimport) void GetLocalTime(SYSTEMTIME *);
__declspec(dllimport) BOOL CreateDirectoryW(const WCHAR *, LPVOID);
__declspec(dllimport) HANDLE CreateFileW(const WCHAR *, DWORD, DWORD, LPVOID, DWORD, DWORD, HANDLE);
__declspec(dllimport) BOOL WriteFile(HANDLE, const void *, DWORD, DWORD *, LPVOID);
__declspec(dllimport) BOOL ReadFile(HANDLE, void *, DWORD, DWORD *, LPVOID);
__declspec(dllimport) BOOL CloseHandle(HANDLE);
__declspec(dllimport) int WideCharToMultiByte(unsigned int, DWORD, const WCHAR *, int, char *, int, const char *, BOOL *);
__declspec(dllimport) DWORD GetLastError(void);
__declspec(dllimport) HANDLE CreateThread(LPVOID, SIZE_T, DWORD (*)(LPVOID), LPVOID, DWORD, DWORD *);
__declspec(dllimport) void Sleep(DWORD);

#if defined(_MSC_VER)
#pragma function(memcpy)
#define USED
#else
#define USED __attribute__((used))
#endif

#if defined(__MINGW32__) && !defined(_MSC_VER)
/*
 * Zig 0.13 的 MinGW 驱动即使带 -nostdlib 也会用 -INCLUDE:_tls_index 链接；
 * 本插件不使用线程局部存储，提供一个占位定义即可通过无 CRT 链接。
 */
unsigned long _tls_index = 0;
#endif

/* GCC and Clang builds use -fno-builtin so this stays CRT-free. */
USED void *memcpy(void *destination, const void *source, unsigned long long size)
{
    unsigned char *out = (unsigned char *)destination;
    const unsigned char *in = (const unsigned char *)source;

    while (size != 0) {
        *out++ = *in++;
        --size;
    }
    return destination;
}

static PluginState g_plugin;
static WCHAR g_log_text[LOG_TEXT_CAPACITY];
static char g_log_utf8[LOG_UTF8_CAPACITY];
static char g_config_buffer[4097];

static void builder_init(WideBuilder *builder, WCHAR *data, DWORD capacity)
{
    builder->data = data;
    builder->length = 0;
    builder->capacity = capacity;
    builder->overflow = 0;
    if (capacity != 0) data[0] = 0;
}

static void builder_append_n(WideBuilder *builder, const WCHAR *text, DWORD count)
{
    DWORD index;

    for (index = 0; index < count && text[index] != 0; ++index) {
        if (builder->length + 1 >= builder->capacity) {
            builder->overflow = 1;
            return;
        }
        builder->data[builder->length++] = text[index];
    }
    builder->data[builder->length] = 0;
}

static void builder_append(WideBuilder *builder, const WCHAR *text)
{
    DWORD index = 0;

    while (text[index] != 0) ++index;
    builder_append_n(builder, text, index);
}

static void builder_append_number(WideBuilder *builder, DWORD value)
{
    WCHAR digits[10];
    DWORD count = 0;

    do {
        digits[count++] = (WCHAR)(L'0' + value % 10);
        value /= 10;
    } while (value != 0 && count < 10);

    while (count != 0) {
        WCHAR digit = digits[--count];
        builder_append_n(builder, &digit, 1);
    }
}

static void builder_append_two_digits(WideBuilder *builder, WORD value)
{
    WCHAR digits[2];

    digits[0] = (WCHAR)(L'0' + (value / 10) % 10);
    digits[1] = (WCHAR)(L'0' + value % 10);
    builder_append_n(builder, digits, 2);
}

static void builder_append_time(WideBuilder *builder)
{
    SYSTEMTIME time;

    GetLocalTime(&time);
    builder_append(builder, L"[");
    builder_append_number(builder, time.year);
    builder_append(builder, L"-");
    builder_append_two_digits(builder, time.month);
    builder_append(builder, L"-");
    builder_append_two_digits(builder, time.day);
    builder_append(builder, L" ");
    builder_append_two_digits(builder, time.hour);
    builder_append(builder, L":");
    builder_append_two_digits(builder, time.minute);
    builder_append(builder, L":");
    builder_append_two_digits(builder, time.second);
    builder_append(builder, L"] ");
}

static int read_environment(WCHAR *value, DWORD capacity)
{
    DWORD length = GetEnvironmentVariableW(ENV_NAME, value, capacity);

    if (length == 0 || length >= capacity) {
        value[0] = 0;
        return 0;
    }
    value[length] = 0;
    return 1;
}

static int value_is_enabled(const WCHAR *value)
{
    return value[0] == L'1' && value[1] == 0;
}

/* ------------------------------------------------------------------------- */
/* IME candidate window positioning                                          */
/* ------------------------------------------------------------------------- */

typedef BOOL (*GetCursorPosFn)(POINT *);
typedef void *(*GetForegroundWindowFn)(void);
typedef DWORD (*GetWindowThreadProcessIdFn)(void *, DWORD *);
typedef BOOL (*ScreenToClientFn)(void *, POINT *);
typedef BOOL (*ClientToScreenFn)(void *, POINT *);
typedef BOOL (*GetClientRectFn)(void *, RECT *);
typedef void *(*MonitorFromPointFn)(POINT, DWORD);
typedef BOOL (*GetMonitorInfoWFn)(void *, MONITORINFO *);
typedef BOOL (*ImmSetCandidateWindowFn)(void *, CANDIDATEFORM *);
typedef BOOL (*ImmSetCompositionWindowFn)(void *, COMPOSITIONFORM *);
typedef void *(*ImmGetContextFn)(void *);
typedef BOOL (*ImmReleaseContextFn)(void *, void *);
typedef void *(*SetTimerFn)(void *, unsigned long long, unsigned int, void (*)(void *, unsigned int, unsigned long long, unsigned int));

static ImmSetCandidateWindowFn g_orig_set_candidate;
static ImmSetCompositionWindowFn g_orig_set_composition;
static ImmGetContextFn g_imm_get_context;
static ImmReleaseContextFn g_imm_release_context;
static SetTimerFn g_set_timer;
static void *g_game_window;
static void *g_timer_window;

static GetCursorPosFn g_get_cursor_pos;
static GetForegroundWindowFn g_get_foreground_window;
static GetWindowThreadProcessIdFn g_get_window_thread_process_id;
static ScreenToClientFn g_screen_to_client;
static ClientToScreenFn g_client_to_screen;
static GetClientRectFn g_get_client_rect;
static MonitorFromPointFn g_monitor_from_point;
static GetMonitorInfoWFn g_get_monitor_info_w;
static int g_user32_loaded;
static int g_user32_ok;

static int load_user32_api(void)
{
    HMODULE module;

    if (g_user32_loaded) return g_user32_ok;
    g_user32_loaded = 1;
    module = GetModuleHandleW(L"user32.dll");
    if (!module) module = LoadLibraryW(L"user32.dll");
    if (!module) return 0;

    g_get_cursor_pos = (GetCursorPosFn)GetProcAddress(module, "GetCursorPos");
    g_get_foreground_window = (GetForegroundWindowFn)GetProcAddress(module, "GetForegroundWindow");
    g_get_window_thread_process_id = (GetWindowThreadProcessIdFn)GetProcAddress(module, "GetWindowThreadProcessId");
    g_screen_to_client = (ScreenToClientFn)GetProcAddress(module, "ScreenToClient");
    g_client_to_screen = (ClientToScreenFn)GetProcAddress(module, "ClientToScreen");
    g_get_client_rect = (GetClientRectFn)GetProcAddress(module, "GetClientRect");
    g_monitor_from_point = (MonitorFromPointFn)GetProcAddress(module, "MonitorFromPoint");
    g_get_monitor_info_w = (GetMonitorInfoWFn)GetProcAddress(module, "GetMonitorInfoW");
    g_set_timer = (SetTimerFn)GetProcAddress(module, "SetTimer");

    g_user32_ok = g_get_cursor_pos && g_get_foreground_window &&
                  g_get_window_thread_process_id && g_screen_to_client &&
                  g_client_to_screen && g_get_client_rect;
    return g_user32_ok;
}

static void *resolve_game_window(void)
{
    void *window;
    DWORD pid = 0;

    if (!load_user32_api()) return g_game_window;
    window = g_get_foreground_window();
    if (window) {
        g_get_window_thread_process_id(window, &pid);
        if (pid == g_plugin.process_id) {
            g_game_window = window;
            return window;
        }
    }
    return g_game_window;
}

static void *active_game_window(void)
{
    return resolve_game_window();
}

/* Compute a point near the mouse in both client and screen coordinates. */
static int compute_ime_anchor(void *window, POINT *client_out, POINT *screen_out)
{
    RECT client_rect;
    POINT cursor;
    POINT client;
    POINT screen;
    LONG width;
    LONG height;

    if (!g_get_client_rect(window, &client_rect)) return 0;
    width = client_rect.right - client_rect.left;
    height = client_rect.bottom - client_rect.top;
    if (width <= 0 || height <= 0) return 0;
    if (!g_get_cursor_pos(&cursor)) return 0;

    client = cursor;
    if (!g_screen_to_client(window, &client)) return 0;

    if (client.x >= 0 && client.y >= 0 && client.x < width && client.y < height) {
        screen = cursor;
        screen.x += 16;
        screen.y += 20;

        if (g_monitor_from_point && g_get_monitor_info_w) {
            void *monitor = g_monitor_from_point(cursor, MONITOR_DEFAULTTONEAREST);
            if (monitor) {
                MONITORINFO info;
                info.cbSize = (DWORD)sizeof(info);
                if (g_get_monitor_info_w(monitor, &info)) {
                    LONG left = info.rcWork.left + 8;
                    LONG top = info.rcWork.top + 8;
                    LONG right = info.rcWork.right - 8;
                    LONG bottom = info.rcWork.bottom - 8;

                    /* Keep the candidate area near the cursor. */
                    if (screen.x + CANDIDATE_SAFE_WIDTH > right) screen.x = cursor.x - CANDIDATE_SAFE_WIDTH;
                    if (screen.y + CANDIDATE_SAFE_HEIGHT > bottom) screen.y = cursor.y - CANDIDATE_SAFE_HEIGHT;
                    if (screen.x < left) screen.x = left;
                    if (screen.y < top) screen.y = top;
                    if (screen.x > right) screen.x = right;
                    if (screen.y > bottom) screen.y = bottom;
                }
            }
        }

        client = screen;
        if (!g_screen_to_client(window, &client)) return 0;
        if (client.x < 0) client.x = 0;
        if (client.y < 0) client.y = 0;
        if (client.x >= width) client.x = width - 1;
        if (client.y >= height) client.y = height - 1;
    } else {
        /* Cursor is outside the game window: use the window center. */
        client.x = width / 2;
        client.y = height / 2;
        screen = client;
        if (!g_client_to_screen(window, &screen)) return 0;
    }

    *client_out = client;
    *screen_out = screen;
    return 1;
}

static int override_candidate_form(CANDIDATEFORM *form)
{
    void *window;
    POINT client;
    POINT screen;

    if (!form) return 0;
    window = active_game_window();
    if (!window) return 0;
    if (!compute_ime_anchor(window, &client, &screen)) return 0;
    (void)client;

    form->dwStyle = CFS_CANDIDATEPOS;
    form->ptCurrentPos = screen;
    form->rcArea.left = 0;
    form->rcArea.top = 0;
    form->rcArea.right = 0;
    form->rcArea.bottom = 0;
    return 1;
}

static int override_composition_form(COMPOSITIONFORM *form)
{
    void *window;
    POINT client;
    POINT screen;

    if (!form) return 0;
    window = active_game_window();
    if (!window) return 0;
    if (!compute_ime_anchor(window, &client, &screen)) return 0;
    (void)screen;

    form->dwStyle = CFS_POINT;
    form->ptCurrentPos = client;
    form->rcArea.left = 0;
    form->rcArea.top = 0;
    form->rcArea.right = 0;
    form->rcArea.bottom = 0;
    return 1;
}

static BOOL hook_set_candidate(void *himc, CANDIDATEFORM *form)
{
    CANDIDATEFORM copy;

    if (g_orig_set_candidate && form) {
        copy = *form;
        if (override_candidate_form(&copy)) {
            return g_orig_set_candidate(himc, &copy);
        }
    }
    if (g_orig_set_candidate) return g_orig_set_candidate(himc, form);
    return 0;
}

static BOOL hook_set_composition(void *himc, COMPOSITIONFORM *form)
{
    COMPOSITIONFORM copy;

    if (g_orig_set_composition && form) {
        copy = *form;
        if (override_composition_form(&copy)) {
            return g_orig_set_composition(himc, &copy);
        }
    }
    if (g_orig_set_composition) return g_orig_set_composition(himc, form);
    return 0;
}

static POINT g_last_screen_anchor;
static int g_have_anchor;

/*
 * Runs on the game's UI thread (WM_TIMER). The game only calls
 * ImmSetCompositionWindow once while loading (CFS_FORCE_POSITION at 1,1),
 * so refreshing the IME position here makes candidate windows follow the
 * mouse whenever the player types in an in-game text field.
 */
static void follow_timer_proc(void *hwnd, unsigned int msg, unsigned long long id, unsigned int time)
{
    void *himc;
    POINT client;
    POINT screen;

    (void)msg; (void)id; (void)time;
    if (!g_plugin.follow_mouse) return;
    if (!hwnd) hwnd = resolve_game_window();
    if (!hwnd) return;
    himc = g_imm_get_context ? g_imm_get_context(hwnd) : 0;
    if (!himc) return;
    if (compute_ime_anchor(hwnd, &client, &screen)) {
        int moved = !g_have_anchor ||
                    screen.x - g_last_screen_anchor.x > 3 || g_last_screen_anchor.x - screen.x > 3 ||
                    screen.y - g_last_screen_anchor.y > 3 || g_last_screen_anchor.y - screen.y > 3;
        if (moved) {
            COMPOSITIONFORM cf;
            CANDIDATEFORM cand;
            cf.dwStyle = CFS_POINT;
            cf.ptCurrentPos = client;
            cf.rcArea.left = cf.rcArea.top = cf.rcArea.right = cf.rcArea.bottom = 0;
            cand.dwIndex = 0;
            cand.dwStyle = CFS_CANDIDATEPOS;
            cand.ptCurrentPos = screen;
            cand.rcArea.left = cand.rcArea.top = cand.rcArea.right = cand.rcArea.bottom = 0;
            if (g_orig_set_composition) g_orig_set_composition(himc, &cf);
            if (g_orig_set_candidate) g_orig_set_candidate(himc, &cand);
            g_last_screen_anchor = screen;
            g_have_anchor = 1;
        }
    }
    if (g_imm_release_context) g_imm_release_context(hwnd, himc);
}

/* Watches for the game window and attaches the positioning timer to it. */
static DWORD __stdcall follow_watch_thread(LPVOID param)
{
    HMODULE imm;

    (void)param;
    Sleep(300);
    imm = GetModuleHandleW(L"imm32.dll");
    if (!imm) imm = LoadLibraryW(L"imm32.dll");
    if (imm) {
        g_imm_get_context = (ImmGetContextFn)GetProcAddress(imm, "ImmGetContext");
        g_imm_release_context = (ImmReleaseContextFn)GetProcAddress(imm, "ImmReleaseContext");
    }
    for (;;) {
        Sleep(150);
        if (!g_plugin.follow_mouse) continue;
        if (!resolve_game_window()) continue;
        if (g_game_window && g_game_window != g_timer_window && g_set_timer) {
            g_timer_window = g_game_window;
            g_set_timer(g_game_window, 0x494D45ULL, 40, follow_timer_proc);
        }
    }
    return 0;
}

static void start_follow_timer(void)
{
    HANDLE thread = CreateThread(0, 0, follow_watch_thread, 0, 0, 0);
    if (thread) CloseHandle(thread);
}

static DWORD read_u32(const unsigned char *data)
{
    return (DWORD)data[0] |
           ((DWORD)data[1] << 8) |
           ((DWORD)data[2] << 16) |
           ((DWORD)data[3] << 24);
}

static WORD read_u16(const unsigned char *data)
{
    return (WORD)((WORD)data[0] | ((WORD)data[1] << 8));
}

static int text_equal(const char *a, const char *b)
{
    while (*a != 0 && *b != 0 && *a == *b) {
        ++a;
        ++b;
    }
    return *a == 0 && *b == 0;
}

static int text_equal_ci(const char *a, const char *b)
{
    while (*a != 0 && *b != 0) {
        unsigned char ca = (unsigned char)*a++;
        unsigned char cb = (unsigned char)*b++;
        if (ca >= 'A' && ca <= 'Z') ca = (unsigned char)(ca + ('a' - 'A'));
        if (cb >= 'A' && cb <= 'Z') cb = (unsigned char)(cb + ('a' - 'A'));
        if (ca != cb) return 0;
    }
    return *a == 0 && *b == 0;
}

static int patch_iat_slot(void **slot, void *replacement, void **old_value)
{
    DWORD old_protect = 0;
    void *original;

    if (!slot || !*slot) return 0;
    original = *slot;
    if (!VirtualProtect(slot, (SIZE_T)sizeof(void *), PAGE_EXECUTE_READWRITE, &old_protect)) {
        g_plugin.ime_error = GetLastError();
        return 0;
    }
    *slot = replacement;
    VirtualProtect(slot, (SIZE_T)sizeof(void *), old_protect, &old_protect);
    *old_value = original;
    return 1;
}

static void install_ime_position_hooks(void)
{
    unsigned char *base;
    DWORD lfanew;
    WORD magic;
    DWORD optional_offset;
    DWORD import_directory_offset;
    DWORD import_rva;
    IMAGE_IMPORT_DESCRIPTOR *descriptor;

    g_plugin.ime_candidate_hook = 0;
    g_plugin.ime_composition_hook = 0;
    g_plugin.ime_position_ok = 0;
    g_plugin.ime_error = 0;

    base = (unsigned char *)GetModuleHandleW(0);
    if (!base) {
        g_plugin.ime_error = GetLastError();
        return;
    }
    lfanew = read_u32(base + 0x3C);
    if (lfanew == 0 || lfanew > 0x100000u) {
        g_plugin.ime_error = 0x1001u;
        return;
    }
    magic = read_u16(base + lfanew + 24);
    if (magic != 0x20Bu && magic != 0x10Bu) {
        g_plugin.ime_error = 0x1002u;
        return;
    }
    optional_offset = lfanew + 24;
    import_directory_offset = optional_offset + (magic == 0x20Bu ? 0x70u : 0x60u);
    import_rva = read_u32(base + import_directory_offset + 8);
    if (import_rva == 0) {
        g_plugin.ime_error = 0x1003u;
        return;
    }

    descriptor = (IMAGE_IMPORT_DESCRIPTOR *)(base + import_rva);
    while (descriptor->Name != 0) {
        const char *dll_name = (const char *)(base + descriptor->Name);
        if (text_equal_ci(dll_name, "IMM32.dll")) {
            unsigned long long *original_thunk;
            unsigned long long *first_thunk;
            DWORD index;

            original_thunk = (unsigned long long *)(base +
                (descriptor->OriginalFirstThunk ? descriptor->OriginalFirstThunk : descriptor->FirstThunk));
            first_thunk = (unsigned long long *)(base + descriptor->FirstThunk);
            for (index = 0; original_thunk[index] != 0; ++index) {
                const char *name;
                if ((original_thunk[index] & 0x8000000000000000ULL) != 0) continue;
                name = (const char *)(base + (DWORD)(original_thunk[index] & 0x7FFFFFFFULL) + 2);

                if (!g_plugin.ime_candidate_hook &&
                    text_equal(name, "ImmSetCandidateWindow")) {
                    void *old_value = 0;
                    if (patch_iat_slot((void **)&first_thunk[index],
                                       (void *)hook_set_candidate, &old_value)) {
                        g_orig_set_candidate = (ImmSetCandidateWindowFn)old_value;
                        g_plugin.ime_candidate_hook = 1;
                    }
                } else if (!g_plugin.ime_composition_hook &&
                           text_equal(name, "ImmSetCompositionWindow")) {
                    void *old_value = 0;
                    if (patch_iat_slot((void **)&first_thunk[index],
                                       (void *)hook_set_composition, &old_value)) {
                        g_orig_set_composition = (ImmSetCompositionWindowFn)old_value;
                        g_plugin.ime_composition_hook = 1;
                    }
                }
            }
        }
        ++descriptor;
    }

    g_plugin.ime_position_ok = g_plugin.ime_candidate_hook && g_plugin.ime_composition_hook;
    start_follow_timer();
}

static int text_equal_n_ci(const char *text, DWORD length, const char *word)
{
    DWORD index = 0;

    while (index < length && word[index] != 0) {
        unsigned char a = (unsigned char)text[index];
        unsigned char b = (unsigned char)word[index];
        if (a >= 'A' && a <= 'Z') a = (unsigned char)(a + ('a' - 'A'));
        if (b >= 'A' && b <= 'Z') b = (unsigned char)(b + ('a' - 'A'));
        if (a != b) return 0;
        ++index;
    }
    return index == length && word[index] == 0;
}

static const char g_default_config_text[] =
    "\xEF\xBB\xBF"
    "[ime]\r\n"
    "; 候选框跟随鼠标：yes=启用，no=关闭（默认 yes）\r\n"
    "follow_mouse=yes\r\n";

static void parse_follow_mouse(const char *data, DWORD size, int *value_out)
{
    DWORD index = 0;

    if (size >= 3 &&
        (unsigned char)data[0] == 0xEF &&
        (unsigned char)data[1] == 0xBB &&
        (unsigned char)data[2] == 0xBF) {
        index = 3;
    }
    while (index < size) {
        DWORD line_start = index;
        DWORD line_end;
        DWORD pos;

        while (index < size && data[index] != '\n') ++index;
        line_end = index;
        if (index < size) ++index;
        if (line_end > line_start && data[line_end - 1] == '\r') --line_end;

        pos = line_start;
        while (pos < line_end && (data[pos] == ' ' || data[pos] == '\t')) ++pos;
        if (pos >= line_end || data[pos] == ';' || data[pos] == '#' || data[pos] == '[') continue;

        {
            DWORD key_start = pos;
            DWORD key_end;
            DWORD value_start;
            DWORD value_end;

            while (pos < line_end && data[pos] != '=' &&
                   data[pos] != ' ' && data[pos] != '\t') ++pos;
            key_end = pos;
            while (pos < line_end && (data[pos] == ' ' || data[pos] == '\t')) ++pos;
            if (pos >= line_end || data[pos] != '=') continue;
            ++pos;
            while (pos < line_end && (data[pos] == ' ' || data[pos] == '\t')) ++pos;
            value_start = pos;
            while (pos < line_end && data[pos] != ' ' && data[pos] != '\t' &&
                   data[pos] != ';' && data[pos] != '#') ++pos;
            value_end = pos;

            if (key_end - key_start != 12 ||
                !text_equal_n_ci(data + key_start, 12, "follow_mouse")) continue;
            if (text_equal_n_ci(data + value_start, value_end - value_start, "yes")) {
                *value_out = 1;
            } else if (text_equal_n_ci(data + value_start, value_end - value_start, "no")) {
                *value_out = 0;
            }
        }
    }
}

static int write_default_config(void)
{
    HANDLE file;
    DWORD total = (DWORD)(sizeof(g_default_config_text) - 1);
    DWORD written = 0;
    int ok = 0;

    file = CreateFileW(g_plugin.config_path, GENERIC_WRITE,
                       FILE_SHARE_READ | FILE_SHARE_WRITE, 0, CREATE_ALWAYS,
                       FILE_ATTRIBUTE_NORMAL, 0);
    if (file == (HANDLE)(long long)-1) return 0;
    if (WriteFile(file, g_default_config_text, total, &written, 0) && written == total) ok = 1;
    CloseHandle(file);
    return ok;
}

static void load_follow_mouse_config(void)
{
    DWORD read_count = 0;
    HANDLE file;

    g_plugin.config_state = CONFIG_STATE_DEFAULT;
    g_plugin.follow_mouse = 1; /* 配置文件缺失、读取失败或未写该键时默认启用 */

    file = CreateFileW(g_plugin.config_path, GENERIC_READ_VALUE,
                       FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING,
                       FILE_ATTRIBUTE_NORMAL, 0);
    if (file == (HANDLE)(long long)-1) {
        if (GetLastError() == 2 && write_default_config()) {
            g_plugin.config_state = CONFIG_STATE_CREATED;
        }
        return;
    }
    if (ReadFile(file, g_config_buffer, 4096, &read_count, 0)) {
        g_plugin.config_state = CONFIG_STATE_LOADED;
        g_config_buffer[read_count] = 0;
        parse_follow_mouse(g_config_buffer, read_count, &g_plugin.follow_mouse);
    }
    CloseHandle(file);
}

static int build_data_paths(HINSTANCE module)
{
    DWORD path_length = GetModuleFileNameW(module, g_plugin.dll_path, 520);
    DWORD directory_length;
    WideBuilder directory;
    WideBuilder log_path;
    WideBuilder config_path;

    if (path_length == 0 || path_length >= 520) return 0;
    g_plugin.dll_path[path_length] = 0;

    directory_length = path_length;
    while (directory_length != 0 &&
           g_plugin.dll_path[directory_length - 1] != L'\\' &&
           g_plugin.dll_path[directory_length - 1] != L'/') {
        --directory_length;
    }
    if (directory_length == 0) return 0;

    builder_init(&directory, g_plugin.log_directory, 600);
    builder_append_n(&directory, g_plugin.dll_path, directory_length);
    builder_append(&directory, LOG_DIRECTORY_NAME);
    if (directory.overflow) return 0;

    builder_init(&log_path, g_plugin.log_path, 640);
    builder_append(&log_path, g_plugin.log_directory);
    builder_append(&log_path, L"\\");
    builder_append(&log_path, LOG_FILE_NAME);

    builder_init(&config_path, g_plugin.config_path, 640);
    builder_append(&config_path, g_plugin.log_directory);
    builder_append(&config_path, L"\\");
    builder_append(&config_path, CONFIG_FILE_NAME);
    return !log_path.overflow && !config_path.overflow;
}

static void format_log(void)
{
    WideBuilder log;

    builder_init(&log, g_log_text, LOG_TEXT_CAPACITY);
    builder_append_time(&log);
    builder_append(&log, L"输入法修复 hoi4_ime_ui.dll 已加载\r\n");
    builder_append(&log, L"loaded=1\r\npid=");
    builder_append_number(&log, g_plugin.process_id);
    builder_append(&log, L"\r\ndll=");
    builder_append(&log, g_plugin.dll_path[0] ? g_plugin.dll_path : L"(未知)");
    builder_append(&log, L"\r\nlog=");
    builder_append(&log, g_plugin.log_path[0] ? g_plugin.log_path : L"(未知)");
    builder_append(&log, L"\r\nconfig=");
    builder_append(&log, g_plugin.config_path[0] ? g_plugin.config_path : L"(未知)");
    builder_append(&log, L"\r\nconfig_state=");
    if (g_plugin.config_state == CONFIG_STATE_LOADED) {
        builder_append(&log, L"loaded");
    } else if (g_plugin.config_state == CONFIG_STATE_CREATED) {
        builder_append(&log, L"created");
    } else {
        builder_append(&log, L"default");
    }
    builder_append(&log, L"\r\nfollow_mouse=");
    builder_append(&log, g_plugin.follow_mouse ? L"yes" : L"no");
    builder_append(&log, L"\r\nvariable=");
    builder_append(&log, ENV_NAME);
    builder_append(&log, L"\r\nbefore=");
    builder_append(&log, g_plugin.value_before[0] ? g_plugin.value_before : L"(未设置)");
    builder_append(&log, L"\r\nset=");
    builder_append(&log, g_plugin.set_ok ? L"OK" : L"FAIL");
    if (!g_plugin.set_ok) {
        builder_append(&log, L" error=");
        builder_append_number(&log, g_plugin.set_error);
    }
    builder_append(&log, L"\r\nafter=");
    builder_append(&log, g_plugin.value_after[0] ? g_plugin.value_after : L"(未设置)");
    builder_append(&log, L"\r\nverify=");
    builder_append(&log, g_plugin.verify_ok ? L"OK" : L"FAIL");
    builder_append(&log, L"\r\nime_position=");
    if (!g_plugin.follow_mouse) {
        builder_append(&log, L"DISABLED candidate=0 composition=0");
    } else {
        builder_append(&log, g_plugin.ime_position_ok ? L"OK" : L"FAIL");
        builder_append(&log, L" candidate=");
        builder_append_number(&log, (DWORD)g_plugin.ime_candidate_hook);
        builder_append(&log, L" composition=");
        builder_append_number(&log, (DWORD)g_plugin.ime_composition_hook);
        if (!g_plugin.ime_position_ok && g_plugin.ime_error != 0) {
            builder_append(&log, L" error=");
            builder_append_number(&log, g_plugin.ime_error);
        }
    }
    builder_append(&log, L"\r\nstatus=");
    builder_append(&log, g_plugin.set_ok && g_plugin.verify_ok ? L"OK\r\n" : L"FAIL\r\n");
}

static int write_exact(HANDLE file, const void *data, DWORD size, DWORD stage)
{
    DWORD written = 0;

    if (WriteFile(file, data, size, &written, 0) && written == size) return 1;
    g_plugin.log_stage = stage;
    g_plugin.log_error = GetLastError();
    return 0;
}

static int write_self_check_log(void)
{
    static const unsigned char utf8_bom[3] = { 0xEF, 0xBB, 0xBF };
    int byte_count;
    HANDLE file;

    format_log();
    byte_count = WideCharToMultiByte(CP_UTF8, 0, g_log_text, -1,
                                     g_log_utf8, LOG_UTF8_CAPACITY, 0, 0);
    if (byte_count <= 1) {
        g_plugin.log_stage = LOG_STAGE_CONVERT;
        g_plugin.log_error = GetLastError();
        return 0;
    }

    file = CreateFileW(g_plugin.log_path, GENERIC_WRITE,
                       FILE_SHARE_READ | FILE_SHARE_WRITE, 0, CREATE_ALWAYS,
                       FILE_ATTRIBUTE_NORMAL, 0);
    if (file == (HANDLE)(long long)-1) {
        g_plugin.log_stage = LOG_STAGE_OPEN;
        g_plugin.log_error = GetLastError();
        return 0;
    }

    if (!write_exact(file, utf8_bom, 3, LOG_STAGE_BOM) ||
        !write_exact(file, g_log_utf8, (DWORD)(byte_count - 1), LOG_STAGE_BODY)) {
        CloseHandle(file);
        return 0;
    }
    CloseHandle(file);
    return 1;
}

static void initialize_plugin(HINSTANCE module)
{
    g_plugin.loaded = 1;
    g_plugin.process_id = GetCurrentProcessId();
    read_environment(g_plugin.value_before, ENV_VALUE_CAPACITY);

    g_plugin.set_ok = SetEnvironmentVariableW(ENV_NAME, L"1") != 0;
    if (!g_plugin.set_ok) g_plugin.set_error = GetLastError();

    read_environment(g_plugin.value_after, ENV_VALUE_CAPACITY);
    g_plugin.verify_ok = value_is_enabled(g_plugin.value_after);

    if (!build_data_paths(module)) {
        g_plugin.log_stage = LOG_STAGE_PATH;
        g_plugin.log_error = GetLastError();
        g_plugin.follow_mouse = 1;
        install_ime_position_hooks();
        return;
    }
    CreateDirectoryW(g_plugin.log_directory, 0);
    load_follow_mouse_config();
    if (g_plugin.follow_mouse) install_ime_position_hooks();
    g_plugin.log_ok = write_self_check_log();
}

static int write_status(const WCHAR *message, char *output, int capacity, int status)
{
    if (WideCharToMultiByte(CP_UTF8, 0, message, -1, output, capacity, 0, 0) <= 0) {
        output[0] = 0;
        return 2;
    }
    return status;
}

__declspec(dllexport) int __cdecl Hoi4Plugin_GetStatus(char *output, int capacity)
{
    WCHAR current_value[ENV_VALUE_CAPACITY];
    WCHAR warning[320];
    WideBuilder message;

    if (output == 0 || capacity <= 0) return 2;
    if (!g_plugin.loaded) return write_status(L"输入法修复尚未初始化", output, capacity, 2);
    if (!g_plugin.set_ok) return write_status(L"输入法修复已加载，但设置 SDL_IME_SHOW_UI 失败", output, capacity, 1);

    read_environment(current_value, ENV_VALUE_CAPACITY);
    if (!g_plugin.verify_ok || !value_is_enabled(current_value)) {
        return write_status(L"输入法修复已加载，但 SDL_IME_SHOW_UI 未应用到钢4进程", output, capacity, 1);
    }

    if (!g_plugin.follow_mouse) {
        if (g_plugin.log_ok) {
            return write_status(L"输入法修复已加载，SDL_IME_SHOW_UI=1 已应用到当前钢4进程，候选框跟随鼠标已关闭（config.ini follow_mouse=no）",
                                output, capacity, 0);
        }
    } else {
        if (g_plugin.log_ok && g_plugin.ime_position_ok) {
            return write_status(L"输入法修复已加载，SDL_IME_SHOW_UI=1 已应用到当前钢4进程，候选框跟随鼠标已启用",
                                output, capacity, 0);
        }

        if (!g_plugin.ime_position_ok) {
            builder_init(&message, warning, 320);
            builder_append(&message, L"输入法修复已加载，SDL_IME_SHOW_UI=1 已生效，但候选框跟随鼠标初始化失败(candidate=");
            builder_append_number(&message, (DWORD)g_plugin.ime_candidate_hook);
            builder_append(&message, L",composition=");
            builder_append_number(&message, (DWORD)g_plugin.ime_composition_hook);
            builder_append(&message, L",err=");
            builder_append_number(&message, g_plugin.ime_error);
            builder_append(&message, L")");
            return write_status(warning, output, capacity, 1);
        }
    }

    builder_init(&message, warning, 320);
    builder_append(&message, L"输入法修复已加载，SDL_IME_SHOW_UI=1 已生效，但自检日志写入失败(stage=");
    builder_append_number(&message, g_plugin.log_stage);
    builder_append(&message, L",err=");
    builder_append_number(&message, g_plugin.log_error);
    builder_append(&message, L")");
    return write_status(warning, output, capacity, 1);
}

BOOL DllMain(HINSTANCE module, DWORD reason, LPVOID reserved)
{
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        initialize_plugin(module);
    }
    return 1;
}

BOOL DllMainCRTStartup(HINSTANCE module, DWORD reason, LPVOID reserved)
{
    return DllMain(module, reason, reserved);
}
