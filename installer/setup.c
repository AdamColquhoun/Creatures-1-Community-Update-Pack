/* Creatures 1 Community Update Pack — Native Win95 / Win98 / NT4 / Win2000 Self-Extracting Installer
 *
 * Strictly zero-CRT (-nostdlib): imports ONLY Windows 95 RTM system DLL functions
 * (KERNEL32, USER32, GDI32, ADVAPI32, SHELL32, COMCTL32) — no MSVCRT.DLL, no Win98/NT-only APIs.
 *
 * Supports:
 *   - Interactive Win95/98/NT4/2000 GUI with registry auto-detection, Browse dialog, component
 *     checkboxes, live progress bar, automatic backups, registry repair, and CRC32 verification.
 *   - Unattended silent CLI mode:
 *       Creatures1_Community_Update_Pack_Setup.exe /S /D=C:\Program Files\Creatures
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>
#include <shellapi.h>
#include <stdint.h>

#include "pack_format.h"
#include "inflate.h"

void* memcpy(void* dst, const void* src, size_t n) {
    uint8_t* d = (uint8_t*)dst;
    const uint8_t* s = (const uint8_t*)src;
    while (n--) *d++ = *s++;
    return dst;
}
void* memset(void* dst, int v, size_t n) {
    uint8_t* d = (uint8_t*)dst;
    while (n--) *d++ = (uint8_t)v;
    return dst;
}
int memcmp(const void* a, const void* b, size_t n) {
    const uint8_t* x = (const uint8_t*)a;
    const uint8_t* y = (const uint8_t*)b;
    while (n--) {
        if (*x != *y) return (int)*x - (int)*y;
        x++; y++;
    }
    return 0;
}

/* Control IDs */
#define IDC_PATH_EDIT     101
#define IDC_BROWSE_BTN    102
#define IDC_DETECT_LBL    103
#define IDC_COMP_BASE     110  /* 110..115 */
#define IDC_CHANGELOG_CHK 120
#define IDC_PROGRESS      121
#define IDC_STATUS_LBL    122
#define IDC_INSTALL_BTN   130
#define IDC_CLOSE_BTN     131
#define IDI_SETUP_ICON    1

static const char* kCompLabels[C1COMP_COUNT] = {
    "Rebuilt & Fixed Executables (Launcher + Creatures + 9 Applet Kits)",
    "Official Updates (Repaired Eden.sfc, allchemicals.str, Submarine SWS, UI)",
    "Life Kit #1 Deluxe (Forest & Ron Norns, Foxy & Vixy, Objects & Help)",
    "Official Object Packs 1 & 2 (11 Repaired COBs, RCBs, Sprites & Sounds)",
    "Official Christmas Packs '96 & '97 + Santa Norns '96 & '97",
    "Official Breeds (Purple Mountain Norns + Six Pack Norns, Melvin fixed)"
};

/* Exact ToolN registry entries read directly from the 9 C1 kit EXEs */
static const struct {
    const char* name;
    const char* value;
} kToolEntries[] = {
    { "Tool0", "Hatchery.OLE|The Hatchery|Hatch a new norn|0" },
    { "Tool2", "Owner.OLE|Owner's kit|Norn details|2" },
    { "Tool3", "Health.OLE|Health Kit|Initial monitoring|3" },
    { "Tool4", "Science.OLE|Science Kit|Advanced monitoring|4" },
    { "Tool5", "Sex.OLE|Breeder's Kit|Pregnancy monitoring|5" },
    { "Tool6", "Overview.OLE|Observation Kit|Monitor all creatures|6" },
    { "Tool7", "ObjectInjector.OLE|Object Injector|Add new objects|7" },
    { "Tool8", "Score.OLE|Performance Kit|Scoring data|8" },
    { "Tool9", "Funeral.OLE|Creature Graveyard|Pay your respects|9" },
    { NULL, NULL }
};

/* Exact OLE Automation ProgID / CLSID / LocalServer32 entries (matching MFC 4.0 UpdateRegistryAll) */
static const struct {
    const char* progid;
    const char* clsid;
    const char* exe;
} kOleEntries[] = {
    { "SFC.OLE",            "{77C733E1-6797-11CF-BBF2-0020AF71E433}", "Creatures.exe" },
    { "Hatchery.OLE",       "{F10D5CA1-A8B7-11CF-BBF2-0020AF71E433}", "Hatchery.exe" },
    { "Owner.OLE",          "{4388EF01-A35C-11CF-BBF2-0020AF71E433}", "Owner's Kit.exe" },
    { "Health.OLE",         "{7CCFFEC1-A43D-11CF-BBF2-0020AF71E433}", "Health Kit.exe" },
    { "Science.OLE",        "{D7885C00-9F7D-11CF-BBF2-0020AF71E433}", "Science Kit.exe" },
    { "Sex.OLE",            "{B4A467E1-AF33-11CF-BBF2-0020AF71E433}", "Breeder's Kit.exe" },
    { "Overview.OLE",       "{82720CE1-C6E4-11D0-A8BB-00A0C9008A48}", "Observation.exe" },
    { "ObjectInjector.OLE", "{B07C9809-2CE6-11D0-AB39-0020AF71E433}", "Injector.exe" },
    { "Score.OLE",          "{3DC4BDA1-B95B-11CF-BBF2-0020AF71E433}", "Score Kit.exe" },
    { "Funeral.OLE",        "{D3BCF121-A4D8-11CF-BBF2-0020AF71E433}", "Funeral Kit.exe" },
    { NULL, NULL, NULL }
};

static const char* kEnsureSubdirs[] = {
    "Images", "Sounds", "Body data", "Genetics", "Exports", "Objects", NULL
};

