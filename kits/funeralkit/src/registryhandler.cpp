// ---- Overview (plain English) ----
// Registry access for the kit. Open builds "SOFTWARE\<company>\<product>\<version>" and opens it under both
// HKEY_CURRENT_USER and HKEY_LOCAL_MACHINE; the accessors read or write one named value in either key
// (machine = TRUE: HKEY_LOCAL_MACHINE). Values: strings (REG_SZ), ints (REG_DWORD) and points (8-byte binary).
//
// FuneralKit.exe (Creatures 1 applet "Funeral Kit") registry settings (reconstruction; the same source as Injector's, Score Kit's and
// Hatchery's, ported from applets/injector src/registryhandler.cpp, re-keyed by archive/match/rekey_g9_12.py; + the 4 NEW CString-name
// members). Class declaration: src/registryhandler.h.
// Expanded from IMPLEMENT_DYNAMIC(CRegistryHandler, CObject) (MFC 4.0, _AFXDLL).
// Compiler-generated, not reconstructed as source: 0x0040aac0 scalar deleting destructor, 0x0040aa30 the AFX_CLASSINIT
// initializer (static object below; thunk 0x0040aa20), EH funclets 0x0040aab0 / 0x0040ab7e (the implicit CObject::~CObject
// 0x00401650), the inline strcpy / strcat / strlen (rep movs / scas); the NEW members' SEH frames and ~CString funclets (MFC40
// ordinal 706 on the by-value name: 0x0040b17a, 0x0040b25b, 0x0040b40f, 0x0040b590; on the copy made for the inner call: 0x0040b249,
// 0x0040b3f5, 0x0040b3fd) and the copies themselves (CString(const CString&), ordinal 481).
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "registryhandler.h"

static char* DupRegistryPart(LPCSTR src)
{
    if (src == NULL)
        return NULL;
    size_t len = strlen(src);
    char* copy = (char*)operator new(len + 1);
    if (copy != NULL)
        memcpy(copy, src, len + 1);
    return copy;
}

// RE_CLASS(CRegistryHandler)
// RE_HOOK(GetRuntimeClass, 0x0040aa40)
// RE_HOOK(CRegistryHandler, 0x0040aa50)
// RE_HOOK(~CRegistryHandler, 0x0040aae0)
// RE_HOOK(Open, 0x0040ab90)
// RE_HOOK(OpenUser, 0x0040ae10)
// RE_HOOK(Query, 0x0040b080)
// RE_HOOK(QueryByName, 0x0040b0e0)
// RE_HOOK(QueryInt, 0x0040b190)
// RE_HOOK(QueryIntByName, 0x0040b1c0)
// RE_HOOK(QueryPoint, 0x0040b270)
// RE_HOOK(GetString, 0x0040b2a0)
// RE_HOOK(GetInt, 0x0040b310)
// RE_HOOK(GetIntByName, 0x0040b350)
// RE_HOOK(GetPoint, 0x0040b420)
// RE_HOOK(SetString, 0x0040b470)
// RE_HOOK(SetInt, 0x0040b4c0)
// RE_HOOK(SetIntByName, 0x0040b500)
// RE_HOOK(SetPoint, 0x0040b5a0)

// MFC run-time type information: CRegistryHandler derives from CObject.
static CRuntimeClass* __stdcall CRegistryHandler_GetBaseClass()  // 0x0040aa10
{
    return RUNTIME_CLASS(CObject);
}

const CRuntimeClass CRegistryHandler::classCRegistryHandler = {
    "CRegistryHandler", sizeof(CRegistryHandler), 0xFFFF, NULL, &CRegistryHandler_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_CRegistryHandler(RUNTIME_CLASS(CRegistryHandler));

// Returns the run-time class record ("CRegistryHandler").
// 0x0040aa40
CRuntimeClass* CRegistryHandler::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CRegistryHandler::classCRegistryHandler;
}

