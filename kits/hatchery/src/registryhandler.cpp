// ---- Overview (plain English) ----
// Reads and writes settings in the Windows registry under SOFTWARE\<company>\<product>\<version>.
// Open uses both the per-user key (HKEY_CURRENT_USER, created if missing) and the machine-wide key
// (HKEY_LOCAL_MACHINE, read-only, written by the game's installer); OpenUser only the per-user one.
// The Get functions write the default back when a setting is missing. Much of OpenUser, GetString and
// SetString is the compiler's inlined strlen / strcpy / strcat, written out by the reconstruction.
// Hatchery.exe (Creatures 1 applet) registry settings (reconstruction). Class declaration: src/registryhandler.h.
// Expanded from IMPLEMENT_DYNAMIC(CRegistryHandler, CObject) (MFC 4.0, _AFXDLL).
// Compiler-generated, not reconstructed as source: 0x00405820 scalar deleting destructor, 0x00405790 the AFX_CLASSINIT
// initializer (static object below), EH funclets 0x00405810 / 0x004058de (the implicit CObject::~CObject 0x00402880),
// the inline strcpy / strcat / strlen (rep movs / scas).
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "registryhandler.h"

// RE_CLASS(CRegistryHandler)
// RE_HOOK(GetRuntimeClass, 0x004057a0)
// RE_HOOK(CRegistryHandler, 0x004057b0)
// RE_HOOK(~CRegistryHandler, 0x00405840)
// RE_HOOK(Open, 0x004058f0)
// RE_HOOK(OpenUser, 0x00405b70)
// RE_HOOK(Query, 0x00405de0)
// RE_HOOK(QueryPoint, 0x00405e40)
// RE_HOOK(GetString, 0x00405e70)
// RE_HOOK(GetPoint, 0x00405ee0)
// RE_HOOK(SetString, 0x00405f30)
// RE_HOOK(SetPoint, 0x00405f80)

// MFC run-time type info: the base class of CRegistryHandler is CObject.
static CRuntimeClass* __stdcall CRegistryHandler_GetBaseClass()  // 0x00405770
{
    return RUNTIME_CLASS(CObject);
}

const CRuntimeClass CRegistryHandler::classCRegistryHandler = {
    "CRegistryHandler", sizeof(CRegistryHandler), 0xFFFF, NULL, &CRegistryHandler_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_CRegistryHandler(RUNTIME_CLASS(CRegistryHandler));

// Returns the class descriptor above.
// 0x004057a0
CRuntimeClass* CRegistryHandler::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CRegistryHandler::classCRegistryHandler;
}

