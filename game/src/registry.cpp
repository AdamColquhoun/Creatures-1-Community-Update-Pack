// ---- Overview (plain English) ----
// Reading and writing the game's settings in the Windows registry. The key is
// SOFTWARE\Gameware Development\Creatures 1\1.0, under both the machine and the
// user branch. Query* read raw bytes, Get* read with a default (writing the default
// back when the value is missing), Set* write a value. Return values are mostly
// ignored by the callers, so registry errors pass silently.
// Creatures.exe (Creatures 1) registry settings (reconstruction). Class declaration: src/registry.h.
// Compiler-generated, not reconstructed as source: the g_registry construction / destruction 0x0042ae40 / 0x0042ae70
// and its atexit registration (the original defines g_registry in sfcapp.cpp's unit; see src/sfcapp.cpp), the inline
// strcpy / strcat / strlen (rep movs / scas).
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "registry.h"

// RE_CLASS(CRegistry)
// RE_HOOK(CRegistry, 0x00414d40)
// RE_HOOK(~CRegistry, 0x00414ed0)
// RE_HOOK(Query, 0x00414ef0)
// RE_HOOK(QueryInt, 0x00414f40)
// RE_HOOK(QueryRect, 0x00414f60)
// RE_HOOK(QuerySize, 0x00414f80)
// RE_HOOK(GetString, 0x00414fa0)
// RE_HOOK(GetInt, 0x00415010)
// RE_HOOK(GetRect, 0x00415050)
// RE_HOOK(GetSize, 0x004150b0)
// RE_HOOK(SetBinary, 0x00415100)
// RE_HOOK(SetString, 0x00415140)
// RE_HOOK(SetInt, 0x00415190)
// RE_HOOK(SetRect, 0x004151d0)
// RE_HOOK(SetSize, 0x00415210)

// FIXED (R-GE-05): helper for NT 4.0 / 2000 non-admin compatibility. Guards
// against NULL handles and falls back to HKCU if an HKLM write is denied.
static BOOL RegSetWithFallback(HKEY machineKey, HKEY userKey, BOOL machine,
                               LPCSTR name, DWORD type, const BYTE* data, DWORD size)
{
    HKEY key = machine ? machineKey : userKey;
    if (key != NULL) {
        LONG rc = RegSetValueExA(key, name, 0, type, data, size);
        if (rc == ERROR_SUCCESS)
            return TRUE;
        if (machine && rc == ERROR_ACCESS_DENIED && userKey != NULL)
            return RegSetValueExA(userKey, name, 0, type, data, size) == ERROR_SUCCESS;
        return FALSE;
    }
    if (machine && userKey != NULL)
        return RegSetValueExA(userKey, name, 0, type, data, size) == ERROR_SUCCESS;
    return FALSE;
}

// Builds "SOFTWARE\<company>\<product>\<version>", creates (or opens) it under the
// current user with full access, and opens it under the local machine trying
// KEY_ALL_ACCESS first and falling back to KEY_READ (NT/2000 non-admin).
// FIXED (R-GE-05): initialize handles to NULL, check open results, and bound path.
// 0x00414d40
CRegistry::CRegistry(LPCSTR company, LPCSTR product, LPCSTR version)
{
    char path[200];
    DWORD disposition;

    m_hMachine = NULL;
    m_hUser = NULL;

    int n = _snprintf(path, sizeof(path), "SOFTWARE\\%s\\%s\\%s",
                      company ? company : "",
                      product ? product : "",
                      version ? version : "");
    if (n < 0 || n >= (int)sizeof(path))
        path[sizeof(path) - 1] = '\0';

    if (RegCreateKeyExA(HKEY_CURRENT_USER, path, 0, (LPSTR)"", REG_OPTION_NON_VOLATILE,
                        KEY_ALL_ACCESS, NULL, &m_hUser, &disposition) != ERROR_SUCCESS) {
        m_hUser = NULL;
        if (RegOpenKeyExA(HKEY_CURRENT_USER, path, 0, KEY_READ, &m_hUser) != ERROR_SUCCESS)
            m_hUser = NULL;
    }

    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, path, 0, KEY_ALL_ACCESS, &m_hMachine) != ERROR_SUCCESS) {
        m_hMachine = NULL;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, path, 0, KEY_READ, &m_hMachine) != ERROR_SUCCESS)
            m_hMachine = NULL;
    }
}

// Closes both registry keys (runs when the program exits, g_registry is global).
// 0x00414ed0
CRegistry::~CRegistry()
{
    if (m_hMachine != NULL) {
        RegCloseKey(m_hMachine);
        m_hMachine = NULL;
    }
    if (m_hUser != NULL) {
        RegCloseKey(m_hUser);
        m_hUser = NULL;
    }
}

// Reads up to size bytes of a value into data. TRUE on success. The value's type
// is not checked, and a value bigger than size fails (ERROR_MORE_DATA).
// 0x00414ef0
BOOL CRegistry::Query(BOOL machine, LPCSTR name, BYTE* data, DWORD size)
{
    DWORD type;
    HKEY key = (machine == 0) ? m_hUser : m_hMachine;
    if (key == NULL || data == NULL || size == 0)
        return FALSE;
    return RegQueryValueExA(key, name, NULL, &type, data, &size) == ERROR_SUCCESS;
}

