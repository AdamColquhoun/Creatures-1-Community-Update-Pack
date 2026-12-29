// ---- Overview (plain English) ----
// A picture with two strings. Archive layout: the picture (CSprite::SerializeBits), then name, then description.
//
// FuneralKit.exe (Creatures 1 applet "Funeral Kit") item CItem (reconstruction; ticks 1-4 scaffold (queue 1), ported from
// applets/injector: every hooked member starts as the placeholder body, the reference bodies are in refs/items/item_ref.cpp). Class declaration: src/item.h.
// Expanded from IMPLEMENT_SERIAL(CItem, CObject, 1) (MFC 4.0, _AFXDLL; the macro's operator>>(CArchive&, CItem*&) is not in the
// program: nothing referenced it). Compiler-generated, not reconstructed as source: 0x0040a760 _GetBaseClass (the static function
// below), 0x0040a770 / 0x0040a780 the AFX_CLASSINIT initializer (static object 0x00411804), 0x0040a840 the scalar deleting destructor,
// the EH funclets 0x0040a752 (CreateObject: CObject::operator delete 0x00401670), 0x0040a812 / 0x0040a81d / 0x0040a832 (constructor:
// ~CString m_description / m_name, ~CObject 0x00401650), 0x0040a8da / 0x0040a8e5 / 0x0040a8fa (destructor: the same), 0x0040a9dc
// (Serialize: CObject::operator delete of the new CSprite block). The inline MFC CObject copies 0x00401630..0x00401690 (CObject's
// scalar deleting destructor, ~CObject, Serialize, operator delete, AssertValid, Dump) are NOT in this file in Funeral Kit: they end
// its CDIB file (every CObject-derived class uses them).
#include <windows.h>
#include "item.h"
#include "sprite.h"

// RE_CLASS(CItem)
// RE_HOOK(CreateObject, 0x0040a6f0)
// RE_HOOK(GetRuntimeClass, 0x0040a790)
// RE_HOOK(CItem, 0x0040a7a0)
// RE_HOOK(~CItem, 0x0040a860)
// RE_HOOK(Serialize, 0x0040a910)
// RE_HOOK(Draw, 0x0040a9f0)

// MFC run-time type information (serialisable, schema 1).
static CRuntimeClass* __stdcall CItem_GetBaseClass()  // 0x0040a760
{
    return RUNTIME_CLASS(CObject);  // MFC40 data ordinal 1627
}

const CRuntimeClass CItem::classCItem = {"CItem", sizeof(CItem), 1, &CItem::CreateObject, &CItem_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_CItem(RUNTIME_CLASS(CItem));  // 0x00411804

// MFC factory function: makes an empty item.
// 0x0040a6f0
CObject* __stdcall CItem::CreateObject()
{
    return new CItem;
}

// Returns the run-time class record ("CItem").
// 0x0040a790
CRuntimeClass* CItem::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CItem::classCItem;
}

// Constructor: no picture, no canvas.
// 0x0040a7a0
CItem::CItem()
{
    m_pCanvas = NULL;
    m_pSprite = NULL;
}

// Destructor: frees the picture and empties the strings.
// 0x0040a860
CItem::~CItem()
{
    // Compiler-generated, not written here: the CItem_vftable (0x0040f180) store at entry,
    // the SEH frame, and the implicit destruction of m_description (+0x08), m_name (+0x04)
    // and the CObject base after this body.
    delete m_pSprite;           // +0x0c, NULL-tested; CSprite has a virtual dtor (vtable +4, arg 1)
    m_description.Empty();      // +0x08
    m_name.Empty();             // +0x04
}

// Writes or reads the picture, the name and the description.
// 0x0040a910
void CItem::Serialize(CArchive& ar)
{
    if (ar.IsStoring())
    {
        // R-FUN-25: NULL-check m_pSprite; emit empty sprite header if missing so archive stays aligned.
        if (m_pSprite != NULL) {
            m_pSprite->SerializeBits(ar, NULL);
        } else {
            int zero[2] = { 0, 0 };
            WORD w = 0;
            ar.Write(zero, sizeof(zero));
            ar << w;
        }
        ar << m_name;
        ar << m_description;
    }
    else
    {
        // R-FUN-25: always free existing sprite regardless of m_pCanvas, and keep archive aligned on OOM.
        if (m_pSprite != NULL) {
            delete m_pSprite;
            m_pSprite = NULL;
        }
        m_pSprite = new CSprite;
        if (m_pSprite != NULL) {
            m_pSprite->SerializeBits(ar, NULL);
        } else {
            int dims[2] = { 0, 0 };
            WORD width = 0;
            ar.Read(dims, sizeof(dims));
            ar >> width;
            if (dims[0] > 0 && dims[1] > 0) {
                DWORD remaining = (DWORD)dims[0] * (DWORD)dims[1];
                BYTE skip[256];
                while (remaining > 0) {
                    DWORD chunk = remaining > sizeof(skip) ? sizeof(skip) : remaining;
                    ar.Read(skip, chunk);
                    remaining -= chunk;
                }
            }
        }
        ar >> m_name;
        ar >> m_description;
    }
}

// Draws the picture into the given bitmap at *pPos.
// 0x0040a9f0
void CItem::Draw(CDIB* pDst, POINT* pPos, BOOL transparent)
{
    if (m_pSprite != NULL && pDst != NULL && pPos != NULL) {
        m_pSprite->Draw(pDst, transparent, pPos, NULL);
    }
}
