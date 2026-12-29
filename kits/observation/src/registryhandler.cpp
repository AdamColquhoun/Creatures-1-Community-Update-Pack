// ---- Overview (plain English) ----
// CRegistryHandler: a small helper for the Windows registry, shared by all the Creatures 1 kits.
// Open / OpenUser build the key name "SOFTWARE\<company>\<product>\<version>" and open it under
// HKEY_CURRENT_USER (per user, writable, created if missing) and, for Open only, also under
// HKEY_LOCAL_MACHINE (machine-wide, read-only). The accessors then read or write strings, integers
// and points in one of the two keys (machine = TRUE picks HKLM). The Get* calls write the default
// back when a value is missing. In the Observation Kit: the game folder (HKLM "...\Creatures 1\1.0"
// "Main Directory"), the toolbar entry "Tool6" (HKCU, same key) and the kit's own settings (HKCU
// "...\Creatures 1\Overview Kit\1.0").
// The long loops in OpenUser and GetString are the compiler's inlined strlen / strcpy / strcat,
// written out instruction by instruction.
// observation.exe (Creatures 1 applet "Observation Kit") registry settings (reconstruction; tick 1-3 scaffold (queue 2); the same source as
// Funeral Kit's, Injector's, Score Kit's and Hatchery's, ported from applets/funeralkit src/registryhandler.cpp minus its 4 CString-name
// members; the reference bodies are refs/registry/ref.cpp). Class declaration: src/registryhandler.h.
// Expanded from IMPLEMENT_DYNAMIC(CRegistryHandler, CObject) (MFC 4.0, _AFXDLL).
// Compiler-generated, not reconstructed as source: 0x00404390 scalar deleting destructor, 0x00404300 the AFX_CLASSINIT
// initializer (static object below, 0x0040a500; thunk 0x004042f0), EH funclets 0x00404380 / 0x0040444e (the implicit CObject::~CObject,
// the app file's inline copy 0x004021a0), the inline strcpy / strcat / strlen (rep movs / scas).
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "registryhandler.h"

static char* DupRegString(LPCSTR s)
{
    size_t len = strlen(s);
    char* copy = new char[len + 1];
    if (copy != NULL)
        memcpy(copy, s, len + 1);
    return copy;
}

// RE_CLASS(CRegistryHandler)
// RE_HOOK(GetRuntimeClass, 0x00404310)
// RE_HOOK(CRegistryHandler, 0x00404320)
// RE_HOOK(~CRegistryHandler, 0x004043b0)
// RE_HOOK(Open, 0x00404460)
// RE_HOOK(OpenUser, 0x004046e0)
// RE_HOOK(Query, 0x00404950)
// RE_HOOK(QueryInt, 0x004049b0)
// RE_HOOK(QueryPoint, 0x004049e0)
// RE_HOOK(GetString, 0x00404a10)
// RE_HOOK(GetInt, 0x00404a80)
// RE_HOOK(GetPoint, 0x00404ac0)
// RE_HOOK(SetString, 0x00404b10)
// RE_HOOK(SetInt, 0x00404b60)
// RE_HOOK(SetPoint, 0x00404ba0)

// MFC plumbing (IMPLEMENT_DYNAMIC): base class and run-time class record.
static CRuntimeClass* __stdcall CRegistryHandler_GetBaseClass()  // 0x004042e0
{
    return RUNTIME_CLASS(CObject);
}

const CRuntimeClass CRegistryHandler::classCRegistryHandler = {
    "CRegistryHandler", sizeof(CRegistryHandler), 0xFFFF, NULL, &CRegistryHandler_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_CRegistryHandler(RUNTIME_CLASS(CRegistryHandler));

// MFC run-time type information: says "I am a CRegistryHandler".
// 0x00404310
CRuntimeClass* CRegistryHandler::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CRegistryHandler::classCRegistryHandler;
}

// Constructor: not open, no names.
// 0x00404320
CRegistryHandler::CRegistryHandler()
{
    m_valid = FALSE;
    m_company = NULL;
    m_product = NULL;
    m_version = NULL;
    m_hMachine = NULL;
    m_hUser = NULL;
}

