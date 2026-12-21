/*
 * hoi4_ime_ui.dll - Enables SDL_IME_SHOW_UI=1 in Hearts of Iron IV.
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 COOOER
 *
 * Loaded by the version.dll proxy from the game's plugins directory.
 * Sets SDL_IME_SHOW_UI=1 in this process and verifies the result.
 * Writes a self-check log and exports Hoi4Plugin_GetStatus for status tools.
 * Does not change persistent user or system environment variables or
 * affect other processes.
 * This DLL has no CRT dependency and imports only KERNEL32.dll.
 */
typedef unsigned long DWORD;
typedef unsigned short WORD;
typedef unsigned short WCHAR;
typedef int BOOL;
typedef void *HINSTANCE;
typedef void *LPVOID;
typedef void *HANDLE;

typedef struct {
    WORD wYear, wMonth, wDayOfWeek, wDay;
    WORD wHour, wMinute, wSecond, wMilliseconds;
} SYSTEMTIME;

__declspec(dllimport) BOOL DisableThreadLibraryCalls(HINSTANCE);
__declspec(dllimport) BOOL SetEnvironmentVariableW(const WCHAR *, const WCHAR *);
__declspec(dllimport) DWORD GetEnvironmentVariableW(const WCHAR *, WCHAR *, DWORD);
__declspec(dllimport) DWORD GetModuleFileNameW(HINSTANCE, WCHAR *, DWORD);
__declspec(dllimport) DWORD GetCurrentProcessId(void);
__declspec(dllimport) void GetLocalTime(SYSTEMTIME *);
__declspec(dllimport) BOOL CreateDirectoryW(const WCHAR *, LPVOID);
__declspec(dllimport) HANDLE CreateFileW(const WCHAR *, DWORD, DWORD, LPVOID, DWORD, DWORD, HANDLE);
__declspec(dllimport) BOOL WriteFile(HANDLE, const void *, DWORD, DWORD *, LPVOID);
__declspec(dllimport) BOOL CloseHandle(HANDLE);
__declspec(dllimport) int WideCharToMultiByte(unsigned int, DWORD, const WCHAR *, int, char *, int, const char *, BOOL *);
__declspec(dllimport) DWORD GetLastError(void);

#define CP_UTF8 65001u
#define GENERIC_WRITE 0x40000000u
#define FILE_SHARE_READ 0x00000001u
#define FILE_SHARE_WRITE 0x00000002u
#define CREATE_ALWAYS 2u
#define FILE_ATTRIBUTE_NORMAL 0x80u

#define ENV_NAME L"SDL_IME_SHOW_UI"
#define LOG_DIR_NAME L"hoi4_ime_ui_log"
#define LOG_FILE_NAME L"hoi4_ime_ui.log"

static int g_loaded = 0;
static int g_set_ok = 0;
static int g_verify_ok = 0;
static int g_log_ok = 0;
static DWORD g_set_err = 0;
static int g_log_stage = 0;
static DWORD g_log_err = 0;
static DWORD g_pid = 0;
static WCHAR g_dll_path[520];
static WCHAR g_log_dir[600];
static WCHAR g_log_path[640];
static WCHAR g_before[32];
static WCHAR g_after[32];

#if defined(_MSC_VER)
#pragma function(memcpy)
#define USED
#else
#define USED __attribute__((used))
#endif
/* CRT-free memory copy; GCC and Clang builds use -fno-builtin. */
USED void *memcpy(void *dst, const void *src, unsigned long long n)
{
    unsigned char *d = (unsigned char *)dst;
    const unsigned char *s = (const unsigned char *)src;
    while (n--) *d++ = *s++;
    return dst;
}

/* Minimal wide-string builder without CRT dependencies. */
typedef struct {
    WCHAR buf[2048];
    DWORD len;
} WBuf;

static void w_init(WBuf *b)
{
    b->len = 0;
    b->buf[0] = 0;
}

static void w_cat(WBuf *b, const WCHAR *s)
{
    while (*s && b->len + 1 < 2048) b->buf[b->len++] = *s++;
    b->buf[b->len] = 0;
}

static void w_cat_uint(WBuf *b, DWORD v)
{
    WCHAR tmp[16];
    int n = 0;
    if (v == 0) {
        tmp[n++] = L'0';
    } else {
        while (v > 0 && n < 15) {
            tmp[n++] = (WCHAR)(L'0' + (v % 10));
            v /= 10;
        }
    }
    while (n > 0) {
        WCHAR ch = tmp[--n];
        if (b->len + 1 < 2048) b->buf[b->len++] = ch;
    }
    b->buf[b->len] = 0;
}

