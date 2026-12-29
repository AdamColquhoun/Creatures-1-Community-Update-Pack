// ---- Overview (plain English) ----
// The registry helper (see registryhandler.h). "machine" arguments choose the HKLM key (TRUE) or the
// HKCU key (FALSE). The Get* functions: read the value; if that fails, store the default and use it.
// The "...ByName" forms take a CString instead of a plain string.
//
// HealthKit.exe (Creatures 1 applet "Health Kit") registry settings (reconstruction; queue groups 1-2 scaffold (queue 2, Registry A);
// the same source as Owner's Kit's, Breeder's Kit's, Funeral Kit's, Injector's, Score Kit's, Observation's and Hatchery's, ported from
// applets/ownerskit src/registryhandler.cpp (read-only; its ticks 1-2 scaffold archive/refinstall-g1/src-scaffold/registryhandler.cpp
// there) plus Funeral Kit's CString-name members (applets/funeralkit src/registryhandler.cpp, read-only), re-keyed from this exe's bytes
// (archive/logs/verify-ported-g1.log); the reference bodies are refs/registry/ref.cpp). Class declaration: src/registryhandler.h
// (ORIGINAL BUG / QUIRK notes there). Queue 3 (Registry B, 0x00402330..0x00402c5f; queue groups 3-5 prep, verified against this
// exe's bytes by archive/match/verify_ported_g3_5.py, archive/logs/verify-ported-g3-5.log) appends its RE_HOOK lines and members after
// queue 2's (marked below): Owner's Kit's Get* / Set*, Funeral Kit's GetIntByName / SetIntByName, Health Kit's by-name / RECT / raw
// variants.
// Expanded from IMPLEMENT_DYNAMIC(CRegistryHandler, CObject) (MFC 4.0, _AFXDLL).
// Compiler-generated, not reconstructed as source: 0x00401b20 scalar deleting destructor, 0x00401a90 the AFX_CLASSINIT
// initializer (static object below, 0x00416838; thunk 0x00401a80), EH funclets 0x00401b10 / 0x00401bde (the implicit CObject::~CObject,
// CDIBPal's file's inline copy 0x00401390), the inline strcpy / strcat / strlen (rep movs / scas); the CString-name members' SEH frames
// and ~CString funclets (MFC40 ordinal 706 on the by-value name: 0x004021da, 0x004022bb; on the copy made for the inner
// call: 0x004022a9) and the copy itself (CString(const CString&), ordinal 481, thunk 0x004109e4); queue 3's ~CString funclets (by-value
// name: 0x004023cb, 0x00402531, 0x0040263f, 0x004027ca, 0x004028b2, 0x004029b0, 0x00402a90, 0x00402b70, 0x00402c50; the copies for the
// inner calls: 0x004023b9, 0x00402517, 0x0040251f, 0x00402625, 0x0040262d, 0x004027b0, 0x004027b8).
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "registryhandler.h"

// RE_CLASS(CRegistryHandler)
// RE_HOOK(GetRuntimeClass, 0x00401aa0)
// RE_HOOK(CRegistryHandler, 0x00401ab0)
// RE_HOOK(~CRegistryHandler, 0x00401b40)
// RE_HOOK(Open, 0x00401bf0)
// RE_HOOK(OpenUser, 0x00401e70)
// RE_HOOK(Query, 0x004020e0)
// RE_HOOK(QueryByName, 0x00402140)
// RE_HOOK(QueryInt, 0x004021f0)
// RE_HOOK(QueryIntByName, 0x00402220)
// RE_HOOK(QueryRect, 0x004022d0)
// RE_HOOK(QueryPoint, 0x00402300)
// (queue 3's RE_HOOK lines follow here)
// RE_HOOK(QueryPointByName, 0x00402330)
// RE_HOOK(GetString, 0x004023e0)
// RE_HOOK(GetStringByName, 0x00402450)
// RE_HOOK(GetInt, 0x00402540)
// RE_HOOK(GetIntByName, 0x00402580)
// RE_HOOK(GetRect, 0x00402650)
// RE_HOOK(GetPoint, 0x004026b0)
// RE_HOOK(GetPointByName, 0x00402700)
// RE_HOOK(Set, 0x004027e0)
// RE_HOOK(SetByName, 0x00402820)
// RE_HOOK(SetString, 0x004028c0)
// RE_HOOK(SetStringByName, 0x00402910)
// RE_HOOK(SetInt, 0x004029c0)
// RE_HOOK(SetIntByName, 0x00402a00)
// RE_HOOK(SetRect, 0x00402aa0)
// RE_HOOK(SetRectByName, 0x00402ae0)
// RE_HOOK(SetPoint, 0x00402b80)
// RE_HOOK(SetPointByName, 0x00402bc0)

