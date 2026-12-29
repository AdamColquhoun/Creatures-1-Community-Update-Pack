// ---- Overview (plain English) ----
// Reads and writes settings in the Windows registry under SOFTWARE\<company>\<product>\<version>.
// Open uses both the per-user (HKEY_CURRENT_USER, created if missing) and the machine-wide
// (HKEY_LOCAL_MACHINE, read-only) key; OpenUser only the per-user one. The Get functions write the
// default value back when a setting is missing, so the registry fills itself in on first run.
// ScoreKit.exe ("Score Kit.exe", Creatures 1 applet) registry settings (reconstruction; the same source as Hatchery's,
// plus QueryInt / GetInt / SetInt). Class declaration: src/registryhandler.h.
// Expanded from IMPLEMENT_DYNAMIC(CRegistryHandler, CObject) (MFC 4.0, _AFXDLL).
// Compiler-generated, not reconstructed as source: 0x00405050 scalar deleting destructor, 0x00404fc0 the AFX_CLASSINIT
// initializer (static object below; thunk 0x00404fb0), EH funclets 0x00405040 / 0x0040510e (the implicit CObject::~CObject
// 0x00401300), the inline strcpy / strcat / strlen (rep movs / scas).
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "registryhandler.h"

// RE_CLASS(CRegistryHandler)
// RE_HOOK(GetRuntimeClass, 0x00404fd0)
// RE_HOOK(CRegistryHandler, 0x00404fe0)
// RE_HOOK(~CRegistryHandler, 0x00405070)
// RE_HOOK(Open, 0x00405120)
// RE_HOOK(OpenUser, 0x004053a0)
// RE_HOOK(Query, 0x00405610)
// RE_HOOK(QueryInt, 0x00405670)
// RE_HOOK(QueryPoint, 0x004056a0)
// RE_HOOK(GetString, 0x004056d0)
// RE_HOOK(GetInt, 0x00405740)
// RE_HOOK(GetPoint, 0x00405780)
// RE_HOOK(SetString, 0x004057d0)
// RE_HOOK(SetInt, 0x00405820)
// RE_HOOK(SetPoint, 0x00405860)

// MFC run-time type info: the base class of CRegistryHandler is CObject.
static CRuntimeClass* __stdcall CRegistryHandler_GetBaseClass()  // 0x00404fa0
{
    return RUNTIME_CLASS(CObject);
}

const CRuntimeClass CRegistryHandler::classCRegistryHandler = {
    "CRegistryHandler", sizeof(CRegistryHandler), 0xFFFF, NULL, &CRegistryHandler_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_CRegistryHandler(RUNTIME_CLASS(CRegistryHandler));

// Returns the class descriptor above.
// 0x00404fd0
CRuntimeClass* CRegistryHandler::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CRegistryHandler::classCRegistryHandler;
}

// Constructor: not open yet. The two key handles are left unset.
// 0x00404fe0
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
// 0x00405070
CRegistryHandler::~CRegistryHandler()
{
    if (m_hMachine != NULL) {
        RegCloseKey(m_hMachine);
        m_hMachine = NULL;
    }
    if (m_hUser != NULL) {
        RegCloseKey(m_hUser);
        m_hUser = NULL;
    }
    if (m_company != NULL) {
        ::operator delete(m_company);
        m_company = NULL;
    }
    if (m_product != NULL) {
        ::operator delete(m_product);
        m_product = NULL;
    }
    if (m_version != NULL) {
        ::operator delete(m_version);
        m_version = NULL;
    }
    m_valid = FALSE;
}