static void w_cat_2(WBuf *b, WORD v)
{
    WCHAR ch = (WCHAR)(L'0' + ((v / 10) % 10));
    if (b->len + 1 < 2048) b->buf[b->len++] = ch;
    ch = (WCHAR)(L'0' + (v % 10));
    if (b->len + 1 < 2048) b->buf[b->len++] = ch;
    b->buf[b->len] = 0;
}

static void w_cat_time(WBuf *b)
{
    SYSTEMTIME st;
    GetLocalTime(&st);
    w_cat(b, L"[");
    w_cat_uint(b, st.wYear); w_cat(b, L"-"); w_cat_2(b, st.wMonth); w_cat(b, L"-"); w_cat_2(b, st.wDay);
    w_cat(b, L" "); w_cat_2(b, st.wHour); w_cat(b, L":"); w_cat_2(b, st.wMinute); w_cat(b, L":"); w_cat_2(b, st.wSecond);
    w_cat(b, L"] ");
}

static DWORD w_len(const WCHAR *s)
{
    DWORD n = 0;
    while (s[n]) n++;
    return n;
}

static WBuf g_w;
static WBuf g_status_w;
static char g_utf8[8192];
static int write_self_log(void)
{
    WBuf *w = &g_w;
    char *utf8 = g_utf8;
    int n;
    static const unsigned char bom[3] = { 0xEF, 0xBB, 0xBF };
    HANDLE h;

    w_init(w);
    w_cat_time(w);
    w_cat(w, L"输入法修复 hoi4_ime_ui.dll 已加载\r\n");
    w_cat(w, L"loaded=1\r\n");
    w_cat(w, L"pid="); w_cat_uint(w, g_pid); w_cat(w, L"\r\n");
    w_cat(w, L"dll="); w_cat(w, g_dll_path[0] ? g_dll_path : L"(unknown)"); w_cat(w, L"\r\n");
    w_cat(w, L"log="); w_cat(w, g_log_path[0] ? g_log_path : L"(unknown)"); w_cat(w, L"\r\n");
    w_cat(w, L"variable="); w_cat(w, ENV_NAME); w_cat(w, L"\r\n");
    w_cat(w, L"before=");
    if (g_before[0]) w_cat(w, g_before); else w_cat(w, L"(未设置)");
    w_cat(w, L"\r\n");
    w_cat(w, L"set=");
    if (g_set_ok) {
        w_cat(w, L"OK\r\n");
    } else {
        w_cat(w, L"FAIL error="); w_cat_uint(w, g_set_err); w_cat(w, L"\r\n");
    }
    w_cat(w, L"after=");
    if (g_after[0]) w_cat(w, g_after); else w_cat(w, L"(未设置)");
    w_cat(w, L"\r\n");
    w_cat(w, L"verify=");
    w_cat(w, g_verify_ok ? L"OK\r\n" : L"FAIL\r\n");
    w_cat(w, L"status=");
    w_cat(w, (g_loaded && g_set_ok && g_verify_ok) ? L"OK\r\n" : L"FAIL\r\n");

    n = WideCharToMultiByte(CP_UTF8, 0, w->buf, -1, utf8, (int)sizeof(g_utf8), 0, 0);
    if (n <= 1) { g_log_stage = 1; g_log_err = GetLastError(); return 0; }

    h = CreateFileW(g_log_path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                    0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (h == (HANDLE)(long long)-1) { g_log_stage = 2; g_log_err = GetLastError(); return 0; }

    {
        DWORD written = 0;
        BOOL ok = WriteFile(h, bom, 3, &written, 0) && written == 3;
        if (!ok) { g_log_stage = 3; g_log_err = GetLastError(); CloseHandle(h); return 0; }
        written = 0;
        ok = WriteFile(h, utf8, (DWORD)(n - 1), &written, 0) && written == (DWORD)(n - 1);
        if (!ok) { g_log_stage = 4; g_log_err = GetLastError(); CloseHandle(h); return 0; }
        CloseHandle(h);
        return 1;
    }
}

static void init_check(HINSTANCE hinst)
{
    DWORD n, len, keep, i;
    BOOL set_ok;
    DWORD after_len;

    g_loaded = 1;
    g_pid = GetCurrentProcessId();

    n = GetModuleFileNameW(hinst, g_dll_path, 520);
    if (n == 0 || n >= 520) g_dll_path[0] = 0;
    else g_dll_path[n] = 0;

    /* Record the previous value. */
    g_before[0] = 0;
    n = GetEnvironmentVariableW(ENV_NAME, g_before, 32);
    if (n == 0 || n >= 32) g_before[0] = 0;
    else g_before[n] = 0;

    /* Set the variable for this process only. */
    set_ok = SetEnvironmentVariableW(ENV_NAME, L"1");
    g_set_ok = set_ok ? 1 : 0;
    if (!set_ok) g_set_err = GetLastError();

    /* Read it back to verify the value in the current HOI4 process. */
    g_after[0] = 0;
    after_len = GetEnvironmentVariableW(ENV_NAME, g_after, 32);
    if (after_len == 0 || after_len >= 32) {
        g_after[0] = 0;
        g_verify_ok = 0;
    } else {
        g_after[after_len] = 0;
        g_verify_ok = (after_len == 1 && g_after[0] == L'1') ? 1 : 0;
    }

    /* Log path: <DLL directory>\hoi4_ime_ui_log\hoi4_ime_ui.log. */
    g_log_dir[0] = 0;
    g_log_path[0] = 0;
    if (g_dll_path[0]) {
        len = w_len(g_dll_path);
        keep = len;
        while (keep > 0 && g_dll_path[keep - 1] != L'\\' && g_dll_path[keep - 1] != L'/') keep--;
        if (keep > 0) {
            DWORD pos = 0;
            for (i = 0; i < keep && pos + 1 < 600; i++) g_log_dir[pos++] = g_dll_path[i];
            {
                const WCHAR *suffix = LOG_DIR_NAME;
                while (*suffix && pos + 1 < 600) g_log_dir[pos++] = *suffix++;
            }
            g_log_dir[pos] = 0;
            CreateDirectoryW(g_log_dir, 0);

            pos = 0;
            for (i = 0; g_log_dir[i] && pos + 1 < 640; i++) g_log_path[pos++] = g_log_dir[i];
            if (pos + 1 < 640) g_log_path[pos++] = L'\\';
            {
                const WCHAR *suffix = LOG_FILE_NAME;
                while (*suffix && pos + 1 < 640) g_log_path[pos++] = *suffix++;
            }
            g_log_path[pos] = 0;
        }
    }

    if (g_log_path[0]) g_log_ok = write_self_log();
    else g_log_ok = 0;
}

BOOL DllMain(HINSTANCE hinst, DWORD reason, LPVOID reserved)
{
    (void)reserved;
    if (reason == 1 /* DLL_PROCESS_ATTACH */) {
        DisableThreadLibraryCalls(hinst);
        init_check(hinst);
    }
    return 1;
}

/* Returns 0 for success, 1 for a warning, and 2 for invalid state or arguments. */
__declspec(dllexport) int __cdecl Hoi4Plugin_GetStatus(char *buf, int cap)
{
    WCHAR after[32];
    DWORD n;
    int live_ok;
    const WCHAR *msg;
    int rc;

    if (!buf || cap <= 0) return 2;

    after[0] = 0;
    n = GetEnvironmentVariableW(ENV_NAME, after, 32);
    if (n > 0 && n < 32) after[n] = 0;
    else after[0] = 0;
    live_ok = (n == 1 && after[0] == L'1') ? 1 : 0;

    if (!g_loaded) {
        msg = L"IME fix is not initialized";
        rc = 2;
    } else if (!g_set_ok) {
        msg = L"IME fix loaded, but setting SDL_IME_SHOW_UI failed";
        rc = 1;
    } else if (!live_ok || !g_verify_ok) {
        msg = L"IME fix loaded, but SDL_IME_SHOW_UI is not set for HOI4";
        rc = 1;
    } else if (!g_log_ok) {
        WBuf *mb = &g_status_w;
        w_init(mb);
        w_cat(mb, L"IME fix loaded and SDL_IME_SHOW_UI=1 is set, but the self-check log failed (stage=");
        w_cat_uint(mb, (DWORD)g_log_stage);
        w_cat(mb, L",err=");
        w_cat_uint(mb, g_log_err);
        w_cat(mb, L")");
        msg = mb->buf;
        rc = 1;
    } else {
        msg = L"IME fix loaded; SDL_IME_SHOW_UI=1 is set for this HOI4 process";
        rc = 0;
    }

    if (WideCharToMultiByte(CP_UTF8, 0, msg, -1, buf, cap, 0, 0) <= 0) {
        buf[0] = 0;
    }
    buf[cap - 1] = 0;
    return rc;
}

/* Minimal entry point without a CRT; the linker sets AddressOfEntryPoint to it. */
BOOL DllMainCRTStartup(HINSTANCE hinst, DWORD reason, LPVOID reserved)
{
    return DllMain(hinst, reason, reserved);
}