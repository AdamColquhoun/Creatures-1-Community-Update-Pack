// ---- Overview (plain English) ----
// The kit's registry helper (see registryhandler.h). Open's body looks long because the compiler's
// inline string copies (strlen / strcpy / strcat done with "rep movs") are written out by hand to
// match the original machine code; it just copies the three names and builds the key path.
//
// BreedersKit.exe (Creatures 1 applet "Breeder's Kit") registry settings (reconstruction; tick 1-2 scaffold (queue 2); the same source as
// Funeral Kit's, Injector's, Score Kit's, Observation's and Hatchery's, ported from applets/observation src/registryhandler.cpp (=
// applets/funeralkit's minus its 4 CString-name members), re-keyed by hand from archive/logs/pair-registry.log; the reference bodies
// are refs/registry/ref.cpp). Class declaration: src/registryhandler.h.
// Expanded from IMPLEMENT_DYNAMIC(CRegistryHandler, CObject) (MFC 4.0, _AFXDLL).
// Compiler-generated, not reconstructed as source: 0x00407ca0 scalar deleting destructor, 0x00407c10 the AFX_CLASSINIT
// initializer (static object below, 0x00412854; thunk 0x00407c00), EH funclets 0x00407c90 / 0x00407d5e (the implicit CObject::~CObject,
// the sound file's inline copy 0x00402230), the inline strcpy / strcat / strlen (rep movs / scas).
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "registryhandler.h"

// RE_CLASS(CRegistryHandler)
// RE_HOOK(GetRuntimeClass, 0x00407c20)
// RE_HOOK(CRegistryHandler, 0x00407c30)
// RE_HOOK(~CRegistryHandler, 0x00407cc0)
// RE_HOOK(Open, 0x00407d70)
// RE_HOOK(OpenUser, 0x00407ff0)
// RE_HOOK(Query, 0x00408260)
// RE_HOOK(QueryInt, 0x004082c0)
// RE_HOOK(QueryPoint, 0x004082f0)
// RE_HOOK(GetString, 0x00408320)
// RE_HOOK(GetInt, 0x00408390)
// RE_HOOK(GetPoint, 0x004083d0)
// RE_HOOK(SetString, 0x00408420)
// RE_HOOK(SetInt, 0x00408470)
// RE_HOOK(SetPoint, 0x004084b0)

// Runtime-type plumbing: the parent class is CObject.
static CRuntimeClass* __stdcall CRegistryHandler_GetBaseClass()  // 0x00407bf0
{
    return RUNTIME_CLASS(CObject);
}

const CRuntimeClass CRegistryHandler::classCRegistryHandler = {
    "CRegistryHandler", sizeof(CRegistryHandler), 0xFFFF, NULL, &CRegistryHandler_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_CRegistryHandler(RUNTIME_CLASS(CRegistryHandler));

// MFC boilerplate: runtime type record.
// 0x00407c20
CRuntimeClass* CRegistryHandler::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CRegistryHandler::classCRegistryHandler;
}

// Constructor: not open yet, no names stored.
// 0x00407c30
CRegistryHandler::CRegistryHandler()
{
    m_valid = FALSE;
    m_company = NULL;
    m_product = NULL;
    m_version = NULL;
    m_hMachine = NULL;
    m_hUser = NULL;
}

// Destructor: closes both keys and frees the stored names.
// 0x00407cc0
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

// Opens "SOFTWARE\<company>\<product>\<version>" under current user (created if needed,
// full access) and local machine (tries KEY_ALL_ACCESS, falls back to KEY_READ).
// Does not fail if only HKLM is missing.
// 0x00407d70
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
    if (m_company != NULL) { delete[] m_company; m_company = NULL; }
    if (m_product != NULL) { delete[] m_product; m_product = NULL; }
    if (m_version != NULL) { delete[] m_version; m_version = NULL; }

    size_t clen = strlen(company) + 1;
    size_t plen = strlen(product) + 1;
    size_t vlen = strlen(version) + 1;
    m_company = new char[clen];
    m_product = new char[plen];
    m_version = new char[vlen];
    if (m_company == NULL || m_product == NULL || m_version == NULL) {
        return FALSE;
    }
    memcpy(m_company, company, clen);
    memcpy(m_product, product, plen);
    memcpy(m_version, version, vlen);

    char key[256];
    int n = _snprintf(key, sizeof(key), "SOFTWARE\\%s\\%s\\%s", m_company, m_product, m_version);
    if (n < 0 || n >= (int)sizeof(key)) {
        return FALSE;
    }

    DWORD disposition = 0;
    if (RegCreateKeyExA(HKEY_CURRENT_USER, key, 0, (LPSTR)"", REG_OPTION_NON_VOLATILE,
                        KEY_ALL_ACCESS, NULL, &m_hUser, &disposition) != ERROR_SUCCESS) {
        m_hUser = NULL;
        return FALSE;
    }

    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, key, 0, KEY_ALL_ACCESS, &m_hMachine) != ERROR_SUCCESS) {
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, key, 0, KEY_READ, &m_hMachine) != ERROR_SUCCESS) {
            m_hMachine = NULL;
        }
    }

    m_valid = TRUE;
    return TRUE;
}

