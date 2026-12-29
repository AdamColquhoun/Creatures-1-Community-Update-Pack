// ---- Overview (plain English) ----
// Implementation of the registry helper (see registryhandler.h). Most of the
// length of Open / OpenUser is the compiler's inlined string functions
// (strlen, strcpy, strcat) written out as loops: they only copy the three
// names and glue them into "SOFTWARE\company\product\version".
//
// ScienceKit.exe (Creatures 1 applet "Science Kit") registry settings (reconstruction; queue groups 1-3 scaffold (queue 2, Registry);
// the same source as Health Kit's, Owner's Kit's, Breeder's Kit's, Funeral Kit's, Injector's, Score Kit's, Observation's and
// Hatchery's, ported from applets/healthkit refs/registry/ref.cpp / src/registryhandler.cpp (read-only; there from Owner's Kit's plus
// Funeral Kit's CString-name members), cut to this program's 18 members and re-keyed from this exe's bytes
// (archive/logs/verify-ported-g1-3.log); the reference bodies are refs/registry/ref.cpp). Class declaration: src/registryhandler.h
// (ORIGINAL BUG / QUIRK notes there).
// Expanded from IMPLEMENT_DYNAMIC(CRegistryHandler, CObject) (MFC 4.0, _AFXDLL).
// Compiler-generated, not reconstructed as source: 0x0040ce20 scalar deleting destructor, 0x0040cd90 the AFX_CLASSINIT
// initializer (static object below, 0x00416984; thunk 0x0040cd80), EH funclets 0x0040ce10 / 0x0040cede (the implicit CObject::~CObject,
// CWeightFont's file's inline copy 0x00401d10, queue 7), the inline strcpy / strcat / strlen (rep movs / scas); the CString-name members' SEH frames
// and ~CString funclets (MFC40 ordinal 706 on the by-value name: 0x0040d4da, 0x0040d5bb, 0x0040d76f, 0x0040d8f0; on the copies made for
// the inner calls: 0x0040d5a9, 0x0040d755, 0x0040d75d) and the copy itself (CString(const CString&), ordinal 481, thunk 0x00410c56).
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "registryhandler.h"

// RE_CLASS(CRegistryHandler)
// RE_HOOK(GetRuntimeClass, 0x0040cda0)
// RE_HOOK(CRegistryHandler, 0x0040cdb0)
// RE_HOOK(~CRegistryHandler, 0x0040ce40)
// RE_HOOK(Open, 0x0040cef0)
// RE_HOOK(OpenUser, 0x0040d170)
// RE_HOOK(Query, 0x0040d3e0)
// RE_HOOK(QueryByName, 0x0040d440)
// RE_HOOK(QueryInt, 0x0040d4f0)
// RE_HOOK(QueryIntByName, 0x0040d520)
// RE_HOOK(QueryPoint, 0x0040d5d0)
// RE_HOOK(GetString, 0x0040d600)
// RE_HOOK(GetInt, 0x0040d670)
// RE_HOOK(GetIntByName, 0x0040d6b0)
// RE_HOOK(GetPoint, 0x0040d780)
// RE_HOOK(SetString, 0x0040d7d0)
// RE_HOOK(SetInt, 0x0040d820)
// RE_HOOK(SetIntByName, 0x0040d860)
// RE_HOOK(SetPoint, 0x0040d900)

// MFC run-time type plumbing: the base class is CObject.
static CRuntimeClass* __stdcall CRegistryHandler_GetBaseClass()  // 0x0040cd70
{
    return RUNTIME_CLASS(CObject);
}

const CRuntimeClass CRegistryHandler::classCRegistryHandler = {
    "CRegistryHandler", sizeof(CRegistryHandler), 0xFFFF, NULL, &CRegistryHandler_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_CRegistryHandler(RUNTIME_CLASS(CRegistryHandler));

// Returns the run-time class record (MFC boilerplate).
// 0x0040cda0
CRuntimeClass* CRegistryHandler::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CRegistryHandler::classCRegistryHandler;
}

// Constructor: not opened yet, no names stored. (The key handles are NOT set,
// see the ORIGINAL BUG in the header.)
// 0x0040cdb0
CRegistryHandler::CRegistryHandler()
{
    m_valid = FALSE;
    m_company = NULL;
    m_product = NULL;
    m_version = NULL;
    m_hMachine = NULL;
    m_hUser = NULL;
}

// Destructor: closes any open key handles and frees the name copies.
// 0x0040ce40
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

// Helper: copy a C string into a newly allocated buffer (NULL-safe).
static char* RegDupString(LPCSTR src)
{
    if (src == NULL)
        return NULL;
    size_t len = strlen(src) + 1;
    char* copy = new char[len];
    if (copy != NULL)
        memcpy(copy, src, len);
    return copy;
}