// Constructor: not open, no names, NULL handles.
// 0x0040aa50
CRegistryHandler::CRegistryHandler()
{
    m_valid = FALSE;
    m_company = NULL;
    m_product = NULL;
    m_version = NULL;
    m_hMachine = NULL;
    m_hUser = NULL;
}

// Destructor: closes any open keys and frees the name copies.
// 0x0040aae0
CRegistryHandler::~CRegistryHandler()
{
    // R-FUN-17: only close handles that were actually opened.
    if (m_hMachine != NULL) {
        RegCloseKey(m_hMachine);
        m_hMachine = NULL;
    }
    if (m_hUser != NULL) {
        RegCloseKey(m_hUser);
        m_hUser = NULL;
    }
    if (m_company != NULL) {
        delete m_company;
        m_company = NULL;
    }
    if (m_product != NULL) {
        delete m_product;
        m_product = NULL;
    }
    if (m_version != NULL) {
        delete m_version;
        m_version = NULL;
    }
}

// Copies the three name parts, builds "SOFTWARE\company\product\version", creates / opens it under
// HKEY_CURRENT_USER and opens it read-only under HKEY_LOCAL_MACHINE. TRUE (and m_valid) only if both worked.
// 0x0040ab90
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
    if (m_company != NULL) { delete m_company; m_company = NULL; }
    if (m_product != NULL) { delete m_product; m_product = NULL; }
    if (m_version != NULL) { delete m_version; m_version = NULL; }
    m_valid = FALSE;

    m_company = DupRegistryPart(company);
    m_product = DupRegistryPart(product);
    m_version = DupRegistryPart(version);

    if (m_company != NULL && m_product != NULL && m_version != NULL) {
        char key[128];
        int n = _snprintf(key, sizeof(key) - 1, "SOFTWARE\\%s\\%s\\%s", m_company, m_product, m_version);
        if (n < 0)
            return FALSE;
        key[n] = '\0';

        DWORD disposition;
        if (RegCreateKeyExA(HKEY_CURRENT_USER, key, 0, (LPSTR)"", REG_OPTION_NON_VOLATILE,
                            KEY_ALL_ACCESS, NULL, &m_hUser, &disposition) == ERROR_SUCCESS) {
            if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, key, 0, KEY_READ, &m_hMachine) == ERROR_SUCCESS) {
                m_valid = TRUE;
                return TRUE;
            }
            RegCloseKey(m_hUser);
            m_hUser = NULL;
        }
    }
    return FALSE;
}

// The same, but only under HKEY_CURRENT_USER (for the kit's own settings, which have no machine-wide copy).
// 0x0040ae10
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
    if (m_company != NULL) { delete m_company; m_company = NULL; }
    if (m_product != NULL) { delete m_product; m_product = NULL; }
    if (m_version != NULL) { delete m_version; m_version = NULL; }
    m_valid = FALSE;

    m_company = DupRegistryPart(company);
    m_product = DupRegistryPart(product);
    m_version = DupRegistryPart(version);

    if (m_company != NULL && m_product != NULL && m_version != NULL) {
        char key[128];
        int n = _snprintf(key, sizeof(key) - 1, "SOFTWARE\\%s\\%s\\%s", m_company, m_product, m_version);
        if (n < 0)
            return FALSE;
        key[n] = '\0';

        DWORD disposition;
        if (RegCreateKeyExA(HKEY_CURRENT_USER, key, 0, (LPSTR)"", REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &m_hUser,
                            &disposition) == ERROR_SUCCESS) {
            m_valid = TRUE;
            return TRUE;
        }
    }
    return FALSE;
}

// Reads a raw value of up to `size` bytes. TRUE if it exists and fits.
// 0x0040b080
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

// Query with the value name given as a CString.
// 0x0040b0e0
BOOL CRegistryHandler::QueryByName(BOOL machine, CString name, BYTE* data, DWORD size)
{
    if (!m_valid || data == NULL)
        return FALSE;

    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL)
        return FALSE;

    DWORD cb = size;
    DWORD type = 0;
    return RegQueryValueExA(key, (LPCSTR)name, NULL, &type, data, &cb) == ERROR_SUCCESS;
}

