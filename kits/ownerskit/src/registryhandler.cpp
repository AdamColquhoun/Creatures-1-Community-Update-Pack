// ---- Overview (plain English) ----
// The registry helper's code (see registryhandler.h).
//
// OwnersKit.exe (Creatures 1 applet "Owner's Kit") registry settings (reconstruction; ticks 1-2 scaffold (queue 2); the same source as
// Breeder's Kit's, Funeral Kit's, Injector's, Score Kit's, Observation's and Hatchery's, ported from applets/breederskit
// src/registryhandler.cpp). Class declaration: src/registryhandler.h.
// Expanded from IMPLEMENT_DYNAMIC(CRegistryHandler, CObject) (MFC 4.0, _AFXDLL).
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "registryhandler.h"

// RE_CLASS(CRegistryHandler)
// RE_HOOK(GetRuntimeClass, 0x0040b8f0)
// RE_HOOK(CRegistryHandler, 0x0040b900)
// RE_HOOK(~CRegistryHandler, 0x0040b990)
// RE_HOOK(Open, 0x0040ba40)
// RE_HOOK(OpenUser, 0x0040bcc0)
// RE_HOOK(Query, 0x0040bf30)
// RE_HOOK(QueryInt, 0x0040bf90)
// RE_HOOK(QueryPoint, 0x0040bfc0)
// RE_HOOK(GetString, 0x0040bff0)
// RE_HOOK(GetInt, 0x0040c060)
// RE_HOOK(GetPoint, 0x0040c0a0)
// RE_HOOK(SetString, 0x0040c0f0)
// RE_HOOK(SetInt, 0x0040c140)
// RE_HOOK(SetPoint, 0x0040c180)

// MFC helper: tells the runtime-class system that CRegistryHandler derives from CObject.
static CRuntimeClass* __stdcall CRegistryHandler_GetBaseClass()  // 0x0040b8c0
{
    return RUNTIME_CLASS(CObject);
}

const CRuntimeClass CRegistryHandler::classCRegistryHandler = {
    "CRegistryHandler", sizeof(CRegistryHandler), 0xFFFF, NULL, &CRegistryHandler_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_CRegistryHandler(RUNTIME_CLASS(CRegistryHandler));

// MFC boilerplate: returns this class's runtime-class record.
// 0x0040b8f0
CRuntimeClass* CRegistryHandler::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CRegistryHandler::classCRegistryHandler;
}

// Helper: duplicate a C string with operator new[] (returns NULL on OOM or NULL input).
static char* RegDupString(LPCSTR src)
{
    if (src == NULL)
        return NULL;
    size_t len = strlen(src) + 1;
    char* copy = (char*)operator new(len);
    if (copy != NULL)
        memcpy(copy, src, len);
    return copy;
}

// Not opened yet: initialize handles to NULL so destructor never closes garbage.
// 0x0040b900
CRegistryHandler::CRegistryHandler()
{
    m_valid = FALSE;
    m_company = NULL;
    m_product = NULL;
    m_version = NULL;
    m_hMachine = NULL;
    m_hUser = NULL;
}

// Closes any open keys and frees the name copies.
// 0x0040b990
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

// Remembers copies of the three names, builds "SOFTWARE\<company>\<product>\<version>", creates /
// opens that key under HKEY_CURRENT_USER (full access) and opens it read-only under
// HKEY_LOCAL_MACHINE. Returns TRUE if both worked (cleans up on partial failure).
// 0x0040ba40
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

    m_company = RegDupString(company);
    m_product = RegDupString(product);
    m_version = RegDupString(version);

    if (m_company != NULL && m_product != NULL && m_version != NULL) {
        char key[256];
        int n = _snprintf(key, sizeof(key), "SOFTWARE\\%s\\%s\\%s", m_company, m_product, m_version);
        if (n < 0 || n >= (int)sizeof(key))
            return FALSE;
        key[sizeof(key) - 1] = '\0';

        DWORD disposition = 0;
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

// Like Open, but only for HKEY_CURRENT_USER (the kit's own settings key).
// 0x0040bcc0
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

    m_company = RegDupString(company);
    m_product = RegDupString(product);
    m_version = RegDupString(version);

    if (m_company != NULL && m_product != NULL && m_version != NULL) {
        char key[256];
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
    }
    return FALSE;
}