static CRuntimeClass* __stdcall CRegistryHandler_GetBaseClass()  // 0x00401a70
{
    return RUNTIME_CLASS(CObject);
}

const CRuntimeClass CRegistryHandler::classCRegistryHandler = {
    "CRegistryHandler", sizeof(CRegistryHandler), 0xFFFF, NULL, &CRegistryHandler_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_CRegistryHandler(RUNTIME_CLASS(CRegistryHandler));

// MFC plumbing: run-time type information.
// 0x00401aa0
CRuntimeClass* CRegistryHandler::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CRegistryHandler::classCRegistryHandler;
}

// Constructor: not open yet.
// 0x00401ab0
CRegistryHandler::CRegistryHandler()
{
    m_valid = FALSE;
    m_company = NULL;
    m_product = NULL;
    m_version = NULL;
    m_hMachine = NULL;
    m_hUser = NULL;
}

// Destructor: closes open keys safely.
// 0x00401b40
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

// Creates / opens HKCU\SOFTWARE\<company>\<product>\<version> and opens the same key under HKLM
// read-only. Valid only if both succeed.
// 0x00401bf0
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
    m_valid = FALSE;
    if (m_company != NULL) { delete[] m_company; m_company = NULL; }
    if (m_product != NULL) { delete[] m_product; m_product = NULL; }
    if (m_version != NULL) { delete[] m_version; m_version = NULL; }

    size_t cLen = strlen(company) + 1;
    size_t pLen = strlen(product) + 1;
    size_t vLen = strlen(version) + 1;
    m_company = new char[cLen];
    m_product = new char[pLen];
    m_version = new char[vLen];
    if (m_company == NULL || m_product == NULL || m_version == NULL)
        return FALSE;
    memcpy(m_company, company, cLen);
    memcpy(m_product, product, pLen);
    memcpy(m_version, version, vLen);

    char key[256];
    int n = _snprintf(key, sizeof(key), "SOFTWARE\\%s\\%s\\%s", m_company, m_product, m_version);
    if (n < 0 || n >= (int)sizeof(key))
        return FALSE;
    key[sizeof(key) - 1] = '\0';

    DWORD disposition = 0;
    if (RegCreateKeyExA(HKEY_CURRENT_USER, key, 0, (LPSTR)"", REG_OPTION_NON_VOLATILE,
                        KEY_ALL_ACCESS, NULL, &m_hUser, &disposition) != ERROR_SUCCESS &&
        RegOpenKeyExA(HKEY_CURRENT_USER, key, 0, KEY_READ, &m_hUser) != ERROR_SUCCESS)
    {
        m_hUser = NULL;
        return FALSE;
    }

    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, key, 0, KEY_READ, &m_hMachine) != ERROR_SUCCESS)
    {
        m_hMachine = NULL;
        RegCloseKey(m_hUser);
        m_hUser = NULL;
        return FALSE;
    }

    m_valid = TRUE;
    return TRUE;
}

// Creates / opens only the HKCU key (used for the kit's own settings key).
// 0x00401e70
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
    m_valid = FALSE;
    if (m_company != NULL) { delete[] m_company; m_company = NULL; }
    if (m_product != NULL) { delete[] m_product; m_product = NULL; }
    if (m_version != NULL) { delete[] m_version; m_version = NULL; }

    size_t cLen = strlen(company) + 1;
    size_t pLen = strlen(product) + 1;
    size_t vLen = strlen(version) + 1;
    m_company = new char[cLen];
    m_product = new char[pLen];
    m_version = new char[vLen];
    if (m_company == NULL || m_product == NULL || m_version == NULL)
        return FALSE;
    memcpy(m_company, company, cLen);
    memcpy(m_product, product, pLen);
    memcpy(m_version, version, vLen);

    char key[256];
    int n = _snprintf(key, sizeof(key), "SOFTWARE\\%s\\%s\\%s", m_company, m_product, m_version);
    if (n < 0 || n >= (int)sizeof(key))
        return FALSE;
    key[sizeof(key) - 1] = '\0';

    DWORD disposition = 0;
    if (RegCreateKeyExA(HKEY_CURRENT_USER, key, 0, (LPSTR)"", REG_OPTION_NON_VOLATILE,
                        KEY_ALL_ACCESS, NULL, &m_hUser, &disposition) == ERROR_SUCCESS ||
        RegOpenKeyExA(HKEY_CURRENT_USER, key, 0, KEY_READ, &m_hUser) == ERROR_SUCCESS)
    {
        m_valid = TRUE;
        return TRUE;
    }
    m_hUser = NULL;
    return FALSE;
}

