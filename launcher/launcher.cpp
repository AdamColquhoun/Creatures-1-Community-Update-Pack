// The local install already contains the world, images and genetics.
// Start the game in its normal OLE server mode without consulting removable media.
#include <windows.h>

extern "C" void WINAPI WinMainCRTStartup(void)
{
    char exe[MAX_PATH];
    char command[] = "Creatures.exe /Embedding";
    STARTUPINFOA start;
    PROCESS_INFORMATION game;
    DWORD code = 0;
    char *name = exe;
    HANDLE instance;
    DWORD length = GetModuleFileNameA(NULL, exe, MAX_PATH);
    if (!length || length >= MAX_PATH)
        goto failed;
    for (char *p = exe; *p; p = CharNextA(p))
        if (*p == '\\')
            name = p + 1;
    if (name == exe || name - exe + sizeof("Creatures.exe") > MAX_PATH)
        goto failed;
    *name = 0;
    if (!SetCurrentDirectoryA(exe))
        goto failed;
    lstrcpyA(name, "Creatures.exe");

    // A second instance could overwrite the first one's world on exit.
    instance = CreateMutexA(NULL, FALSE, "Creatures1CommunityLauncher");
    if (!instance)
        goto failed;
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        MessageBoxA(NULL, "Creatures is already running.", "Creatures", MB_ICONINFORMATION);
        ExitProcess(0);
    }
    ZeroMemory(&start, sizeof(start));
    start.cb = sizeof(start);
    if (!CreateProcessA(exe, command, NULL, NULL, FALSE, 0, NULL, NULL, &start, &game))
        goto failed;
    CloseHandle(game.hThread);
    WaitForSingleObject(game.hProcess, INFINITE);
    GetExitCodeProcess(game.hProcess, &code);
    CloseHandle(game.hProcess);
    CloseHandle(instance);
    ExitProcess(code);

failed:
    MessageBoxA(NULL, "Unable to start Creatures.exe. Check the game installation.",
                "Creatures", MB_ICONERROR);
    ExitProcess(1);
}