// Opens the key under HKCU (creating it if needed, full access) and under HKLM (KEY_ALL_ACCESS, falling
// back to KEY_READ). Succeeds if either key opens (so a missing HKLM key no longer hides HKCU).
// 0x00405120
BOOL CRegistryHandler::Open(LPCSTR company, LPCSTR product, LPCSTR version)
{
    if (m_hMachine != NULL) {
        RegCloseKey(m_hMachine);
        m_hMachine = NULL;
    }
    if (m_hUser != NULL) {
        RegCloseKey(m_hUser);
        m_hUser = NULL;
    }
    if (m_company != NULL) {
        ::operator delete(m_company);
        m_company = NULL;
    }
    if (m_product != NULL) {
        ::operator delete(m_product);
        m_product = NULL;
    }
    if (m_version != NULL) {
        ::operator delete(m_version);
        m_version = NULL;
    }
    m_valid = FALSE;

    if (company == NULL || product == NULL || version == NULL) {
        return FALSE;
    }

    size_t cLen = strlen(company) + 1;
    size_t pLen = strlen(product) + 1;
    size_t vLen = strlen(version) + 1;
    m_company = new char[cLen];
    m_product = new char[pLen];
    m_version = new char[vLen];
    if (m_company == NULL || m_product == NULL || m_version == NULL) {
        return FALSE;
    }
    memcpy(m_company, company, cLen);
    memcpy(m_product, product, pLen);
    memcpy(m_version, version, vLen);

    char key[MAX_PATH];
    int n = _snprintf(key, sizeof(key), "SOFTWARE\\%s\\%s\\%s", m_company, m_product, m_version);
    if (n < 0 || n >= (int)sizeof(key)) {
        key[sizeof(key) - 1] = '\0';
        return FALSE;
    }

    DWORD disposition = 0;
    BOOL hasUser = (RegCreateKeyExA(HKEY_CURRENT_USER, key, 0, (LPSTR)"", REG_OPTION_NON_VOLATILE,
                                    KEY_ALL_ACCESS, NULL, &m_hUser, &disposition) == ERROR_SUCCESS);
    if (!hasUser) {
        m_hUser = NULL;
    }

    BOOL hasMachine = (RegOpenKeyExA(HKEY_LOCAL_MACHINE, key, 0, KEY_ALL_ACCESS, &m_hMachine) == ERROR_SUCCESS);
    if (!hasMachine) {
        m_hMachine = NULL;
        hasMachine = (RegOpenKeyExA(HKEY_LOCAL_MACHINE, key, 0, KEY_READ, &m_hMachine) == ERROR_SUCCESS);
        if (!hasMachine) {
            m_hMachine = NULL;
        }
    }

    if (hasUser || hasMachine) {
        m_valid = TRUE;
        return TRUE;
    }
    return FALSE;
}

// Like Open, but only the per-user key (the kit's own settings, "Creatures 1\Score Kit\1.0").
// 0x004053a0
BOOL CRegistryHandler::OpenUser(LPCSTR company, LPCSTR product, LPCSTR version)
{
    if (m_hMachine != NULL) {
        RegCloseKey(m_hMachine);
        m_hMachine = NULL;
    }
    if (m_hUser != NULL) {
        RegCloseKey(m_hUser);
        m_hUser = NULL;
    }
    if (m_company != NULL) {
        ::operator delete(m_company);
        m_company = NULL;
    }
    if (m_product != NULL) {
        ::operator delete(m_product);
        m_product = NULL;
    }
    if (m_version != NULL) {
        ::operator delete(m_version);
        m_version = NULL;
    }
    m_valid = FALSE;

    if (company == NULL || product == NULL || version == NULL) {
        return FALSE;
    }

    size_t cLen = strlen(company) + 1;
    size_t pLen = strlen(product) + 1;
    size_t vLen = strlen(version) + 1;
    m_company = new char[cLen];
    m_product = new char[pLen];
    m_version = new char[vLen];
    if (m_company == NULL || m_product == NULL || m_version == NULL) {
        return FALSE;
    }
    memcpy(m_company, company, cLen);
    memcpy(m_product, product, pLen);
    memcpy(m_version, version, vLen);

    char key[MAX_PATH];
    int n = _snprintf(key, sizeof(key), "SOFTWARE\\%s\\%s\\%s", m_company, m_product, m_version);
    if (n < 0 || n >= (int)sizeof(key)) {
        key[sizeof(key) - 1] = '\0';
        return FALSE;
    }

    DWORD disposition = 0;
    if (RegCreateKeyExA(HKEY_CURRENT_USER, key, 0, (LPSTR)"", REG_OPTION_NON_VOLATILE,
                        KEY_ALL_ACCESS, NULL, &m_hUser, &disposition) == ERROR_SUCCESS) {
        m_valid = TRUE;
        return TRUE;
    }
    m_hUser = NULL;
    return FALSE;
}