// Opens the key under both roots: creates it under HKEY_CURRENT_USER (full
// access) and opens the existing one under HKEY_LOCAL_MACHINE (KEY_ALL_ACCESS,
// falling back to KEY_READ). Returns TRUE only if both worked.
// 0x0040cef0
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

    if (company == NULL || product == NULL || version == NULL)
        return FALSE;

    m_company = RegDupString(company);
    m_product = RegDupString(product);
    m_version = RegDupString(version);

    if (m_company == NULL || m_product == NULL || m_version == NULL)
        return FALSE;

    char key[128];
    int n = _snprintf(key, sizeof(key), "SOFTWARE\\%s\\%s\\%s", m_company, m_product, m_version);
    if (n < 0 || n >= (int)sizeof(key))
        return FALSE;
    key[sizeof(key) - 1] = '\0';

    DWORD disposition = 0;
    LONG userStatus = RegCreateKeyExA(HKEY_CURRENT_USER, key, 0, (LPSTR)"", REG_OPTION_NON_VOLATILE,
                                      KEY_ALL_ACCESS, NULL, &m_hUser, &disposition);
    if (userStatus != ERROR_SUCCESS)
        m_hUser = NULL;

    LONG machStatus = RegOpenKeyExA(HKEY_LOCAL_MACHINE, key, 0, KEY_ALL_ACCESS, &m_hMachine);
    if (machStatus != ERROR_SUCCESS) {
        m_hMachine = NULL;
        machStatus = RegOpenKeyExA(HKEY_LOCAL_MACHINE, key, 0, KEY_READ, &m_hMachine);
        if (machStatus != ERROR_SUCCESS)
            m_hMachine = NULL;
    }

    if (userStatus == ERROR_SUCCESS && machStatus == ERROR_SUCCESS) {
        m_valid = TRUE;
        return TRUE;
    }

    if (m_hUser != NULL) {
        RegCloseKey(m_hUser);
        m_hUser = NULL;
    }
    if (m_hMachine != NULL) {
        RegCloseKey(m_hMachine);
        m_hMachine = NULL;
    }
    return FALSE;
}

// Like Open, but only creates / opens the key under HKEY_CURRENT_USER. Used
// for the kit's own settings key, which has no machine-wide copy.
// 0x0040d170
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

    if (company == NULL || product == NULL || version == NULL)
        return FALSE;

    m_company = RegDupString(company);
    m_product = RegDupString(product);
    m_version = RegDupString(version);

    if (m_company == NULL || m_product == NULL || m_version == NULL)
        return FALSE;

    char key[128];
    int n = _snprintf(key, sizeof(key), "SOFTWARE\\%s\\%s\\%s", m_company, m_product, m_version);
    if (n < 0 || n >= (int)sizeof(key))
        return FALSE;
    key[sizeof(key) - 1] = '\0';

    DWORD disposition = 0;
    if (RegCreateKeyExA(HKEY_CURRENT_USER, key, 0, (LPSTR)"", REG_OPTION_NON_VOLATILE,
                        KEY_ALL_ACCESS, NULL, &m_hUser, &disposition) == ERROR_SUCCESS) {
        m_valid = TRUE;
        return TRUE;
    }
    m_hUser = NULL;
    return FALSE;
}

// Reads the raw value "name" (any type) into data, at most size bytes. FALSE
// if not opened, missing, or bigger than size.
// 0x0040d3e0
BOOL CRegistryHandler::Query(BOOL machine, LPCSTR name, BYTE* data, DWORD size)
{
    if (!m_valid || data == NULL)
        return FALSE;
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL)
        return FALSE;
    DWORD cb = size;
    DWORD type = 0;
    return RegQueryValueExA(key, name, NULL, &type, data, &cb) == ERROR_SUCCESS;
}

// Same as Query, with the name given as a CString (copied by value).
// 0x0040d440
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
// 0x0040d4f0
BOOL CRegistryHandler::QueryInt(BOOL machine, LPCSTR name, int* value)
{
    if (!m_valid) {
        return FALSE;
    }
    return Query(machine, name, (BYTE*)value, 4);
}

// Reads a 4-byte integer value, name given as a CString.
// 0x0040d520
BOOL CRegistryHandler::QueryIntByName(BOOL machine, CString name, int* value)
{
    if (!m_valid)
        return FALSE;
    return QueryByName(machine, name, (BYTE*)value, 4);
}

// Reads an 8-byte POINT (x, y) value, stored as binary.
// 0x0040d5d0
BOOL CRegistryHandler::QueryPoint(BOOL machine, LPCSTR name, POINT* value)
{
    if (!m_valid) {
        return FALSE;
    }
    return Query(machine, name, (BYTE*)value, 8);
}