// Reads a 4-byte integer setting.
// 0x00414f40
BOOL CRegistry::QueryInt(BOOL machine, LPCSTR name, int* value)
{
    return Query(machine, name, (BYTE*)value, 4);
}

// Reads a rectangle (4 ints, 16 bytes) stored as binary.
// 0x00414f60
BOOL CRegistry::QueryRect(BOOL machine, LPCSTR name, RECT* value)
{
    return Query(machine, name, (BYTE*)value, 16);
}

// Reads a width/height pair (2 ints, 8 bytes) stored as binary.
// 0x00414f80
BOOL CRegistry::QuerySize(BOOL machine, LPCSTR name, SIZE* value)
{
    return Query(machine, name, (BYTE*)value, 8);
}

// Reads a text setting; if missing, writes def to the registry and returns it.
// FIXED (R-GE-04): on ERROR_MORE_DATA, leave the existing registry value intact
// and safely return a truncated (or empty) NUL-terminated string instead of
// overwriting the registry with def.
// 0x00414fa0
void CRegistry::GetString(BOOL machine, LPCSTR name, char* buffer, DWORD size, LPCSTR def)
{
    if (buffer == NULL || size == 0)
        return;

    HKEY key = (machine == 0) ? m_hUser : m_hMachine;
    if (key != NULL) {
        DWORD type = 0;
        DWORD bufSize = size;
        LONG rc = RegQueryValueExA(key, name, NULL, &type, (BYTE*)buffer, &bufSize);
        if (rc == ERROR_SUCCESS) {
            buffer[size - 1] = '\0';
            return;
        }
        if (rc == ERROR_MORE_DATA) {
            if (bufSize > size && bufSize <= 65536) {
                char* tmp = new char[bufSize];
                if (tmp != NULL) {
                    DWORD tmpSize = bufSize;
                    if (RegQueryValueExA(key, name, NULL, &type, (BYTE*)tmp, &tmpSize) == ERROR_SUCCESS) {
                        tmp[bufSize - 1] = '\0';
                        lstrcpynA(buffer, tmp, (int)size);
                    } else {
                        buffer[0] = '\0';
                    }
                    delete[] tmp;
                    return;
                }
            }
            buffer[0] = '\0';
            return;
        }
    }

    if (def != NULL)
        SetString(machine, name, def);
    lstrcpynA(buffer, (def != NULL) ? def : "", (int)size);
}

// Reads an integer setting, or stores and returns def if it is missing.
// 0x00415010
void CRegistry::GetInt(BOOL machine, LPCSTR name, int* value, int def)
{
    if (!QueryInt(machine, name, value)) {
        SetInt(machine, name, def);
        *value = def;
    }
}

// Reads a rectangle setting (used for the main window's position), or stores and
// returns def.
// 0x00415050
void CRegistry::GetRect(BOOL machine, LPCSTR name, RECT* value, RECT def)
{
    if (!QueryRect(machine, name, value)) {
        SetRect(machine, name, def);
        value->left = def.left;
        value->top = def.top;
        value->right = def.right;
        value->bottom = def.bottom;
    }
}

// Reads a size setting, or stores and returns (cx, cy).
// 0x004150b0
void CRegistry::GetSize(BOOL machine, LPCSTR name, SIZE* value, int cx, int cy)
{
    if (!QuerySize(machine, name, value)) {
        SIZE size = { cx, cy };
        SetSize(machine, name, size);
        value->cx = cx;
        value->cy = cy;
    }
}

// Writes raw bytes as a REG_BINARY value.
// FIXED (R-GE-05): uses RegSetWithFallback (NULL guard + HKCU fallback on access denied).
// 0x00415100
BOOL CRegistry::SetBinary(BOOL machine, LPCSTR name, const BYTE* data, DWORD size)
{
    return RegSetWithFallback(m_hMachine, m_hUser, machine, name, REG_BINARY, data, size);
}

// Writes a text value (REG_SZ), including its terminating zero.
// 0x00415140
BOOL CRegistry::SetString(BOOL machine, LPCSTR name, LPCSTR value)
{
    if (value == NULL)
        return FALSE;
    return RegSetWithFallback(m_hMachine, m_hUser, machine, name, REG_SZ,
                              (const BYTE*)value, (DWORD)strlen(value) + 1);
}

// Writes an integer value (REG_DWORD).
// 0x00415190
BOOL CRegistry::SetInt(BOOL machine, LPCSTR name, int value)
{
    return RegSetWithFallback(m_hMachine, m_hUser, machine, name, REG_DWORD,
                              (const BYTE*)&value, 4);
}

// Writes a rectangle as 16 binary bytes.
// 0x004151d0
BOOL CRegistry::SetRect(BOOL machine, LPCSTR name, RECT value)
{
    return RegSetWithFallback(m_hMachine, m_hUser, machine, name, REG_BINARY,
                              (const BYTE*)&value, 16);
}

// Writes a size as 8 binary bytes.
// 0x00415210
BOOL CRegistry::SetSize(BOOL machine, LPCSTR name, SIZE value)
{
    return RegSetWithFallback(m_hMachine, m_hUser, machine, name, REG_BINARY,
                              (const BYTE*)&value, 8);
}