// Reads a raw value of up to `size` bytes from the HKLM (machine nonzero) or HKCU key. The value's type is
// not checked.
// 0x00405610
BOOL CRegistryHandler::Query(BOOL machine, LPCSTR name, BYTE* data, DWORD size)
{
    if (!m_valid || name == NULL || data == NULL) {
        return FALSE;
    }
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL) {
        return FALSE;
    }
    DWORD cb = size;
    DWORD type = 0;
    return RegQueryValueExA(key, name, NULL, &type, data, &cb) == ERROR_SUCCESS;
}

// Reads a 4-byte integer.
// 0x00405670
BOOL CRegistryHandler::QueryInt(BOOL machine, LPCSTR name, int* value)
{
    if (!m_valid || value == NULL) {
        return FALSE;
    }
    return Query(machine, name, (BYTE*)value, 4);
}

// Reads an 8-byte POINT (x, y).
// 0x004056a0
BOOL CRegistryHandler::QueryPoint(BOOL machine, LPCSTR name, POINT* value)
{
    if (!m_valid || value == NULL) {
        return FALSE;
    }
    return Query(machine, name, (BYTE*)value, 8);
}

// Reads a string; if missing, writes the default to the registry and copies it into buffer.
// On ERROR_MORE_DATA the stored registry value is NOT overwritten; a truncated prefix is returned.
// 0x004056d0
void CRegistryHandler::GetString(BOOL machine, LPCSTR name, char* buffer, DWORD size, LPCSTR def)
{
    if (buffer == NULL || size == 0) {
        return;
    }
    if (!m_valid) {
        return;
    }
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key != NULL && name != NULL) {
        DWORD cb = size;
        DWORD type = 0;
        LONG err = RegQueryValueExA(key, name, NULL, &type, (BYTE*)buffer, &cb);
        if (err == ERROR_SUCCESS) {
            buffer[size - 1] = '\0';
            return;
        }
        if (err == ERROR_MORE_DATA) {
            if (cb > size && cb <= 65536) {
                char* tmp = new char[cb];
                if (tmp != NULL) {
                    DWORD cb2 = cb;
                    if (RegQueryValueExA(key, name, NULL, &type, (BYTE*)tmp, &cb2) == ERROR_SUCCESS) {
                        tmp[cb - 1] = '\0';
                        lstrcpynA(buffer, tmp, (int)size);
                        ::operator delete(tmp);
                        return;
                    }
                    ::operator delete(tmp);
                }
            }
            if (def != NULL)
                lstrcpynA(buffer, def, (int)size);
            else
                buffer[0] = '\0';
            return;
        }
    }
    if (def != NULL) {
        SetString(machine, name, def);
        lstrcpynA(buffer, def, (int)size);
    } else {
        buffer[0] = '\0';
    }
}

// Reads an integer; if missing, writes and returns the default.
// 0x00405740
void CRegistryHandler::GetInt(BOOL machine, LPCSTR name, int* value, int def)
{
    if (m_valid && value != NULL) {
        if (!QueryInt(machine, name, value)) {
            SetInt(machine, name, def);
            *value = def;
        }
    }
}

// Reads a POINT; if missing, writes and returns the default.
// 0x00405780
void CRegistryHandler::GetPoint(BOOL machine, LPCSTR name, POINT* value, const POINT* def)
{
    if (m_valid && value != NULL && def != NULL) {
        if (!QueryPoint(machine, name, value)) {
            SetPoint(machine, name, def);
            *value = *def;
        }
    }
}

// Writes a string value (REG_SZ).
// 0x004057d0
BOOL CRegistryHandler::SetString(BOOL machine, LPCSTR name, LPCSTR value)
{
    if (!m_valid || name == NULL || value == NULL)
        return FALSE;
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL)
        return FALSE;
    return RegSetValueExA(key, name, 0, REG_SZ, (const BYTE*)value, (DWORD)strlen(value) + 1) == ERROR_SUCCESS;
}

// Writes a 4-byte integer (REG_DWORD).
// 0x00405820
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

// Writes an 8-byte POINT as binary data.
// 0x00405860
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
