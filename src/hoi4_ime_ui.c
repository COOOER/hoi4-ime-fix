/*
 * hoi4_ime_ui.dll - Enables SDL_IME_SHOW_UI=1 in Hearts of Iron IV.
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 COOOER（海藻怡）
 *
 * Loaded by the version.dll proxy from the game's plugins directory.
 * Sets and verifies the process-local SDL hint, writes a startup log,
 * and exports Hoi4Plugin_GetStatus for plugin status tools.
 * No CRT dependency; imports only KERNEL32.dll.
 */

typedef unsigned long DWORD;
typedef unsigned short WORD;
typedef unsigned short WCHAR;
typedef int BOOL;
typedef void *HANDLE;
typedef void *HINSTANCE;
typedef void *LPVOID;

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
    DWORD set_error;
    DWORD log_stage;
    DWORD log_error;
    DWORD process_id;
    WCHAR dll_path[520];
    WCHAR log_directory[600];
    WCHAR log_path[640];
    WCHAR value_before[32];
    WCHAR value_after[32];
} PluginState;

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
    FILE_ATTRIBUTE_NORMAL = 0x80,
    LOG_STAGE_PATH = 1,
    LOG_STAGE_CONVERT = 2,
    LOG_STAGE_OPEN = 3,
    LOG_STAGE_BOM = 4,
    LOG_STAGE_BODY = 5
};

#define ENV_NAME L"SDL_IME_SHOW_UI"
#define LOG_DIRECTORY_NAME L"hoi4_ime_ui_log"
#define LOG_FILE_NAME L"hoi4_ime_ui.log"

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

static int build_log_paths(HINSTANCE module)
{
    DWORD path_length = GetModuleFileNameW(module, g_plugin.dll_path, 520);
    DWORD directory_length;
    WideBuilder directory;
    WideBuilder log_path;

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
    return !log_path.overflow;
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

    if (!build_log_paths(module)) {
        g_plugin.log_stage = LOG_STAGE_PATH;
        g_plugin.log_error = GetLastError();
        return;
    }
    CreateDirectoryW(g_plugin.log_directory, 0);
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
    WCHAR warning[192];
    WideBuilder message;

    if (output == 0 || capacity <= 0) return 2;
    if (!g_plugin.loaded) return write_status(L"输入法修复尚未初始化", output, capacity, 2);
    if (!g_plugin.set_ok) return write_status(L"输入法修复已加载，但设置 SDL_IME_SHOW_UI 失败", output, capacity, 1);

    read_environment(current_value, ENV_VALUE_CAPACITY);
    if (!g_plugin.verify_ok || !value_is_enabled(current_value)) {
        return write_status(L"输入法修复已加载，但 SDL_IME_SHOW_UI 未应用到钢4进程", output, capacity, 1);
    }
    if (g_plugin.log_ok) {
        return write_status(L"输入法修复已加载，SDL_IME_SHOW_UI=1 已应用到当前钢4进程",
                            output, capacity, 0);
    }

    builder_init(&message, warning, 192);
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
