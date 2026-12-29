// ---- Overview (plain English) ----
// CRegistryHandler: a small helper for the Windows registry. Open / OpenUser build the key name
// "SOFTWARE\<company>\<product>\<version>" and open it under HKEY_CURRENT_USER (per user, writable)
// and, for Open, also under HKEY_LOCAL_MACHINE (machine-wide, read-only). The accessors then read or
// write strings, integers and points in one of the two keys (machine = TRUE picks HKLM). The Get*
// calls write the default value back when a value is missing. Used for the game's install folder and
// palette folder (HKLM ...\Creatures 1\1.0), the kit's toolbar registration (Tool7) and the kit's own
// window settings (HKCU ...\Creatures 1\Injector Kit\1.0).
// The long loops in Open / OpenUser are the compiler's inlined strlen / strcpy / strcat, written out
// instruction by instruction: copy the three names, then build the key name.
// Injector.exe (Creatures 1 applet "Object Injector") registry settings (reconstruction; the same source as Score Kit's and
// Hatchery's, ported from applets/scorekit src/registryhandler.cpp, re-keyed). Class declaration: src/registryhandler.h.
// Expanded from IMPLEMENT_DYNAMIC(CRegistryHandler, CObject) (MFC 4.0, _AFXDLL).
// Compiler-generated, not reconstructed as source: 0x00405920 scalar deleting destructor, 0x00405890 the AFX_CLASSINIT
// initializer (static object below; thunk 0x00405880), EH funclets 0x00405910 / 0x004059de (the implicit CObject::~CObject
// 0x00401340), the inline strcpy / strcat / strlen (rep movs / scas).
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "registryhandler.h"

static char* DupRegString(LPCSTR src)
{
    if (src == NULL) {
        return NULL;
    }
    size_t len = strlen(src) + 1;
    char* copy = new char[len];
    if (copy != NULL) {
        memcpy(copy, src, len);
    }
    return copy;
}

// RE_CLASS(CRegistryHandler)
// RE_HOOK(GetRuntimeClass, 0x004058a0)
// RE_HOOK(CRegistryHandler, 0x004058b0)
// RE_HOOK(~CRegistryHandler, 0x00405940)
// RE_HOOK(Open, 0x004059f0)
// RE_HOOK(OpenUser, 0x00405c70)
// RE_HOOK(Query, 0x00405ee0)
// RE_HOOK(QueryInt, 0x00405f40)
// RE_HOOK(QueryPoint, 0x00405f70)
// RE_HOOK(GetString, 0x00405fa0)
// RE_HOOK(GetInt, 0x00406010)
// RE_HOOK(GetPoint, 0x00406050)
// RE_HOOK(SetString, 0x004060a0)
// RE_HOOK(SetInt, 0x004060f0)
// RE_HOOK(SetPoint, 0x00406130)

// MFC plumbing (IMPLEMENT_DYNAMIC): base class and run-time class record.
static CRuntimeClass* __stdcall CRegistryHandler_GetBaseClass()  // 0x00405870
{
    return RUNTIME_CLASS(CObject);
}

const CRuntimeClass CRegistryHandler::classCRegistryHandler = {
    "CRegistryHandler", sizeof(CRegistryHandler), 0xFFFF, NULL, &CRegistryHandler_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_CRegistryHandler(RUNTIME_CLASS(CRegistryHandler));

// MFC run-time type information: says "I am a CRegistryHandler".
// 0x004058a0
CRuntimeClass* CRegistryHandler::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CRegistryHandler::classCRegistryHandler;
}

// Constructor: not open, no names.
// 0x004058b0
CRegistryHandler::CRegistryHandler()
{
    m_valid = FALSE;    // +0x04
    m_company = NULL;   // +0x08
    m_product = NULL;   // +0x0c
    m_version = NULL;   // +0x10
    // R-INJ-32: initialise registry handles to NULL so destructor never closes garbage.
    m_hMachine = NULL;  // +0x14
    m_hUser = NULL;     // +0x18
}

// Destructor: closes both keys and frees the name copies.
// 0x00405940
CRegistryHandler::~CRegistryHandler()
{
    // R-INJ-32: guard RegCloseKey on valid non-NULL handles.
    if (m_hMachine != NULL) {
        RegCloseKey(m_hMachine);
        m_hMachine = NULL;
    }
    if (m_hUser != NULL) {
        RegCloseKey(m_hUser);
        m_hUser = NULL;
    }
    if (m_company != NULL) {    // +0x08
        delete[] m_company;
        m_company = NULL;
    }
    if (m_product != NULL) {    // +0x0c
        delete[] m_product;
        m_product = NULL;
    }
    if (m_version != NULL) {    // +0x10
        delete[] m_version;
        m_version = NULL;
    }
}