static HINSTANCE g_hInst = NULL;
static HWND      g_hMain = NULL;
static HWND      g_hPathEdit = NULL;
static HWND      g_hBrowseBtn = NULL;
static HWND      g_hDetectLbl = NULL;
static HWND      g_hCompChk[C1COMP_COUNT];
static HWND      g_hChangelogChk = NULL;
static HWND      g_hProgress = NULL;
static HWND      g_hStatusLbl = NULL;
static HWND      g_hInstallBtn = NULL;
static HWND      g_hCloseBtn = NULL;
static HFONT     g_hFontUI = NULL;
static HFONT     g_hFontBold = NULL;
static HFONT     g_hFontTitle = NULL;
static HBRUSH    g_hBannerBrush = NULL;

static char      g_exePath[MAX_PATH];
static HANDLE    g_hSelfFile = INVALID_HANDLE_VALUE;
static C1PackFooter g_footer;
static uint8_t*  g_tocBuf = NULL;
static uint32_t  g_compCounts[C1COMP_COUNT];
static uint32_t  g_compBytes[C1COMP_COUNT];

static int       g_installing = 0;
static int       g_cancelReq = 0;
static int       g_installDone = 0;

static void str_cat(char* dst, size_t dst_cap, const char* src) {
    size_t len = (size_t)lstrlenA(dst);
    if (len + 1 >= dst_cap) return;
    lstrcpynA(dst + len, src, (int)(dst_cap - len));
}

static char to_lower_ascii(char c) {
    if (c >= 'A' && c <= 'Z') return (char)(c + ('a' - 'A'));
    return c;
}

static int str_contains_ci(const char* hay, const char* needle) {
    int i, j;
    if (!hay || !needle || !*needle) return 0;
    for (i = 0; hay[i]; i++) {
        for (j = 0; needle[j] && hay[i + j]; j++) {
            if (to_lower_ascii(hay[i + j]) != to_lower_ascii(needle[j])) break;
        }
        if (!needle[j]) return 1;
    }
    return 0;
}

static void trim_trailing_slashes(char* p) {
    int n = lstrlenA(p);
    while (n > 3 && (p[n - 1] == '\\' || p[n - 1] == '/')) {
        p[--n] = '\0';
    }
}

static void ensure_trailing_slash(char* p, size_t cap) {
    int n = lstrlenA(p);
    if (n > 0 && p[n - 1] != '\\' && p[n - 1] != '/') {
        str_cat(p, cap, "\\");
    }
}

static void join_path(char* out, size_t cap, const char* dir, const char* rel) {
    int n;
    lstrcpynA(out, dir, (int)cap);
    n = lstrlenA(out);
    if (n > 0 && out[n - 1] != '\\' && out[n - 1] != '/') {
        str_cat(out, cap, "\\");
    }
    str_cat(out, cap, rel);
}

static int file_exists(const char* path) {
    DWORD a = GetFileAttributesA(path);
    return (a != 0xFFFFFFFFu) && ((a & FILE_ATTRIBUTE_DIRECTORY) == 0);
}

static int dir_exists(const char* path) {
    DWORD a = GetFileAttributesA(path);
    return (a != 0xFFFFFFFFu) && ((a & FILE_ATTRIBUTE_DIRECTORY) != 0);
}

static int ensure_dir_recursive(const char* dir_path) {
    char tmp[MAX_PATH];
    int i, len;
    DWORD attr;

    lstrcpynA(tmp, dir_path, MAX_PATH);
    len = lstrlenA(tmp);
    if (len == 0) return 0;

    attr = GetFileAttributesA(tmp);
    if (attr != 0xFFFFFFFFu && (attr & FILE_ATTRIBUTE_DIRECTORY)) return 1;

    for (i = 0; i < len; i++) {
        if ((tmp[i] == '\\' || tmp[i] == '/') && i > 0) {
            if (i == 2 && tmp[1] == ':') continue;
            if (i == 1 && tmp[0] == '\\') continue;
            char saved = tmp[i];
            tmp[i] = '\0';
            attr = GetFileAttributesA(tmp);
            if (attr == 0xFFFFFFFFu) {
                CreateDirectoryA(tmp, NULL);
            }
            tmp[i] = saved;
        }
    }
    if (!CreateDirectoryA(tmp, NULL)) {
        attr = GetFileAttributesA(tmp);
        if (attr == 0xFFFFFFFFu || !(attr & FILE_ATTRIBUTE_DIRECTORY)) return 0;
    }
    return 1;
}

static int ensure_parent_dir(const char* file_path) {
    char parent[MAX_PATH];
    int i, last_sep = -1;
    lstrcpynA(parent, file_path, MAX_PATH);
    for (i = 0; parent[i]; i++) {
        if (parent[i] == '\\' || parent[i] == '/') last_sep = i;
    }
    if (last_sep <= 2) return 1;
    parent[last_sep] = '\0';
    return ensure_dir_recursive(parent);
}

static int read_exact(HANDLE h, void* buf, uint32_t len) {
    uint8_t* p = (uint8_t*)buf;
    while (len > 0) {
        DWORD got = 0;
        if (!ReadFile(h, p, len, &got, NULL) || got == 0) return 0;
        p += got;
        len -= got;
    }
    return 1;
}

static int write_exact(HANDLE h, const void* buf, uint32_t len) {
    const uint8_t* p = (const uint8_t*)buf;
    while (len > 0) {
        DWORD put = 0;
        if (!WriteFile(h, p, len, &put, NULL) || put == 0) return 0;
        p += put;
        len -= put;
    }
    return 1;
}