// Reads a 4-byte integer value.
// 0x0040b190
BOOL CRegistryHandler::QueryInt(BOOL machine, LPCSTR name, int* value)
{
    if (!m_valid) {
        return FALSE;
    }
    return Query(machine, name, (BYTE*)value, 4);
}

// QueryInt with the value name given as a CString.
// 0x0040b1c0
BOOL CRegistryHandler::QueryIntByName(BOOL machine, CString name, int* value)
{
    if (!m_valid)
        return FALSE;
    return QueryByName(machine, name, (BYTE*)value, 4);
}

// Reads an 8-byte point value (x, y).
// 0x0040b270
BOOL CRegistryHandler::QueryPoint(BOOL machine, LPCSTR name, POINT* value)
{
    if (!m_valid) {
        return FALSE;
    }
    return Query(machine, name, (BYTE*)value, 8);
}

// Reads a string; if it is missing, writes the default into the registry and returns the default.
// 0x0040b2a0
void CRegistryHandler::GetString(BOOL machine, LPCSTR name, char* buffer, DWORD size, LPCSTR def)
{
    if (buffer == NULL || size == 0)
        return;
    const char* safeDef = (def != NULL) ? def : "";
    if (!m_valid) {
        lstrcpynA(buffer, safeDef, (int)size);
        return;
    }
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL || name == NULL) {
        lstrcpynA(buffer, safeDef, (int)size);
        return;
    }
    DWORD cb = size;
    DWORD type = 0;
    LONG err = RegQueryValueExA(key, name, NULL, &type, (BYTE*)buffer, &cb);
    if (err == ERROR_SUCCESS) {
        buffer[size - 1] = '\0';
        return;
    }
    // R-FUN-19: only write the default when the value is actually missing; do not overwrite on ERROR_MORE_DATA.
    if (err == ERROR_FILE_NOT_FOUND) {
        SetString(machine, name, safeDef);
    }
    lstrcpynA(buffer, safeDef, (int)size);
}

// Reads an integer, writing and returning the default if missing.
// 0x0040b310
void CRegistryHandler::GetInt(BOOL machine, LPCSTR name, int* value, int def)
{
    if (m_valid && !QueryInt(machine, name, value)) {
        SetInt(machine, name, def);
        *value = def;
    }
}

// GetInt with the value name given as a CString.
// 0x0040b350
void CRegistryHandler::GetIntByName(BOOL machine, CString name, int* value, int def)
{
    if (m_valid && !QueryIntByName(machine, name, value)) {
        SetIntByName(machine, name, def);
        *value = def;
    }
}

// Reads a point, writing and returning the default if missing.
// 0x0040b420
void CRegistryHandler::GetPoint(BOOL machine, LPCSTR name, POINT* value, const POINT* def)
{
    if (m_valid && !QueryPoint(machine, name, value)) {
        SetPoint(machine, name, def);
        *value = *def;
    }
}

// Writes a string value (REG_SZ, length including the NUL).
// 0x0040b470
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
    LONG result = RegSetValueExA(key, name, 0, REG_SZ, (const BYTE*)value, len);
    return result == ERROR_SUCCESS;
}

// Writes an integer value (REG_DWORD).
// 0x0040b4c0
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

// SetInt with the value name given as a CString.
// 0x0040b500
BOOL CRegistryHandler::SetIntByName(BOOL machine, CString name, int value)
{
    if (!m_valid) {
        return FALSE;
    }
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL) {
        return FALSE;
    }
    return RegSetValueExA(key, (LPCSTR)name, 0, REG_DWORD, (const BYTE*)&value, 4) == ERROR_SUCCESS;
}

// Writes a point value (8 bytes, REG_BINARY).
// 0x0040b5a0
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