// Constructor: not open yet. The key handles are left unset.
// 0x004057b0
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
// 0x00405840
CRegistryHandler::~CRegistryHandler()
{
    // Fixed R-HAT-22: m_hMachine and m_hUser are initialised to NULL and guarded before RegCloseKey.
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

static char* DupRegistryString(LPCSTR s)
{
    size_t len = strlen(s);
    char* copy = new char[len + 1];
    if (copy != NULL) {
        memcpy(copy, s, len + 1);
    }
    return copy;
}

// Opens the key under HKCU (created if needed, full access) and under HKLM (tries KEY_ALL_ACCESS, then KEY_READ).
// Used for the game's key "Gameware Development\Creatures 1\1.0".
// 0x004058f0
BOOL CRegistryHandler::Open(LPCSTR company, LPCSTR product, LPCSTR version)
{
    if (company == NULL || product == NULL || version == NULL) {
        return FALSE;
    }

    if (m_hMachine != NULL) {
        RegCloseKey(m_hMachine);
        m_hMachine = NULL;
    }
    if (m_hUser != NULL) {
        RegCloseKey(m_hUser);
        m_hUser = NULL;
    }
    m_valid = FALSE;

    delete[] m_company;
    delete[] m_product;
    delete[] m_version;
    m_company = DupRegistryString(company);
    m_product = DupRegistryString(product);
    m_version = DupRegistryString(version);

    if (m_company != NULL && m_product != NULL && m_version != NULL) {
        char key[256];
        int n = _snprintf(key, sizeof(key), "SOFTWARE\\%s\\%s\\%s", m_company, m_product, m_version);
        if (n < 0 || n >= (int)sizeof(key)) {
            return FALSE;
        }
        key[sizeof(key) - 1] = '\0';

        DWORD disposition = 0;
        LONG userRes = RegCreateKeyExA(HKEY_CURRENT_USER, key, 0, (LPSTR)"", REG_OPTION_NON_VOLATILE,
                                       KEY_ALL_ACCESS, NULL, &m_hUser, &disposition);
        if (userRes != ERROR_SUCCESS) {
            m_hUser = NULL;
        }

        // Fixed R-HAT-23: try KEY_ALL_ACCESS then KEY_READ for HKLM, and do not fail Open if only HKLM is missing.
        LONG machineRes = RegOpenKeyExA(HKEY_LOCAL_MACHINE, key, 0, KEY_ALL_ACCESS, &m_hMachine);
        if (machineRes != ERROR_SUCCESS) {
            machineRes = RegOpenKeyExA(HKEY_LOCAL_MACHINE, key, 0, KEY_READ, &m_hMachine);
        }
        if (machineRes != ERROR_SUCCESS) {
            m_hMachine = NULL;
        }

        if (m_hUser != NULL || m_hMachine != NULL) {
            m_valid = TRUE;
            return TRUE;
        }
    }
    return FALSE;
}

// Like Open but only the per-user key; used for the Hatchery's own key
// "Creatures 1\Hatchery\1.0" (window position, egg set).
// 0x00405b70
BOOL CRegistryHandler::OpenUser(LPCSTR company, LPCSTR product, LPCSTR version)
{
    if (company == NULL || product == NULL || version == NULL) {
        return FALSE;
    }

    if (m_hMachine != NULL) {
        RegCloseKey(m_hMachine);
        m_hMachine = NULL;
    }
    if (m_hUser != NULL) {
        RegCloseKey(m_hUser);
        m_hUser = NULL;
    }
    m_valid = FALSE;

    delete[] m_company;
    delete[] m_product;
    delete[] m_version;
    m_company = DupRegistryString(company);
    m_product = DupRegistryString(product);
    m_version = DupRegistryString(version);

    if (m_company != NULL && m_product != NULL && m_version != NULL) {
        char key[256];
        int n = _snprintf(key, sizeof(key), "SOFTWARE\\%s\\%s\\%s", m_company, m_product, m_version);
        if (n < 0 || n >= (int)sizeof(key)) {
            return FALSE;
        }
        key[sizeof(key) - 1] = '\0';

        DWORD disposition = 0;
        if (RegCreateKeyExA(HKEY_CURRENT_USER, key, 0, (LPSTR)"", REG_OPTION_NON_VOLATILE,
                            KEY_ALL_ACCESS, NULL, &m_hUser, &disposition) == ERROR_SUCCESS) {
            m_valid = TRUE;
            return TRUE;
        }
        m_hUser = NULL;
    }
    return FALSE;
}

// Reads a raw value of up to `size` bytes from HKLM (machine nonzero) or HKCU. The type is not checked.
// 0x00405de0
BOOL CRegistryHandler::Query(BOOL machine, LPCSTR name, BYTE* data, DWORD size)
{
    if (!m_valid || data == NULL) {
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

// Reads an 8-byte POINT (x, y).
// 0x00405e40
BOOL CRegistryHandler::QueryPoint(BOOL machine, LPCSTR name, POINT* value)
{
    if (!m_valid || value == NULL) {
        return FALSE;
    }
    return Query(machine, name, (BYTE*)value, 8);
}

// Reads a string; if it is missing, writes the default to the registry and copies the default into the buffer.
// Fixed R-HAT-24: do not overwrite the registry value when RegQueryValueExA returns ERROR_MORE_DATA.
// 0x00405e70
void CRegistryHandler::GetString(BOOL machine, LPCSTR name, char* buffer, DWORD size, LPCSTR def)
{
    if (buffer == NULL || size == 0 || m_valid == 0) {
        return;
    }

    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL) {
        if (def != NULL) {
            lstrcpynA(buffer, def, (int)size);
        } else {
            buffer[0] = '\0';
        }
        return;
    }

    buffer[0] = '\0';
    DWORD cb = size;
    DWORD type = 0;
    LONG result = RegQueryValueExA(key, name, NULL, &type, (BYTE*)buffer, &cb);
    if (result == ERROR_SUCCESS || result == ERROR_MORE_DATA) {
        buffer[size - 1] = '\0';
        return;
    }

    if (def != NULL) {
        SetString(machine, name, def);
        lstrcpynA(buffer, def, (int)size);
    } else {
        buffer[0] = '\0';
    }
}

// Reads a POINT; if missing, writes and returns the default.
// 0x00405ee0
void CRegistryHandler::GetPoint(BOOL machine, LPCSTR name, POINT* value, const POINT* def)
{
    if (m_valid == 0 || value == NULL || def == NULL) {
        return;
    }
    if (!QueryPoint(machine, name, value)) {
        SetPoint(machine, name, def);
        *value = *def;
    }
}

// Writes a string value (REG_SZ), length including the terminator.
// 0x00405f30
BOOL CRegistryHandler::SetString(BOOL machine, LPCSTR name, LPCSTR value)
{
    if (m_valid == 0 || value == NULL) {
        return FALSE;
    }
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL) {
        return FALSE;
    }
    DWORD len = (DWORD)strlen(value) + 1;
    LONG result = RegSetValueExA(key, name, 0, REG_SZ, (const BYTE*)value, len);
    return result == ERROR_SUCCESS;
}

// Writes an 8-byte POINT as binary data.
// 0x00405f80
BOOL CRegistryHandler::SetPoint(BOOL machine, LPCSTR name, const POINT* value)
{
    if (!m_valid || value == NULL) {
        return FALSE;
    }
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL) {
        return FALSE;
    }
    return RegSetValueExA(key, name, 0, REG_BINARY, (const BYTE*)value, 8) == ERROR_SUCCESS;
}