// Reads a raw value into data (at most size bytes).
// 0x004020e0
BOOL CRegistryHandler::Query(BOOL machine, LPCSTR name, BYTE* data, DWORD size)
{
    if (!m_valid || (data == NULL && size != 0)) {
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

// Query with a CString name.
// 0x00402140
BOOL CRegistryHandler::QueryByName(BOOL machine, CString name, BYTE* data, DWORD size)
{
    if (!m_valid || (data == NULL && size != 0))
        return FALSE;

    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL)
        return FALSE;
    DWORD cb = size;
    DWORD type = 0;
    return RegQueryValueExA(key, (LPCSTR)name, NULL, &type, data, &cb) == ERROR_SUCCESS;
}

// Reads an int.
// 0x004021f0
BOOL CRegistryHandler::QueryInt(BOOL machine, LPCSTR name, int* value)
{
    if (!m_valid)
        return FALSE;
    return Query(machine, name, (BYTE*)value, 4);
}

// QueryInt with a CString name.
// 0x00402220
BOOL CRegistryHandler::QueryIntByName(BOOL machine, CString name, int* value)
{
    if (!m_valid)
        return FALSE;
    return QueryByName(machine, name, (BYTE*)value, 4);
}

// Reads a RECT (16 bytes).
// 0x004022d0
BOOL CRegistryHandler::QueryRect(BOOL machine, LPCSTR name, RECT* value)
{
    if (!m_valid)
        return FALSE;
    return Query(machine, name, (BYTE*)value, 0x10);
}

// Reads a POINT (8 bytes).
// 0x00402300
BOOL CRegistryHandler::QueryPoint(BOOL machine, LPCSTR name, POINT* value)
{
    if (!m_valid)
        return FALSE;
    return Query(machine, name, (BYTE*)value, 8);
}

// ---- queue 3 (Registry B) members follow here ----

// QueryPoint with a CString name.
// 0x00402330
BOOL CRegistryHandler::QueryPointByName(BOOL machine, CString name, POINT* value)
{
    if (!m_valid)
        return FALSE;
    return QueryByName(machine, name, (BYTE*)value, 8);
}

// Reads a string; if missing, writes def to the registry and copies def into buffer (unchecked size).
// Note: with machine = TRUE (e.g. "Main Directory", "Palette Directory") the write-back goes to the HKLM
// key, which Open opened read-only, so it always fails silently; only the copy into buffer happens. A
// NULL def (as in CAddObjectPage::LoadPalette, dead code) would make the copy read through NULL.
// 0x004023e0
void CRegistryHandler::GetString(BOOL machine, LPCSTR name, char* buffer, DWORD size, LPCSTR def)
{
    if (!m_valid || buffer == NULL || size == 0)
        return;
    if (def == NULL)
        def = "";

    HKEY key = machine ? m_hMachine : m_hUser;
    if (key != NULL) {
        DWORD cb = size;
        DWORD type = 0;
        LONG rc = RegQueryValueExA(key, name, NULL, &type, (BYTE*)buffer, &cb);
        if (rc == ERROR_SUCCESS) {
            buffer[size - 1] = '\0';
            return;
        }
        if (rc == ERROR_MORE_DATA) {
            // Do not overwrite an oversized stored value with the default; read and truncate safely.
            buffer[size - 1] = '\0';
            if (cb > 0) {
                char* tmp = new char[cb + 1];
                if (tmp != NULL) {
                    DWORD cb2 = cb + 1;
                    if (RegQueryValueExA(key, name, NULL, &type, (BYTE*)tmp, &cb2) == ERROR_SUCCESS) {
                        tmp[cb] = '\0';
                        lstrcpynA(buffer, tmp, (int)size);
                    }
                    delete[] tmp;
                }
            }
            return;
        }
    }

    if (!machine)
        SetString(FALSE, name, def);
    lstrcpynA(buffer, def, (int)size);
}

// GetString with a CString name.
// 0x00402450
void CRegistryHandler::GetStringByName(BOOL machine, CString name, char* buffer, DWORD size, LPCSTR def)
{
    GetString(machine, (LPCSTR)name, buffer, size, def);
}

// Reads an int, falling back to (and storing) def.
// 0x00402540
void CRegistryHandler::GetInt(BOOL machine, LPCSTR name, int* value, int def)
{
    if (m_valid) {
        if (!QueryInt(machine, name, value)) {
            SetInt(machine, name, def);
            *value = def;
        }
    }
}

// GetInt with a CString name.
// 0x00402580
void CRegistryHandler::GetIntByName(BOOL machine, CString name, int* value, int def)
{
    if (m_valid) {
        if (!QueryIntByName(machine, name, value)) {
            SetIntByName(machine, name, def);
            *value = def;
        }
    }
}

// Reads a RECT, falling back to (and storing) *def.
// 0x00402650
void CRegistryHandler::GetRect(BOOL machine, LPCSTR name, RECT* value, const RECT* def)
{
    if (m_valid) {
        if (!QueryRect(machine, name, value)) {
            SetRect(machine, name, def);
            *value = *def;
        }
    }
}

// Reads a POINT, falling back to (and storing) *def.
// 0x004026b0
void CRegistryHandler::GetPoint(BOOL machine, LPCSTR name, POINT* value, const POINT* def)
{
    if (m_valid) {
        if (!QueryPoint(machine, name, value)) {
            SetPoint(machine, name, def);
            *value = *def;
        }
    }
}

// GetPoint with a CString name.
// 0x00402700
void CRegistryHandler::GetPointByName(BOOL machine, CString name, POINT* value, const POINT* def)
{
    if (m_valid) {
        if (!QueryPointByName(machine, CString(name), value)) {
            SetPointByName(machine, CString(name), def);
            *value = *def;
        }
    }
}

// Writes raw bytes (REG_BINARY).
// 0x004027e0
BOOL CRegistryHandler::Set(BOOL machine, LPCSTR name, const BYTE* data, DWORD size)
{
    if (!m_valid || (data == NULL && size != 0)) {
        return FALSE;
    }
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL)
        return FALSE;
    return RegSetValueExA(key, name, 0, REG_BINARY, data, size) == ERROR_SUCCESS;
}