// Reads a value of up to "size" bytes into "data". Returns FALSE if not open, not found, or ERROR_MORE_DATA.
// 0x0040bf30
BOOL CRegistryHandler::Query(BOOL machine, LPCSTR name, BYTE* data, DWORD size)
{
    if (!m_valid || name == NULL || data == NULL)
        return FALSE;

    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL)
        return FALSE;

    DWORD cb = size;
    DWORD type = 0;
    LONG rc = RegQueryValueExA(key, name, NULL, &type, data, &cb);
    if (rc != ERROR_SUCCESS)
        return FALSE;
    if ((type == REG_SZ || type == REG_EXPAND_SZ) && size > 0)
        data[size - 1] = '\0';
    return TRUE;
}

// Reads a 4-byte number.
// 0x0040bf90
BOOL CRegistryHandler::QueryInt(BOOL machine, LPCSTR name, int* value)
{
    if (!m_valid || value == NULL)
        return FALSE;
    return Query(machine, name, (BYTE*)value, 4);
}

// Reads an 8-byte point (x, y).
// 0x0040bfc0
BOOL CRegistryHandler::QueryPoint(BOOL machine, LPCSTR name, POINT* value)
{
    if (!m_valid || value == NULL)
        return FALSE;
    return Query(machine, name, (BYTE*)value, 8);
}

// Reads a string; if it is missing, stores "def" as the value and copies it safely into "buffer".
// 0x0040bff0
void CRegistryHandler::GetString(BOOL machine, LPCSTR name, char* buffer, DWORD size, LPCSTR def)
{
    if (buffer == NULL || size == 0)
        return;

    if (!m_valid) {
        if (def != NULL)
            lstrcpynA(buffer, def, (int)size);
        else
            buffer[0] = '\0';
        return;
    }

    if (!Query(machine, name, (BYTE*)buffer, size)) {
        if (def != NULL) {
            SetString(machine, name, def);
            lstrcpynA(buffer, def, (int)size);
        } else {
            buffer[0] = '\0';
        }
    } else {
        buffer[size - 1] = '\0';
    }
}

// Reads a number; if it is missing, stores "def" and returns that instead.
// 0x0040c060
void CRegistryHandler::GetInt(BOOL machine, LPCSTR name, int* value, int def)
{
    if (value == NULL)
        return;
    if (m_valid) {
        if (!QueryInt(machine, name, value)) {
            SetInt(machine, name, def);
            *value = def;
        }
    } else {
        *value = def;
    }
}

// Reads a point; if it is missing, stores "def" and returns that instead.
// 0x0040c0a0
void CRegistryHandler::GetPoint(BOOL machine, LPCSTR name, POINT* value, const POINT* def)
{
    if (value == NULL)
        return;
    if (m_valid) {
        if (!QueryPoint(machine, name, value)) {
            if (def != NULL) {
                SetPoint(machine, name, def);
                *value = *def;
            }
        }
    } else if (def != NULL) {
        *value = *def;
    }
}

// Stores a string value (REG_SZ), including its terminating zero.
// 0x0040c0f0
BOOL CRegistryHandler::SetString(BOOL machine, LPCSTR name, LPCSTR value)
{
    if (!m_valid || name == NULL || value == NULL)
        return FALSE;

    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL)
        return FALSE;

    DWORD len = (DWORD)strlen(value) + 1;
    return RegSetValueExA(key, name, 0, REG_SZ, (const BYTE*)value, len) == ERROR_SUCCESS;
}

// Stores a number (REG_DWORD).
// 0x0040c140
BOOL CRegistryHandler::SetInt(BOOL machine, LPCSTR name, int value)
{
    if (!m_valid || name == NULL)
        return FALSE;
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL)
        return FALSE;
    return RegSetValueExA(key, name, 0, REG_DWORD, (const BYTE*)&value, 4) == ERROR_SUCCESS;
}

// Stores a point as 8 raw bytes (REG_BINARY).
// 0x0040c180
BOOL CRegistryHandler::SetPoint(BOOL machine, LPCSTR name, const POINT* value)
{
    if (!m_valid || name == NULL || value == NULL)
        return FALSE;
    HKEY key = machine ? m_hMachine : m_hUser;
    if (key == NULL)
        return FALSE;
    return RegSetValueExA(key, name, 0, REG_BINARY, (const BYTE*)value, 8) == ERROR_SUCCESS;
}