// Destructor: closes both keys and frees the name copies.
// 0x004043b0
CRegistryHandler::~CRegistryHandler()
{
    // R-OBS-08: key handles are initialized to NULL and only closed when non-NULL.
    if (m_hMachine != NULL) {
        RegCloseKey(m_hMachine);
        m_hMachine = NULL;
    }
    if (m_hUser != NULL) {
        RegCloseKey(m_hUser);
        m_hUser = NULL;
    }
    if (m_company != NULL) {
        delete[] m_company;
        m_company = NULL;
    }
    if (m_product != NULL) {
        delete[] m_product;
        m_product = NULL;
    }
    if (m_version != NULL) {
        delete[] m_version;
        m_version = NULL;
    }
}

// Opens SOFTWARE\company\product\version in both hives (HKCU created if missing, HKLM tried with
// KEY_ALL_ACCESS then KEY_READ). TRUE only if both worked.
// 0x00404460
BOOL CRegistryHandler::Open(LPCSTR company, LPCSTR product, LPCSTR version)
{
    if (company == NULL || product == NULL || version == NULL)
        return FALSE;

    if (m_hMachine != NULL) {
        RegCloseKey(m_hMachine);
        m_hMachine = NULL;
    }
    if (m_hUser != NULL) {
        RegCloseKey(m_hUser);
        m_hUser = NULL;
    }
    if (m_company != NULL) {
        delete[] m_company;
        m_company = NULL;
    }
    if (m_product != NULL) {
        delete[] m_product;
        m_product = NULL;
    }
    if (m_version != NULL) {
        delete[] m_version;
        m_version = NULL;
    }
    m_valid = FALSE;

    m_company = DupRegString(company);
    m_product = DupRegString(product);
    m_version = DupRegString(version);

    if (m_company != NULL && m_product != NULL && m_version != NULL) {
        char key[128];
        int n = _snprintf(key, sizeof(key), "SOFTWARE\\%s\\%s\\%s", m_company, m_product, m_version);
        if (n < 0 || n >= (int)sizeof(key))
            return FALSE;
        key[sizeof(key) - 1] = '\0';

        DWORD disposition;
        if (RegCreateKeyExA(HKEY_CURRENT_USER, key, 0, (LPSTR)"", REG_OPTION_NON_VOLATILE,
                            KEY_ALL_ACCESS, NULL, &m_hUser, &disposition) == ERROR_SUCCESS) {
            LONG res = RegOpenKeyExA(HKEY_LOCAL_MACHINE, key, 0, KEY_ALL_ACCESS, &m_hMachine);
            if (res != ERROR_SUCCESS) {
                res = RegOpenKeyExA(HKEY_LOCAL_MACHINE, key, 0, KEY_READ, &m_hMachine);
            }
            if (res == ERROR_SUCCESS) {
                m_valid = TRUE;
                return TRUE;
            }
            RegCloseKey(m_hUser);
            m_hUser = NULL;
        }
    }
    return FALSE;
}

// Like Open, but only the per-user (HKCU) key, created if missing. Used for the kit's own settings.
// 0x004046e0
BOOL CRegistryHandler::OpenUser(LPCSTR company, LPCSTR product, LPCSTR version)
{
    if (company == NULL || product == NULL || version == NULL)
        return FALSE;

    if (m_hMachine != NULL) {
        RegCloseKey(m_hMachine);
        m_hMachine = NULL;
    }
    if (m_hUser != NULL) {
        RegCloseKey(m_hUser);
        m_hUser = NULL;
    }
    if (m_company != NULL) {
        delete[] m_company;
        m_company = NULL;
    }
    if (m_product != NULL) {
        delete[] m_product;
        m_product = NULL;
    }
    if (m_version != NULL) {
        delete[] m_version;
        m_version = NULL;
    }
    m_valid = FALSE;

    m_company = DupRegString(company);
    m_product = DupRegString(product);
    m_version = DupRegString(version);

    if (m_company != NULL && m_product != NULL && m_version != NULL) {
        char key[128];
        int n = _snprintf(key, sizeof(key), "SOFTWARE\\%s\\%s\\%s", m_company, m_product, m_version);
        if (n < 0 || n >= (int)sizeof(key))
            return FALSE;
        key[sizeof(key) - 1] = '\0';

        DWORD disposition;
        if (RegCreateKeyExA(HKEY_CURRENT_USER, key, 0, (LPSTR)"", REG_OPTION_NON_VOLATILE,
                            KEY_ALL_ACCESS, NULL, &m_hUser, &disposition) == ERROR_SUCCESS) {
            m_valid = TRUE;
            return TRUE;
        }
    }
    return FALSE;
}

