// ---- Overview (plain English) ----
// CItem: the base of one object in a .cob object file: its picture (a CSprite) and two strings (name
// and description). CShopItem adds the counts and the CAOS scripts. This file also reads / writes the
// picture and strings in MFC's archive (binary file) format.
// Injector.exe (Creatures 1 applet "Object Injector") object item CItem (reconstruction; tick 12 scaffold: every hooked member starts as
// the placeholder body, the reference bodies are in refs/items/item_ref.cpp). Class declaration: src/item.h.
// Expanded from IMPLEMENT_SERIAL(CItem, CObject, 1) (MFC 4.0, _AFXDLL; the macro's operator>>(CArchive&, CItem*&) is not in the
// program: nothing referenced it). Compiler-generated, not reconstructed as source: 0x00401070 _GetBaseClass (the static function
// below), 0x00401080 / 0x00401090 the AFX_CLASSINIT initializer (static object 0x0040e6c0), 0x00401150 the scalar deleting destructor,
// the EH funclets 0x00401062 (CreateObject: CObject::operator delete 0x00401360), 0x00401122 / 0x0040112d / 0x00401142 (constructor:
// ~CString m_description / m_name, ~CObject 0x00401340), 0x004011ea / 0x004011f5 / 0x0040120a (destructor: the same), 0x004012ec
// (Serialize: CObject::operator delete of the new CSprite block). The inline MFC CObject copies 0x00401320..0x00401380 (CObject's
// scalar deleting destructor, ~CObject, Serialize, operator delete, AssertValid, Dump) sit at the end of this file: every CObject-derived
// class of Injector uses them.
#include <windows.h>
#include "item.h"
#include "sprite.h"

// RE_CLASS(CItem)
// RE_HOOK(CreateObject, 0x00401000)
// RE_HOOK(GetRuntimeClass, 0x004010a0)
// RE_HOOK(CItem, 0x004010b0)
// RE_HOOK(~CItem, 0x00401170)
// RE_HOOK(Serialize, 0x00401220)
// RE_HOOK(Draw, 0x00401300)

// MFC plumbing (IMPLEMENT_SERIAL): base class and run-time class record, schema 1.
static CRuntimeClass* __stdcall CItem_GetBaseClass()  // 0x00401070
{
    return RUNTIME_CLASS(CObject);  // MFC40 data ordinal 1627
}

const CRuntimeClass CItem::classCItem = {"CItem", sizeof(CItem), 1, &CItem::CreateObject, &CItem_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_CItem(RUNTIME_CLASS(CItem));  // 0x0040e6c0

// Factory function used by MFC's run-time class system.
// 0x00401000
CObject* __stdcall CItem::CreateObject()
{
    return new CItem;
}

// MFC run-time type information: says "I am a CItem".
// 0x004010a0
CRuntimeClass* CItem::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CItem::classCItem;
}

// Constructor: no picture, no canvas yet.
// 0x004010b0
CItem::CItem()
{
    m_pCanvas = NULL;
    m_pSprite = NULL;
}

// Destructor: deletes the picture.
// 0x00401170
CItem::~CItem()
{
    delete m_pSprite;
    m_description.Empty();
    m_name.Empty();
}

// Writes or reads the item's tail in the .cob file: the sprite (stride, height, width, pixel rows),
// then the name and the description as MFC strings (a length byte, or 0xFF + a 16-bit length, then the
// characters).
// 0x00401220
void CItem::Serialize(CArchive& ar)
{
    if (ar.IsStoring()) {
        // R-INJ-34: NULL-check m_pSprite before saving so a missing sprite does not crash.
        if (m_pSprite != NULL) {
            m_pSprite->SerializeBits(ar, NULL);
        } else {
            int zero[2] = {0, 0};
            WORD zeroW = 0;
            ar.Write(zero, sizeof(zero));
            ar << zeroW;
        }
        operator<<(ar, m_name);
        operator<<(ar, m_description);
    } else {
        // R-INJ-34: free old m_pSprite directly instead of checking m_pCanvas.
        if (m_pSprite != NULL) {
            delete m_pSprite;
            m_pSprite = NULL;
        }
        CSprite* pSprite = new CSprite;
        m_pSprite = pSprite;
        if (pSprite != NULL) {
            pSprite->SerializeBits(ar, NULL);
            operator>>(ar, m_name);
            operator>>(ar, m_description);
        }
    }
}

// Draws the item's picture into a DIB at *pPos (transparent: colour 0 is not drawn).
// 0x00401300
void CItem::Draw(CDIB* pDst, POINT* pPos, BOOL transparent)
{
    if (m_pSprite != NULL) {
        m_pSprite->Draw(pDst, transparent, pPos, NULL);
    }
}