static int load_archive_toc(void) {
    DWORD fsize, pos;
    uint32_t i;

    if (GetModuleFileNameA(NULL, g_exePath, MAX_PATH) == 0) return 0;
    g_hSelfFile = CreateFileA(g_exePath, GENERIC_READ, FILE_SHARE_READ, NULL,
                              OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (g_hSelfFile == INVALID_HANDLE_VALUE) return 0;

    fsize = GetFileSize(g_hSelfFile, NULL);
    if (fsize == 0xFFFFFFFFu || fsize < sizeof(C1PackFooter)) return 0;

    if (SetFilePointer(g_hSelfFile, (LONG)(fsize - sizeof(C1PackFooter)), NULL, FILE_BEGIN) == 0xFFFFFFFFu) {
        return 0;
    }
    if (!read_exact(g_hSelfFile, &g_footer, sizeof(C1PackFooter))) return 0;
    if (memcmp(g_footer.magic, C1PACK_MAGIC, C1PACK_MAGIC_LEN) != 0) return 0;
    if (g_footer.toc_offset >= fsize || g_footer.toc_size == 0 ||
        g_footer.toc_offset + g_footer.toc_size > fsize - sizeof(C1PackFooter)) {
        return 0;
    }

    g_tocBuf = (uint8_t*)HeapAlloc(GetProcessHeap(), 0, g_footer.toc_size);
    if (!g_tocBuf) return 0;

    if (SetFilePointer(g_hSelfFile, (LONG)g_footer.toc_offset, NULL, FILE_BEGIN) == 0xFFFFFFFFu) {
        return 0;
    }
    if (!read_exact(g_hSelfFile, g_tocBuf, g_footer.toc_size)) return 0;
    if (c1_crc32(g_tocBuf, g_footer.toc_size) != g_footer.toc_crc32) return 0;

    memset(g_compCounts, 0, sizeof(g_compCounts));
    memset(g_compBytes, 0, sizeof(g_compBytes));
    pos = 0;
    for (i = 0; i < g_footer.file_count; i++) {
        C1PackEntry ent;
        if (pos + sizeof(C1PackEntry) > g_footer.toc_size) return 0;
        memcpy(&ent, g_tocBuf + pos, sizeof(C1PackEntry));
        pos += sizeof(C1PackEntry);
        if (pos + ent.path_len > g_footer.toc_size || ent.path_len == 0 || ent.path_len >= MAX_PATH) {
            return 0;
        }
        pos += ent.path_len;
        if (ent.comp_id < C1COMP_COUNT) {
            g_compCounts[ent.comp_id]++;
            g_compBytes[ent.comp_id] += ent.orig_size;
        }
    }
    return 1;
}

static int probe_c1_dir(const char* dir) {
    char probe[MAX_PATH];
    if (!dir || !dir[0]) return 0;
    join_path(probe, MAX_PATH, dir, "Creatures.exe");
    return file_exists(probe);
}

static void detect_creatures1_dir(char* out_dir, size_t cap) {
    static const char* kRegPaths[] = {
        "SOFTWARE\\Gameware Development\\Creatures 1\\1.0",
        "SOFTWARE\\CyberLife Technology\\Creatures\\1.0",
        "SOFTWARE\\GOG.com\\Games\\1207658746",
        "SOFTWARE\\GOG.com\\GOGCREATURES1",
        NULL
    };
    static const HKEY kRoots[] = { HKEY_LOCAL_MACHINE, HKEY_CURRENT_USER };
    static const char* kValNames[] = { "Main Directory", "PATH", "Path", NULL };
    int r, k, v;

    out_dir[0] = '\0';
    for (r = 0; r < 2; r++) {
        for (k = 0; kRegPaths[k] != NULL; k++) {
            HKEY hKey = NULL;
            if (RegOpenKeyExA(kRoots[r], kRegPaths[k], 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
                for (v = 0; kValNames[v] != NULL; v++) {
                    DWORD type = 0, sz = (DWORD)cap;
                    out_dir[0] = '\0';
                    if (RegQueryValueExA(hKey, kValNames[v], NULL, &type, (LPBYTE)out_dir, &sz) == ERROR_SUCCESS &&
                        (type == REG_SZ || type == REG_EXPAND_SZ) && out_dir[0] != '\0') {
                        trim_trailing_slashes(out_dir);
                        if (probe_c1_dir(out_dir)) {
                            RegCloseKey(hKey);
                            return;
                        }
                    }
                }
                RegCloseKey(hKey);
            }
        }
    }

    /* Scan GOG.com\Games\* for any Creatures 1 entry */
    {
        HKEY hGames = NULL;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\GOG.com\\Games", 0, KEY_READ, &hGames) == ERROR_SUCCESS) {
            DWORD idx = 0;
            char sub[128];
            for (;;) {
                DWORD subLen = sizeof(sub);
                if (RegEnumKeyExA(hGames, idx++, sub, &subLen, NULL, NULL, NULL, NULL) != ERROR_SUCCESS) break;
                HKEY hG = NULL;
                if (RegOpenKeyExA(hGames, sub, 0, KEY_READ, &hG) == ERROR_SUCCESS) {
                    char gname[128], gpath[MAX_PATH];
                    DWORD t = 0, sz = sizeof(gname);
                    gname[0] = '\0'; gpath[0] = '\0';
                    RegQueryValueExA(hG, "GAMENAME", NULL, &t, (LPBYTE)gname, &sz);
                    sz = sizeof(gpath);
                    RegQueryValueExA(hG, "PATH", NULL, &t, (LPBYTE)gpath, &sz);
                    RegCloseKey(hG);
                    if (str_contains_ci(gname, "creatures") && !str_contains_ci(gname, "2") && !str_contains_ci(gname, "3")) {
                        trim_trailing_slashes(gpath);
                        if (probe_c1_dir(gpath)) {
                            lstrcpynA(out_dir, gpath, (int)cap);
                            RegCloseKey(hGames);
                            return;
                        }
                    }
                }
            }
            RegCloseKey(hGames);
        }
    }

    /* Current directory */
    {
        char cwd[MAX_PATH], pal[MAX_PATH];
        if (GetCurrentDirectoryA(MAX_PATH, cwd) > 0) {
            trim_trailing_slashes(cwd);
            join_path(pal, MAX_PATH, cwd, "Palettes\\palette.dta");
            if (probe_c1_dir(cwd) && file_exists(pal)) {
                lstrcpynA(out_dir, cwd, (int)cap);
                return;
            }
        }
    }

    /* Common default locations */
    {
        static const char* kDefaults[] = {
            "C:\\Program Files\\Creatures",
            "C:\\Games\\Creatures",
            "C:\\GOG Games\\Creatures",
            "C:\\GOG Games\\Creatures Exodus",
            "C:\\Creatures",
            NULL
        };
        for (k = 0; kDefaults[k] != NULL; k++) {
            if (probe_c1_dir(kDefaults[k])) {
                lstrcpynA(out_dir, kDefaults[k], (int)cap);
                return;
            }
        }
        lstrcpynA(out_dir, "C:\\Program Files\\Creatures", (int)cap);
    }
}

static void reg_set_if_missing(HKEY hKey, const char* name, const char* val) {
    DWORD type = 0, sz = 0;
    if (RegQueryValueExA(hKey, name, NULL, &type, NULL, &sz) == ERROR_SUCCESS && sz > 1) {
        return;
    }
    RegSetValueExA(hKey, name, 0, REG_SZ, (const BYTE*)val, (DWORD)(lstrlenA(val) + 1));
}

static void reg_set_str(HKEY hKey, const char* name, const char* val) {
    RegSetValueExA(hKey, name, 0, REG_SZ, (const BYTE*)val, (DWORD)(lstrlenA(val) + 1));
}

static void reg_write_default(HKEY hRoot, const char* subkey, const char* val) {
    HKEY hKey = NULL;
    DWORD disp = 0;
    if (RegCreateKeyExA(hRoot, subkey, 0, NULL, REG_OPTION_NON_VOLATILE,
                        KEY_WRITE, NULL, &hKey, &disp) == ERROR_SUCCESS) {
        RegSetValueExA(hKey, NULL, 0, REG_SZ, (const BYTE*)val, (DWORD)(lstrlenA(val) + 1));
        RegCloseKey(hKey);
    }
}

static void register_ole_servers(const char* mainDir) {
    char exeFull[MAX_PATH];
    char command[MAX_PATH + 2];
    char keyBuf[256];
    int r, i;

    for (r = 0; r < 2; r++) {
        HKEY hRoot = (r == 0) ? HKEY_CLASSES_ROOT : HKEY_CURRENT_USER;
        const char* prefix = (r == 0) ? "" : "Software\\Classes\\";
        for (i = 0; kOleEntries[i].progid != NULL; i++) {
            join_path(exeFull, MAX_PATH, mainDir, kOleEntries[i].exe);

            wsprintfA(keyBuf, "%s%s", prefix, kOleEntries[i].progid);
            reg_write_default(hRoot, keyBuf, kOleEntries[i].progid);

            wsprintfA(keyBuf, "%s%s\\CLSID", prefix, kOleEntries[i].progid);
            reg_write_default(hRoot, keyBuf, kOleEntries[i].clsid);

            wsprintfA(keyBuf, "%sCLSID\\%s", prefix, kOleEntries[i].clsid);
            reg_write_default(hRoot, keyBuf, kOleEntries[i].progid);

            wsprintfA(keyBuf, "%sCLSID\\%s\\ProgID", prefix, kOleEntries[i].clsid);
            reg_write_default(hRoot, keyBuf, kOleEntries[i].progid);

            wsprintfA(keyBuf, "%sCLSID\\%s\\LocalServer32", prefix, kOleEntries[i].clsid);
            /* LocalServer32 is a command line. Quote both directory and filename
               so COM can start e.g. "Health Kit.exe" with -Embedding. */
            wsprintfA(command, "\"%s\"", exeFull);
            reg_write_default(hRoot, keyBuf, command);
        }
    }
}

/* Populate missing Gameware C1 directory keys, ToolN entries & OLE LocalServer32 registrations */
static void update_registry(const char* install_dir, int register_tools) {
    static const char* kSubKey = "SOFTWARE\\Gameware Development\\Creatures 1\\1.0";
    static const HKEY kRoots[2] = { HKEY_CURRENT_USER, HKEY_LOCAL_MACHINE };
    char mainDir[MAX_PATH];
    int r, i;

    lstrcpynA(mainDir, install_dir, MAX_PATH);
    trim_trailing_slashes(mainDir);
    ensure_trailing_slash(mainDir, MAX_PATH);

    for (r = 0; r < 2; r++) {
        HKEY hKey = NULL;
        DWORD disp = 0;
        if (RegCreateKeyExA(kRoots[r], kSubKey, 0, NULL, REG_OPTION_NON_VOLATILE,
                            KEY_READ | KEY_WRITE, NULL, &hKey, &disp) != ERROR_SUCCESS) {
            continue;
        }
        reg_set_str(hKey, "Main Directory", mainDir);
        reg_set_if_missing(hKey, "Sound Directory", "Sounds\\");
        reg_set_if_missing(hKey, "Macro Directory", "Macros\\");
        reg_set_if_missing(hKey, "Palette Directory", "Palettes\\");
        reg_set_if_missing(hKey, "Image Directory", "Images\\");
        reg_set_if_missing(hKey, "Genetics Directory", "Genetics\\");
        reg_set_if_missing(hKey, "Body Data", "Body data\\");
        reg_set_if_missing(hKey, "Programs", "");
        if (register_tools && kRoots[r] == HKEY_CURRENT_USER) {
            for (i = 0; kToolEntries[i].name != NULL; i++) {
                reg_set_str(hKey, kToolEntries[i].name, kToolEntries[i].value);
            }
        }
        RegCloseKey(hKey);
    }

    if (register_tools) {
        register_ole_servers(mainDir);
    }
}

static void update_detect_label(void) {
    char dir[MAX_PATH];
    if (!g_hPathEdit || !g_hDetectLbl) return;
    GetWindowTextA(g_hPathEdit, dir, MAX_PATH);
    trim_trailing_slashes(dir);
    if (probe_c1_dir(dir)) {
        SetWindowTextA(g_hDetectLbl, "Status: Creatures 1 installation detected (originals backed up to Backup\\).");
    } else {
        SetWindowTextA(g_hDetectLbl, "Note: Creatures.exe not found in this folder yet (you can still install here).");
    }
}

static void pump_messages(void) {
    MSG msg;
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) {
            g_cancelReq = 1;
            PostQuitMessage((int)msg.wParam);
            break;
        }
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
}

