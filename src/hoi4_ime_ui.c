/*
 * hoi4_ime_ui.dll - 为《钢铁雄心4》进程设置 SDL_IME_SHOW_UI=1
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 海藻怡
 *
 * 由 version.dll 代理加载器自动载入（放在 <游戏目录>\plugins\ 下）。
 * 只做一件事：在本进程环境块中设置 SDL_IME_SHOW_UI=1，
 * 让游戏内置的 SDL2 显示系统输入法候选窗。
 * 不修改磁盘上的用户/系统环境变量，不影响其他程序。
 */
typedef unsigned long DWORD;
typedef int BOOL;
typedef void *HINSTANCE;
typedef void *LPVOID;

__declspec(dllimport) BOOL DisableThreadLibraryCalls(HINSTANCE);
__declspec(dllimport) BOOL SetEnvironmentVariableW(const unsigned short *, const unsigned short *);

BOOL DllMain(HINSTANCE hinst, DWORD reason, LPVOID reserved)
{
    (void)reserved;
    if (reason == 1 /* DLL_PROCESS_ATTACH */) {
        DisableThreadLibraryCalls(hinst);
        /* 进程级环境变量：只影响当前 hoi4.exe 进程。 */
        SetEnvironmentVariableW(L"SDL_IME_SHOW_UI", L"1");
    }
    return 1;
}

/* 无 CRT 的最小 DLL 入口，由链接器指定为 AddressOfEntryPoint。 */
BOOL DllMainCRTStartup(HINSTANCE hinst, DWORD reason, LPVOID reserved)
{
    return DllMain(hinst, reason, reserved);
}