// Like Open, but only the current-user key (used for the kit's own settings).
// 0x00407ff0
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
    if (m_company != NULL) { delete[] m_company; m_company = NULL; }
    if (m_product != NULL) { delete[] m_product; m_product = NULL; }
    if (m_version != NULL) { delete[] m_version; m_version = NULL; }

    size_t clen = strlen(company) + 1;
    size_t plen = strlen(product) + 1;
    size_t vlen = strlen(version) + 1;
    m_company = new char[clen];
    m_product = new char[plen];
    m_version = new char[vlen];
    if (m_company == NULL || m_product == NULL || m_version == NULL) {
        return FALSE;
    }
    memcpy(m_company, company, clen);
    memcpy(m_product, product, plen);
    memcpy(m_version, version, vlen);

    char key[256];
    int n = _snprintf(key, sizeof(key), "SOFTWARE\\%s\\%s\\%s", m_company, m_product, m_version);
    if (n < 0 || n >= (int)sizeof(key)) {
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

// Reads a raw value of at most "size" bytes into data. TRUE on success.
// 0x00408260
BOOL CRegistryHandler::Query(BOOL machine, LPCSTR name, BYTE* data, DWORD size)
{
    if (!m_valid) {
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

// Reads a 4-byte integer value.
// 0x004082c0
BOOL CRegistryHandler::QueryInt(BOOL machine, LPCSTR name, int* value)
{
    if (!m_valid || value == NULL) {
        return FALSE;
    }
    return Query(machine, name, (BYTE*)value, 4);
}

// Reads an 8-byte (x, y) point value.
// 0x004082f0
BOOL CRegistryHandler::QueryPoint(BOOL machine, LPCSTR name, POINT* value)
{
    if (!m_valid || value == NULL) {
        return FALSE;
    }
    return Query(machine, name, (BYTE*)value, 8);
}

// Reads a string value; if it is missing, writes the default back to the registry and copies
// the default into the buffer. On ERROR_MORE_DATA the existing value is left intact in the registry.
// 0x00408320
void CRegistryHandler::GetString(BOOL machine, LPCSTR name, char* buffer, DWORD size, LPCSTR def)
{
    if (!m_valid || buffer == NULL || size == 0) {
        return;
    }
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL) {
        if (def != NULL)
            lstrcpynA(buffer, def, (int)size);
        else
            buffer[0] = '\0';
        return;
    }
    DWORD cb = size;
    DWORD type = 0;
    LONG err = RegQueryValueExA(key, name, NULL, &type, (BYTE*)buffer, &cb);
    if (err == ERROR_SUCCESS) {
        buffer[size - 1] = '\0';
        return;
    }
    if (err == ERROR_MORE_DATA) {
        if (def != NULL)
            lstrcpynA(buffer, def, (int)size);
        else
            buffer[0] = '\0';
        return;
    }
    if (def != NULL) {
        SetString(machine, name, def);
        lstrcpynA(buffer, def, (int)size);
    } else {
        buffer[0] = '\0';
    }
}

// Reads an integer; if missing, stores and returns the default.
// 0x00408390
void CRegistryHandler::GetInt(BOOL machine, LPCSTR name, int* value, int def)
{
    if (m_valid && value != NULL) {
        if (!QueryInt(machine, name, value)) {
            SetInt(machine, name, def);
            *value = def;
        }
    }
}

// Reads a point; if missing, stores and returns the default.
// 0x004083d0
void CRegistryHandler::GetPoint(BOOL machine, LPCSTR name, POINT* value, const POINT* def)
{
    if (m_valid && value != NULL && def != NULL) {
        if (!QueryPoint(machine, name, value)) {
            SetPoint(machine, name, def);
            *value = *def;
        }
    }
}

// Writes a text value (REG_SZ, including its terminating zero).
// 0x00408420
BOOL CRegistryHandler::SetString(BOOL machine, LPCSTR name, LPCSTR value)
{
    if (!m_valid || value == NULL) {
        return FALSE;
    }
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL) {
        return FALSE;
    }
    return RegSetValueExA(key, name, 0, REG_SZ, (const BYTE*)value, strlen(value) + 1) == ERROR_SUCCESS;
}

// Writes a 4-byte integer value (REG_DWORD).
// 0x00408470
BOOL CRegistryHandler::SetInt(BOOL machine, LPCSTR name, int value)
{
    if (!m_valid) {
        return FALSE;
    }
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL) {
        return FALSE;
    }
    return RegSetValueExA(key, name, 0, REG_DWORD, (const BYTE*)&value, 4) == ERROR_SUCCESS;
}

// Writes a point as 8 raw bytes (REG_BINARY).
// 0x004084b0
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