// Reads a raw value of at most size bytes from the chosen key; TRUE on success.
// 0x00404950
BOOL CRegistryHandler::Query(BOOL machine, LPCSTR name, BYTE* data, DWORD size)
{
    if (!m_valid || name == NULL || data == NULL) {
        return FALSE;
    }
    DWORD cb = size;
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL) {
        return FALSE;
    }
    DWORD type;
    return RegQueryValueExA(key, name, NULL, &type, data, &cb) == ERROR_SUCCESS;
}

// Reads a 4-byte integer value.
// 0x004049b0
BOOL CRegistryHandler::QueryInt(BOOL machine, LPCSTR name, int* value)
{
    if (!m_valid || value == NULL) {
        return FALSE;
    }
    return Query(machine, name, (BYTE*)value, 4);
}

// Reads an 8-byte point value (x, y).
// 0x004049e0
BOOL CRegistryHandler::QueryPoint(BOOL machine, LPCSTR name, POINT* value)
{
    if (!m_valid || value == NULL) {
        return FALSE;
    }
    return Query(machine, name, (BYTE*)value, 8);
}

// Reads a string value into buffer; if it is missing (and not ERROR_MORE_DATA), writes def into
// the registry (HKCU only) and copies def safely into buffer (R-OBS-21).
// 0x00404a10
void CRegistryHandler::GetString(BOOL machine, LPCSTR name, char* buffer, DWORD size, LPCSTR def)
{
    if (!m_valid || name == NULL || buffer == NULL || size == 0 || def == NULL) {
        return;
    }
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL) {
        return;
    }
    DWORD cb = size;
    DWORD type = 0;
    LONG res = RegQueryValueExA(key, name, NULL, &type, (BYTE*)buffer, &cb);
    if (res == ERROR_SUCCESS || res == ERROR_MORE_DATA) {
        // R-OBS-21: do not overwrite a longer existing registry value with the default.
        buffer[size - 1] = '\0';
        return;
    }
    if (!machine) {
        SetString(machine, name, def);
    }
    lstrcpynA(buffer, def, (int)size);
}

// Reads an integer; if missing, stores def in the registry and in *value.
// 0x00404a80
void CRegistryHandler::GetInt(BOOL machine, LPCSTR name, int* value, int def)
{
    if (m_valid && value != NULL) {
        if (!QueryInt(machine, name, value)) {
            if (!machine)
                SetInt(machine, name, def);
            *value = def;
        }
    }
}

// Reads a point; if missing, stores *def in the registry and in *value.
// 0x00404ac0
void CRegistryHandler::GetPoint(BOOL machine, LPCSTR name, POINT* value, const POINT* def)
{
    if (m_valid && value != NULL && def != NULL) {
        if (!QueryPoint(machine, name, value)) {
            if (!machine)
                SetPoint(machine, name, def);
            *value = *def;
        }
    }
}

// Writes a string value (REG_SZ, length including the terminating zero).
// 0x00404b10
BOOL CRegistryHandler::SetString(BOOL machine, LPCSTR name, LPCSTR value)
{
    if (!m_valid || name == NULL || value == NULL) {
        return FALSE;
    }
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL) {
        return FALSE;
    }
    DWORD count = (DWORD)strlen(value) + 1;
    return RegSetValueExA(key, name, 0, REG_SZ, (const BYTE*)value, count) == ERROR_SUCCESS;
}

// Writes a 4-byte integer value (REG_DWORD).
// 0x00404b60
BOOL CRegistryHandler::SetInt(BOOL machine, LPCSTR name, int value)
{
    if (!m_valid || name == NULL) {
        return FALSE;
    }
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL) {
        return FALSE;
    }
    return RegSetValueExA(key, name, 0, REG_DWORD, (const BYTE*)&value, 4) == ERROR_SUCCESS;
}

// Writes a point as 8 raw bytes (REG_BINARY).
// 0x00404ba0
BOOL CRegistryHandler::SetPoint(BOOL machine, LPCSTR name, const POINT* value)
{
    if (!m_valid || name == NULL || value == NULL) {
        return FALSE;
    }
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL) {
        return FALSE;
    }
    return RegSetValueExA(key, name, 0, REG_BINARY, (const BYTE*)value, 8) == ERROR_SUCCESS;
}