// Set with a CString name.
// 0x00402820
BOOL CRegistryHandler::SetByName(BOOL machine, CString name, const BYTE* data, DWORD size)
{
    return Set(machine, (LPCSTR)name, data, size);
}

// Writes a string (REG_SZ).
// 0x004028c0
BOOL CRegistryHandler::SetString(BOOL machine, LPCSTR name, LPCSTR value)
{
    if (!m_valid || value == NULL) {
        return FALSE;
    }
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL)
        return FALSE;
    return RegSetValueExA(key, name, 0, REG_SZ, (const BYTE*)value, strlen(value) + 1) == ERROR_SUCCESS;
}

// SetString with a CString name.
// 0x00402910
BOOL CRegistryHandler::SetStringByName(BOOL machine, CString name, LPCSTR value)
{
    return SetString(machine, (LPCSTR)name, value);
}

// Writes an int.
// 0x004029c0
BOOL CRegistryHandler::SetInt(BOOL machine, LPCSTR name, int value)
{
    if (!m_valid) {
        return FALSE;
    }
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL)
        return FALSE;
    return RegSetValueExA(key, name, 0, REG_DWORD, (const BYTE*)&value, 4) == ERROR_SUCCESS;
}

// SetInt with a CString name.
// 0x00402a00
BOOL CRegistryHandler::SetIntByName(BOOL machine, CString name, int value)
{
    return SetInt(machine, (LPCSTR)name, value);
}

// Writes a RECT.
// 0x00402aa0
BOOL CRegistryHandler::SetRect(BOOL machine, LPCSTR name, const RECT* value)
{
    if (!m_valid || value == NULL) {
        return FALSE;
    }
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL)
        return FALSE;
    return RegSetValueExA(key, name, 0, REG_BINARY, (const BYTE*)value, 16) == ERROR_SUCCESS;
}

// SetRect with a CString name.
// 0x00402ae0
BOOL CRegistryHandler::SetRectByName(BOOL machine, CString name, const RECT* value)
{
    return SetRect(machine, (LPCSTR)name, value);
}

// Writes a POINT.
// 0x00402b80
BOOL CRegistryHandler::SetPoint(BOOL machine, LPCSTR name, const POINT* value)
{
    if (!m_valid || value == NULL) {
        return FALSE;
    }
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL)
        return FALSE;
    return RegSetValueExA(key, name, 0, REG_BINARY, (const BYTE*)value, 8) == ERROR_SUCCESS;
}

// SetPoint with a CString name.
// 0x00402bc0
BOOL CRegistryHandler::SetPointByName(BOOL machine, CString name, const POINT* value)
{
    return SetPoint(machine, (LPCSTR)name, value);
}