// Reads a string value into buffer. If it is missing, the default is written
// to the registry (when writable) and copied boundedly into buffer. Does not
// overwrite the stored value on ERROR_MORE_DATA.
// 0x0040d600
void CRegistryHandler::GetString(BOOL machine, LPCSTR name, char* buffer, DWORD size, LPCSTR def)
{
    if (buffer == NULL || size == 0)
        return;
    if (!m_valid) {
        lstrcpynA(buffer, def != NULL ? def : "", size);
        return;
    }
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL) {
        lstrcpynA(buffer, def != NULL ? def : "", size);
        return;
    }
    DWORD cb = size;
    DWORD type = 0;
    LONG status = RegQueryValueExA(key, name, NULL, &type, (BYTE*)buffer, &cb);
    if (status == ERROR_SUCCESS) {
        buffer[size - 1] = '\0';
        return;
    }
    if (status == ERROR_MORE_DATA) {
        buffer[size - 1] = '\0';
        return;
    }
    if (def != NULL) {
        SetString(machine, name, def);
        lstrcpynA(buffer, def, size);
    } else {
        buffer[0] = '\0';
    }
}

// Reads an integer; if missing, stores and returns the default.
// 0x0040d670
void CRegistryHandler::GetInt(BOOL machine, LPCSTR name, int* value, int def)
{
    if (value == NULL)
        return;
    if (!m_valid) {
        *value = def;
        return;
    }
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL) {
        *value = def;
        return;
    }
    DWORD cb = 4;
    DWORD type = 0;
    LONG status = RegQueryValueExA(key, name, NULL, &type, (BYTE*)value, &cb);
    if (status == ERROR_SUCCESS)
        return;
    if (status == ERROR_MORE_DATA) {
        *value = def;
        return;
    }
    SetInt(machine, name, def);
    *value = def;
}

// Reads an integer by CString name; if missing, stores and returns the default.
// 0x0040d6b0
void CRegistryHandler::GetIntByName(BOOL machine, CString name, int* value, int def)
{
    if (value == NULL)
        return;
    if (!m_valid) {
        *value = def;
        return;
    }
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL) {
        *value = def;
        return;
    }
    DWORD cb = 4;
    DWORD type = 0;
    LONG status = RegQueryValueExA(key, (LPCSTR)name, NULL, &type, (BYTE*)value, &cb);
    if (status == ERROR_SUCCESS)
        return;
    if (status == ERROR_MORE_DATA) {
        *value = def;
        return;
    }
    SetIntByName(machine, CString(name), def);
    *value = def;
}

// Reads a POINT; if missing, stores and returns the default.
// 0x0040d780
void CRegistryHandler::GetPoint(BOOL machine, LPCSTR name, POINT* value, const POINT* def)
{
    if (value == NULL || def == NULL)
        return;
    if (!m_valid) {
        *value = *def;
        return;
    }
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL) {
        *value = *def;
        return;
    }
    DWORD cb = 8;
    DWORD type = 0;
    LONG status = RegQueryValueExA(key, name, NULL, &type, (BYTE*)value, &cb);
    if (status == ERROR_SUCCESS)
        return;
    if (status == ERROR_MORE_DATA) {
        *value = *def;
        return;
    }
    SetPoint(machine, name, def);
    *value = *def;
}

// Writes a string value (REG_SZ), including its terminating zero.
// 0x0040d7d0
BOOL CRegistryHandler::SetString(BOOL machine, LPCSTR name, LPCSTR value)
{
    if (!m_valid || value == NULL)
        return FALSE;
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL)
        return FALSE;
    LONG status = RegSetValueExA(key, name, 0, REG_SZ, (const BYTE*)value, (DWORD)strlen(value) + 1);
    return status == ERROR_SUCCESS;
}

// Writes a 4-byte integer value (REG_DWORD).
// 0x0040d820
BOOL CRegistryHandler::SetInt(BOOL machine, LPCSTR name, int value)
{
    if (!m_valid)
        return FALSE;
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL)
        return FALSE;
    return RegSetValueExA(key, name, 0, REG_DWORD, (const BYTE*)&value, 4) == ERROR_SUCCESS;
}

// Writes a 4-byte integer value, name given as a CString.
// 0x0040d860
BOOL CRegistryHandler::SetIntByName(BOOL machine, CString name, int value)
{
    if (!m_valid)
        return FALSE;
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL)
        return FALSE;
    return RegSetValueExA(key, (LPCSTR)name, 0, REG_DWORD, (const BYTE*)&value, 4) == ERROR_SUCCESS;
}

// Writes a POINT as 8 bytes of binary data (REG_BINARY).
// 0x0040d900
BOOL CRegistryHandler::SetPoint(BOOL machine, LPCSTR name, const POINT* value)
{
    if (!m_valid || value == NULL)
        return FALSE;
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL)
        return FALSE;
    return RegSetValueExA(key, name, 0, REG_BINARY, (const BYTE*)value, 8) == ERROR_SUCCESS;
}