// Opens SOFTWARE\company\product\version in both hives (HKCU created if missing, HKLM read-only).
// TRUE only if both worked.
// 0x004059f0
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
    delete[] m_company;
    delete[] m_product;
    delete[] m_version;
    m_valid = FALSE;

    m_company = DupRegString(company);
    m_product = DupRegString(product);
    m_version = DupRegString(version);

    if (m_company != NULL && m_product != NULL && m_version != NULL) {
        char acKey[256];
        int written = _snprintf(acKey, sizeof(acKey), "SOFTWARE\\%s\\%s\\%s", m_company, m_product, m_version);
        acKey[sizeof(acKey) - 1] = '\0';
        if (written < 0 || (size_t)written >= sizeof(acKey)) {
            return FALSE;
        }

        DWORD disposition;
        if (RegCreateKeyExA(HKEY_CURRENT_USER, acKey, 0, (LPSTR)"", REG_OPTION_NON_VOLATILE,
                            KEY_ALL_ACCESS, NULL, &m_hUser, &disposition) == ERROR_SUCCESS) {
            if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, acKey, 0, KEY_READ, &m_hMachine) == ERROR_SUCCESS) {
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
// 0x00405c70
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
    delete[] m_company;
    delete[] m_product;
    delete[] m_version;
    m_valid = FALSE;

    m_company = DupRegString(company);
    m_product = DupRegString(product);
    m_version = DupRegString(version);

    if (m_company != NULL && m_product != NULL && m_version != NULL) {
        char key[256];
        int written = _snprintf(key, sizeof(key), "SOFTWARE\\%s\\%s\\%s", m_company, m_product, m_version);
        key[sizeof(key) - 1] = '\0';
        if (written < 0 || (size_t)written >= sizeof(key)) {
            return FALSE;
        }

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
// 0x00405ee0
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
    DWORD type;
    LONG result = RegQueryValueExA(key, name, NULL, &type, data, &cb);
    return result == ERROR_SUCCESS;
}

// Reads a 4-byte integer value.
// 0x00405f40
BOOL CRegistryHandler::QueryInt(BOOL machine, LPCSTR name, int* value)
{
    if (!m_valid || value == NULL) {
        return FALSE;
    }
    return Query(machine, name, (BYTE*)value, 4);
}

// Reads an 8-byte point value (x, y).
// 0x00405f70
BOOL CRegistryHandler::QueryPoint(BOOL machine, LPCSTR name, POINT* value)
{
    if (!m_valid || value == NULL) {
        return FALSE;
    }
    return Query(machine, name, (BYTE*)value, 8);
}

// Reads a string value into buffer; if it is missing, writes def into the registry and into buffer.
// 0x00405fa0
void CRegistryHandler::GetString(BOOL machine, LPCSTR name, char* buffer, DWORD size, LPCSTR def)
{
    if (buffer == NULL || size == 0) {
        return;
    }
    if (!m_valid || name == NULL) {
        return;
    }
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL) {
        return;
    }
    DWORD cb = size;
    DWORD type = 0;
    LONG result = RegQueryValueExA(key, name, NULL, &type, (BYTE*)buffer, &cb);
    if (result == ERROR_SUCCESS) {
        buffer[size - 1] = '\0';
        return;
    }
    // R-INJ-33: do NOT overwrite an existing registry value with def on ERROR_MORE_DATA.
    if (result == ERROR_MORE_DATA) {
        buffer[size - 1] = '\0';
        return;
    }
    LPCSTR fallback = (def != NULL) ? def : "";
    if (!machine) {
        SetString(machine, name, fallback);
    }
    lstrcpynA(buffer, fallback, (int)size);
}

// Reads an integer; if missing, stores def in the registry and in *value.
// 0x00406010
void CRegistryHandler::GetInt(BOOL machine, LPCSTR name, int* value, int def)
{
    if (m_valid && value != NULL) {
        if (!QueryInt(machine, name, value)) {
            SetInt(machine, name, def);
            *value = def;
        }
    }
}

// Reads a point; if missing, stores *def in the registry and in *value.
// 0x00406050
void CRegistryHandler::GetPoint(BOOL machine, LPCSTR name, POINT* value, const POINT* def)
{
    if (m_valid && value != NULL && def != NULL) {
        if (!QueryPoint(machine, name, value)) {
            SetPoint(machine, name, def);
            *value = *def;
        }
    }
}

// Writes a string value (REG_SZ, length including the terminating zero).
// 0x004060a0
BOOL CRegistryHandler::SetString(BOOL machine, LPCSTR name, LPCSTR value)
{
    if (!m_valid || name == NULL || value == NULL) {
        return FALSE;
    }
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL) {
        return FALSE;
    }
    DWORD len = (DWORD)(strlen(value) + 1);
    return RegSetValueExA(key, name, 0, REG_SZ, (const BYTE*)value, len) == ERROR_SUCCESS;
}

// Writes a 4-byte integer value (REG_DWORD).
// 0x004060f0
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
// 0x00406130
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