static void set_status(const char* text, int silent) {
    if (!silent && g_hStatusLbl) {
        SetWindowTextA(g_hStatusLbl, text);
    }
}

static int run_installation(const char* target_dir, uint32_t comp_mask, int silent, char* err_out, size_t err_cap) {
    uint32_t total_files = 0, done_files = 0, i, pos;
    uint8_t* comp_buf = NULL;
    uint32_t comp_cap = 0;
    uint8_t* orig_buf = NULL;
    uint32_t orig_cap = 0;
    InfState* inf = NULL;
    char dir[MAX_PATH];
    int rc = 0;

    err_out[0] = '\0';
    lstrcpynA(dir, target_dir, MAX_PATH);
    trim_trailing_slashes(dir);
    if (dir[0] == '\0') {
        lstrcpynA(err_out, "Please choose a valid destination folder.", (int)err_cap);
        return 1;
    }
    if (!ensure_dir_recursive(dir)) {
        lstrcpynA(err_out, "Could not create the destination folder. Check path and permissions.", (int)err_cap);
        return 2;
    }

    for (i = 0; kEnsureSubdirs[i] != NULL; i++) {
        char sub[MAX_PATH];
        join_path(sub, MAX_PATH, dir, kEnsureSubdirs[i]);
        if (!dir_exists(sub)) {
            CreateDirectoryA(sub, NULL);
        }
    }

    pos = 0;
    for (i = 0; i < g_footer.file_count; i++) {
        C1PackEntry ent;
        memcpy(&ent, g_tocBuf + pos, sizeof(C1PackEntry));
        pos += sizeof(C1PackEntry) + ent.path_len;
        if (ent.comp_id < C1COMP_COUNT && (comp_mask & (1u << ent.comp_id))) {
            total_files++;
        }
    }
    if (total_files == 0) {
        lstrcpynA(err_out, "No components are selected to install.", (int)err_cap);
        return 3;
    }

    inf = (InfState*)HeapAlloc(GetProcessHeap(), 0, sizeof(InfState));
    if (!inf) {
        lstrcpynA(err_out, "Out of memory allocating decompressor state.", (int)err_cap);
        return 4;
    }

    if (!silent && g_hProgress) {
        SendMessageA(g_hProgress, PBM_SETRANGE, 0, MAKELPARAM(0, (WORD)(total_files > 32000 ? 32000 : total_files)));
        SendMessageA(g_hProgress, PBM_SETPOS, 0, 0);
    }

    pos = 0;
    for (i = 0; i < g_footer.file_count; i++) {
        C1PackEntry ent;
        char rel[MAX_PATH];
        char dst_path[MAX_PATH];
        char status[MAX_PATH + 48];
        HANDLE hOut;

        if (!silent) {
            pump_messages();
            if (g_cancelReq) {
                lstrcpynA(err_out, "Installation was cancelled by the user.", (int)err_cap);
                rc = 99;
                break;
            }
        }

        memcpy(&ent, g_tocBuf + pos, sizeof(C1PackEntry));
        pos += sizeof(C1PackEntry);
        memcpy(rel, g_tocBuf + pos, ent.path_len);
        rel[ent.path_len] = '\0';
        pos += ent.path_len;

        if (ent.comp_id >= C1COMP_COUNT || !(comp_mask & (1u << ent.comp_id))) {
            continue;
        }

        wsprintfA(status, "Installing (%u/%u): %s", done_files + 1, total_files, rel);
        set_status(status, silent);

        join_path(dst_path, MAX_PATH, dir, rel);
        if (!ensure_parent_dir(dst_path)) {
            wsprintfA(err_out, "Could not create directory for:\r\n%s", dst_path);
            rc = 5;
            break;
        }

        if ((ent.flags & C1FLAG_BACKUP_EXE) && file_exists(dst_path)) {
            char bak_path[MAX_PATH], bak_rel[MAX_PATH];
            wsprintfA(bak_rel, "Backup\\original_exes\\%s", rel);
            join_path(bak_path, MAX_PATH, dir, bak_rel);
            if (!file_exists(bak_path)) {
                ensure_parent_dir(bak_path);
                CopyFileA(dst_path, bak_path, TRUE);
            }
        }
        if ((ent.flags & C1FLAG_BACKUP_EDEN) && file_exists(dst_path)) {
            char bak_path[MAX_PATH];
            join_path(bak_path, MAX_PATH, dir, "Backup\\Eden.sfc.bak");
            if (!file_exists(bak_path)) {
                ensure_parent_dir(bak_path);
                CopyFileA(dst_path, bak_path, TRUE);
            }
        }

        if (ent.comp_size > comp_cap) {
            if (comp_buf) HeapFree(GetProcessHeap(), 0, comp_buf);
            comp_cap = ent.comp_size + 4096u;
            comp_buf = (uint8_t*)HeapAlloc(GetProcessHeap(), 0, comp_cap);
            if (!comp_buf) {
                lstrcpynA(err_out, "Out of memory reading compressed file data.", (int)err_cap);
                rc = 6;
                break;
            }
        }
        if (ent.orig_size > orig_cap) {
            if (orig_buf) HeapFree(GetProcessHeap(), 0, orig_buf);
            orig_cap = ent.orig_size + 4096u;
            orig_buf = (uint8_t*)HeapAlloc(GetProcessHeap(), 0, orig_cap);
            if (!orig_buf) {
                lstrcpynA(err_out, "Out of memory allocating decompression buffer.", (int)err_cap);
                rc = 7;
                break;
            }
        }

        if (SetFilePointer(g_hSelfFile, (LONG)ent.data_offset, NULL, FILE_BEGIN) == 0xFFFFFFFFu ||
            !read_exact(g_hSelfFile, comp_buf, ent.comp_size)) {
            wsprintfA(err_out, "Failed reading archive data for:\r\n%s", rel);
            rc = 8;
            break;
        }

        const uint8_t* write_ptr = comp_buf;
        if (ent.flags & C1FLAG_DEFLATED) {
            uint32_t out_len = 0;
            if (!c1_inflate_raw(inf, comp_buf, ent.comp_size, orig_buf, ent.orig_size, &out_len) ||
                out_len != ent.orig_size) {
                wsprintfA(err_out, "Decompression error on:\r\n%s", rel);
                rc = 9;
                break;
            }
            write_ptr = orig_buf;
        } else if (ent.comp_size != ent.orig_size) {
            wsprintfA(err_out, "Corrupt stored entry size:\r\n%s", rel);
            rc = 10;
            break;
        }

        if (c1_crc32(write_ptr, ent.orig_size) != ent.orig_crc32) {
            wsprintfA(err_out, "CRC32 integrity check failed on:\r\n%s", rel);
            rc = 11;
            break;
        }

        if (file_exists(dst_path)) {
            SetFileAttributesA(dst_path, FILE_ATTRIBUTE_NORMAL);
        }

        hOut = CreateFileA(dst_path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (hOut == INVALID_HANDLE_VALUE) {
            wsprintfA(err_out,
                      "Could not write file (is Creatures 1 currently running?):\r\n%s",
                      dst_path);
            rc = 12;
            break;
        }
        if (!write_exact(hOut, write_ptr, ent.orig_size)) {
            CloseHandle(hOut);
            wsprintfA(err_out, "Disk write failed (check free disk space):\r\n%s", dst_path);
            rc = 13;
            break;
        }
        CloseHandle(hOut);

        done_files++;
        if (!silent && g_hProgress) {
            uint32_t pval = total_files > 32000 ? (done_files * 32000u) / total_files : done_files;
            SendMessageA(g_hProgress, PBM_SETPOS, (WPARAM)pval, 0);
        }
    }

    if (rc == 0) {
        set_status("Updating Creatures 1 registry entries...", silent);
        update_registry(dir, (comp_mask & (1u << C1COMP_EXES)) != 0);
    }

    if (comp_buf) HeapFree(GetProcessHeap(), 0, comp_buf);
    if (orig_buf) HeapFree(GetProcessHeap(), 0, orig_buf);
    if (inf) HeapFree(GetProcessHeap(), 0, inf);
    return rc;
}

static void browse_for_folder(HWND hwnd) {
    BROWSEINFOA bi;
    LPITEMIDLIST pidl;
    char chosen[MAX_PATH];

    memset(&bi, 0, sizeof(bi));
    bi.hwndOwner = hwnd;
    bi.lpszTitle = "Select your Creatures 1 installation folder:";
    bi.ulFlags = BIF_RETURNONLYFSDIRS;

    pidl = SHBrowseForFolderA(&bi);
    if (pidl != NULL) {
        if (SHGetPathFromIDListA(pidl, chosen)) {
            trim_trailing_slashes(chosen);
            SetWindowTextA(g_hPathEdit, chosen);
            update_detect_label();
        }
        {
            LPMALLOC pMalloc = NULL;
            if (SHGetMalloc(&pMalloc) == NOERROR && pMalloc != NULL) {
                pMalloc->lpVtbl->Free(pMalloc, pidl);
                pMalloc->lpVtbl->Release(pMalloc);
            }
        }
    }
}

static void set_controls_enabled(BOOL en) {
    uint32_t i;
    EnableWindow(g_hPathEdit, en);
    EnableWindow(g_hBrowseBtn, en);
    for (i = 0; i < C1COMP_COUNT; i++) EnableWindow(g_hCompChk[i], en);
    EnableWindow(g_hChangelogChk, en);
    EnableWindow(g_hInstallBtn, en);
}

static void on_click_install(HWND hwnd) {
    char dir[MAX_PATH], err[512];
    uint32_t mask = 0, i;
    int rc;

    if (g_installing) return;
    GetWindowTextA(g_hPathEdit, dir, MAX_PATH);
    trim_trailing_slashes(dir);

    for (i = 0; i < C1COMP_COUNT; i++) {
        if (SendMessageA(g_hCompChk[i], BM_GETCHECK, 0, 0) == BST_CHECKED) {
            mask |= (1u << i);
        }
    }
    if (mask == 0) {
        MessageBoxA(hwnd, "Please select at least one component to install.",
                    "Creatures 1 Update Pack", MB_OK | MB_ICONEXCLAMATION);
        return;
    }

    if (!probe_c1_dir(dir)) {
        char msg[512];
        wsprintfA(msg,
                  "Creatures.exe was not found in:\r\n%s\r\n\r\n"
                  "Do you want to install the Update Pack files into this folder anyway?",
                  dir);
        if (MessageBoxA(hwnd, msg, "Confirm Destination Folder",
                        MB_YESNO | MB_ICONQUESTION) != IDYES) {
            return;
        }
    }

    g_installing = 1;
    g_cancelReq = 0;
    set_controls_enabled(FALSE);
    SetWindowTextA(g_hCloseBtn, "Cancel");

    rc = run_installation(dir, mask, 0, err, sizeof(err));

    g_installing = 0;
    if (rc == 0) {
        g_installDone = 1;
        set_status("Installation complete! All files verified (CRC32 OK).", 0);
        SetWindowTextA(g_hCloseBtn, "Finish");
        EnableWindow(g_hCloseBtn, TRUE);

        if (SendMessageA(g_hChangelogChk, BM_GETCHECK, 0, 0) == BST_CHECKED) {
            char log_path[MAX_PATH];
            join_path(log_path, MAX_PATH, dir, "UpdatePack_Changelog.txt");
            if (file_exists(log_path)) {
                ShellExecuteA(hwnd, "open", log_path, NULL, dir, SW_SHOWNORMAL);
            }
        }
        MessageBoxA(hwnd,
                    "Creatures 1 Community Update Pack was installed successfully!\r\n\r\n"
                    "Original executables and Eden.sfc were backed up to the Backup\\ folder.",
                    "Installation Complete", MB_OK | MB_ICONINFORMATION);
    } else {
        set_controls_enabled(TRUE);
        SetWindowTextA(g_hCloseBtn, "Close");
        set_status(rc == 99 ? "Installation cancelled." : "Installation failed.", 0);
        MessageBoxA(hwnd, err, "Creatures 1 Update Pack",
                    MB_OK | (rc == 99 ? MB_ICONEXCLAMATION : MB_ICONERROR));
    }
}

static LRESULT CALLBACK main_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        char defDir[MAX_PATH];
        char label[160];
        uint32_t i;
        int y;

        g_hFontUI = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
        g_hFontBold = CreateFontA(-11, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET,
                                  OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                                  DEFAULT_PITCH | FF_SWISS, "MS Sans Serif");
        g_hFontTitle = CreateFontA(-16, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET,
                                   OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                                   DEFAULT_PITCH | FF_SWISS, "MS Sans Serif");
        g_hBannerBrush = CreateSolidBrush(RGB(26, 74, 58));

        detect_creatures1_dir(defDir, MAX_PATH);

        y = 66;
        {
            HWND h = CreateWindowExA(0, "STATIC", "Creatures 1 Destination Folder:",
                                     WS_CHILD | WS_VISIBLE, 14, y, 476, 16, hwnd, NULL, g_hInst, NULL);
            SendMessageA(h, WM_SETFONT, (WPARAM)(g_hFontBold ? g_hFontBold : g_hFontUI), FALSE);
        }
        y += 20;
        g_hPathEdit = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", defDir,
                                      WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                      14, y, 392, 22, hwnd, (HMENU)IDC_PATH_EDIT, g_hInst, NULL);
        SendMessageA(g_hPathEdit, WM_SETFONT, (WPARAM)g_hFontUI, FALSE);

        g_hBrowseBtn = CreateWindowExA(0, "BUTTON", "Browse...",
                                       WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                                       412, y - 1, 78, 24, hwnd, (HMENU)IDC_BROWSE_BTN, g_hInst, NULL);
        SendMessageA(g_hBrowseBtn, WM_SETFONT, (WPARAM)g_hFontUI, FALSE);

        y += 26;
        g_hDetectLbl = CreateWindowExA(0, "STATIC", "",
                                       WS_CHILD | WS_VISIBLE, 14, y, 476, 16,
                                       hwnd, (HMENU)IDC_DETECT_LBL, g_hInst, NULL);
        SendMessageA(g_hDetectLbl, WM_SETFONT, (WPARAM)g_hFontUI, FALSE);
        update_detect_label();

        y += 24;
        {
            HWND h = CreateWindowExA(0, "STATIC", "Components to Install:",
                                     WS_CHILD | WS_VISIBLE, 14, y, 476, 16, hwnd, NULL, g_hInst, NULL);
            SendMessageA(h, WM_SETFONT, (WPARAM)(g_hFontBold ? g_hFontBold : g_hFontUI), FALSE);
        }
        y += 20;
        for (i = 0; i < C1COMP_COUNT; i++) {
            uint32_t kb = (g_compBytes[i] + 1023u) / 1024u;
            if (kb >= 1024u) {
                wsprintfA(label, "%s (%u.%u MB)", kCompLabels[i], kb / 1024u, ((kb % 1024u) * 10u) / 1024u);
            } else {
                wsprintfA(label, "%s (%u KB)", kCompLabels[i], kb);
            }
            g_hCompChk[i] = CreateWindowExA(0, "BUTTON", label,
                                            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                                            20, y, 474, 18, hwnd, (HMENU)(UINT_PTR)(IDC_COMP_BASE + i),
                                            g_hInst, NULL);
            SendMessageA(g_hCompChk[i], WM_SETFONT, (WPARAM)g_hFontUI, FALSE);
            SendMessageA(g_hCompChk[i], BM_SETCHECK, BST_CHECKED, 0);
            y += 22;
        }

        y += 10;
        g_hStatusLbl = CreateWindowExA(0, "STATIC", "Ready to install. Original files will be safely backed up.",
                                       WS_CHILD | WS_VISIBLE | SS_LEFTNOWORDWRAP,
                                       14, y, 476, 16, hwnd, (HMENU)IDC_STATUS_LBL, g_hInst, NULL);
        SendMessageA(g_hStatusLbl, WM_SETFONT, (WPARAM)g_hFontUI, FALSE);

        y += 20;
        g_hProgress = CreateWindowExA(0, PROGRESS_CLASSA, "",
                                      WS_CHILD | WS_VISIBLE,
                                      14, y, 476, 20, hwnd, (HMENU)IDC_PROGRESS, g_hInst, NULL);

        y += 28;
        g_hChangelogChk = CreateWindowExA(0, "BUTTON", "Open Developer Changelog (UpdatePack_Changelog.txt) when finished",
                                          WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                                          14, y, 476, 18, hwnd, (HMENU)IDC_CHANGELOG_CHK, g_hInst, NULL);
        SendMessageA(g_hChangelogChk, WM_SETFONT, (WPARAM)g_hFontUI, FALSE);
        SendMessageA(g_hChangelogChk, BM_SETCHECK, BST_CHECKED, 0);

        y += 30;
        g_hInstallBtn = CreateWindowExA(0, "BUTTON", "Install",
                                        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                                        314, y, 84, 26, hwnd, (HMENU)IDC_INSTALL_BTN, g_hInst, NULL);
        SendMessageA(g_hInstallBtn, WM_SETFONT, (WPARAM)(g_hFontBold ? g_hFontBold : g_hFontUI), FALSE);

        g_hCloseBtn = CreateWindowExA(0, "BUTTON", "Exit",
                                      WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                                      406, y, 84, 26, hwnd, (HMENU)IDC_CLOSE_BTN, g_hInst, NULL);
        SendMessageA(g_hCloseBtn, WM_SETFONT, (WPARAM)g_hFontUI, FALSE);
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc, br;
        GetClientRect(hwnd, &rc);
        br.left = 0; br.top = 0; br.right = rc.right; br.bottom = 54;
        FillRect(hdc, &br, g_hBannerBrush);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(255, 255, 255));
        SelectObject(hdc, g_hFontTitle ? g_hFontTitle : g_hFontUI);
        {
            RECT tr = { 14, 8, rc.right - 14, 30 };
            DrawTextA(hdc, "Creatures 1 \x97 Community Update Pack", -1, &tr, DT_LEFT | DT_SINGLELINE);
        }
        SetTextColor(hdc, RGB(205, 236, 224));
        SelectObject(hdc, g_hFontUI);
        {
            RECT sr = { 14, 31, rc.right - 14, 48 };
            DrawTextA(hdc, "Windows 95 / 98 / NT4 / 2000  |  v1.0.4 Fixes + All Official CyberLife Add-Ons",
                      -1, &sr, DT_LEFT | DT_SINGLELINE);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_COMMAND: {
        WORD id = LOWORD(wp);
        WORD code = HIWORD(wp);
        if (id == IDC_BROWSE_BTN && code == BN_CLICKED) {
            browse_for_folder(hwnd);
        } else if (id == IDC_PATH_EDIT && code == EN_CHANGE) {
            update_detect_label();
        } else if (id == IDC_INSTALL_BTN && code == BN_CLICKED) {
            on_click_install(hwnd);
        } else if (id == IDC_CLOSE_BTN && code == BN_CLICKED) {
            if (g_installing) {
                g_cancelReq = 1;
            } else {
                DestroyWindow(hwnd);
            }
        }
        return 0;
    }

    case WM_CLOSE:
        if (g_installing) {
            g_cancelReq = 1;
            return 0;
        }
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        if (g_hFontBold) DeleteObject(g_hFontBold);
        if (g_hFontTitle) DeleteObject(g_hFontTitle);
        if (g_hBannerBrush) DeleteObject(g_hBannerBrush);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

static void parse_cmdline(const char* cmd, int* out_silent, char* out_dir, size_t dir_cap) {
    const char* p = cmd;
    *out_silent = 0;
    out_dir[0] = '\0';

    if (*p == '"') {
        p++;
        while (*p && *p != '"') p++;
        if (*p == '"') p++;
    } else {
        while (*p && *p != ' ' && *p != '\t') p++;
    }

    while (*p) {
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) break;
        if ((p[0] == '/' || p[0] == '-') && (p[1] == 'S' || p[1] == 's') &&
            (p[2] == '\0' || p[2] == ' ' || p[2] == '\t')) {
            *out_silent = 1;
            p += 2;
        } else if ((p[0] == '/' || p[0] == '-') && (p[1] == 'D' || p[1] == 'd') && p[2] == '=') {
            const char* val = p + 3;
            size_t len = 0;
            if (*val == '"') {
                val++;
                while (val[len] && val[len] != '"' && len + 1 < dir_cap) {
                    out_dir[len] = val[len];
                    len++;
                }
            } else {
                while (val[len] && len + 1 < dir_cap) {
                    out_dir[len] = val[len];
                    len++;
                }
                while (len > 0 && (out_dir[len - 1] == ' ' || out_dir[len - 1] == '\t')) len--;
            }
            out_dir[len] = '\0';
            break;
        } else {
            while (*p && *p != ' ' && *p != '\t') p++;
        }
    }
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmd, int nShow) {
    int silent = 0;
    char cliDir[MAX_PATH];
    WNDCLASSA wc;
    MSG msg;
    int winW = 516, winH = 434;
    int sx, sy;

    (void)hPrev;
    (void)lpCmd;
    g_hInst = hInst;
    c1_crc32_init();

    parse_cmdline(GetCommandLineA(), &silent, cliDir, MAX_PATH);

    if (!load_archive_toc()) {
        if (!silent) {
            MessageBoxA(NULL,
                        "Installer payload is missing or corrupted (C1UPACK1 CRC failed).\r\n"
                        "Please re-download or rebuild Creatures1_Community_Update_Pack_Setup.exe.",
                        "Creatures 1 Update Pack", MB_OK | MB_ICONERROR);
        }
        return 1;
    }

    if (silent) {
        char err[512];
        if (cliDir[0] == '\0') {
            detect_creatures1_dir(cliDir, MAX_PATH);
        }
        int rc = run_installation(cliDir, (1u << C1COMP_COUNT) - 1u, 1, err, sizeof(err));
        if (g_tocBuf) HeapFree(GetProcessHeap(), 0, g_tocBuf);
        if (g_hSelfFile != INVALID_HANDLE_VALUE) CloseHandle(g_hSelfFile);
        return rc;
    }

    InitCommonControls();

    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = main_wnd_proc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.hIcon = LoadIconA(hInst, MAKEINTRESOURCEA(IDI_SETUP_ICON));
    if (!wc.hIcon) wc.hIcon = LoadIconA(NULL, IDI_APPLICATION);
    wc.hbrBackground = (HBRUSH)(COLOR_3DFACE + 1);
    wc.lpszClassName = "C1UpdatePackSetupWnd";
    if (!RegisterClassA(&wc)) return 2;

    sx = (GetSystemMetrics(SM_CXSCREEN) - winW) / 2;
    sy = (GetSystemMetrics(SM_CYSCREEN) - winH) / 2;
    if (sx < 0) sx = 0;
    if (sy < 0) sy = 0;

    g_hMain = CreateWindowExA(0, "C1UpdatePackSetupWnd",
                              "Creatures 1 Community Update Pack Setup",
                              WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                              sx, sy, winW, winH, NULL, NULL, hInst, NULL);
    if (!g_hMain) return 3;

    ShowWindow(g_hMain, nShow ? nShow : SW_SHOWNORMAL);
    UpdateWindow(g_hMain);

    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    if (g_tocBuf) HeapFree(GetProcessHeap(), 0, g_tocBuf);
    if (g_hSelfFile != INVALID_HANDLE_VALUE) CloseHandle(g_hSelfFile);
    return 0;
}

void WINAPI WinMainCRTStartup(void) {
    HINSTANCE hInst = GetModuleHandleA(NULL);
    int code = WinMain(hInst, NULL, (LPSTR)"", SW_SHOWNORMAL);
    ExitProcess((UINT)code);
}
