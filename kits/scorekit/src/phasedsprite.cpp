// ---- Overview (plain English) ----
// A set of sprite frames loaded from one .spr file. File layout: WORD frame count, DWORD total pixel bytes,
// then every frame (see CSprite::SerializeBits). All frames' pixels go into one block, either the
// caller's or one this object allocates. Draw shows a chosen frame, or (frame -1) the next one in turn.
// ScoreKit.exe ("Score Kit.exe", Creatures 1 applet) animated sprite (reconstruction; tick 8 scaffold, the reference bodies are refs/sprite/phasedsprite_ref.cpp). Class declaration: src/phasedsprite.h.
// Expanded from IMPLEMENT_SERIAL(CPhasedSprite, CObject, 0) (MFC 4.0, _AFXDLL; the macro's operator>>(CArchive&, CPhasedSprite*&) is
// not in the program: nothing referenced it). Compiler-generated, not reconstructed as source: 0x00404450 _GetBaseClass (the static
// function below), 0x00404460 / 0x00404470 the AFX_CLASSINIT initializer (static object 0x0040c65c), 0x00404520 the scalar deleting
// destructor, the EH funclets 0x00404442 (CreateObject: CObject::operator delete 0x00401320), 0x004044fd / 0x00404512 (constructor:
// ~CObArray / ~CObject 0x00401300), 0x004045e7 / 0x004045fc (destructor: ~CObArray / ~CObject), 0x00404776 (SerializeFrames: CObject::
// operator delete on the new CSprite). The last function of this span, 0x00404870 (a decimal-prefix parser), is CScorePage's.
#include <windows.h>
#include "phasedsprite.h"
#include "sprite.h"

// RE_CLASS(CPhasedSprite)
// RE_HOOK(CreateObject, 0x004043e0)
// RE_HOOK(GetRuntimeClass, 0x00404480)
// RE_HOOK(CPhasedSprite, 0x00404490)
// RE_HOOK(~CPhasedSprite, 0x00404540)
// RE_HOOK(SerializeFrames, 0x00404610)
// RE_HOOK(Draw, 0x004047f0)

// MFC run-time type info: the base class of CPhasedSprite is CObject.
static CRuntimeClass* __stdcall CPhasedSprite_GetBaseClass()  // 0x00404450
{
    return RUNTIME_CLASS(CObject);
}

const CRuntimeClass CPhasedSprite::classCPhasedSprite = {"CPhasedSprite", sizeof(CPhasedSprite), 0, &CPhasedSprite::CreateObject,
                                                         &CPhasedSprite_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_CPhasedSprite(RUNTIME_CLASS(CPhasedSprite));  // 0x0040c65c

// MFC factory: a new, empty frame set.
// 0x004043e0
CObject* __stdcall CPhasedSprite::CreateObject()
{
    return new CPhasedSprite;
}

// Returns the class descriptor above.
// 0x00404480
CRuntimeClass* CPhasedSprite::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CPhasedSprite::classCPhasedSprite;
}

// Constructor: no frames, no pixel block, start at frame 0.
// 0x00404490
CPhasedSprite::CPhasedSprite()
{
    m_bitsSize = 0;
    m_bMyBits = TRUE;
    m_phase = 0;
    m_pBits = NULL;
}

// Destructor: deletes every frame object, then the pixel block if it is this object's own.
// 0x00404540
CPhasedSprite::~CPhasedSprite()
{
    for (int i = 0; i < m_frames.GetSize(); i++) {
        CSprite* pFrame = (CSprite*)m_frames[i];
        if (pFrame != NULL) {
            delete pFrame;
        }
    }
    m_frames.SetSize(0, -1);
    if (m_bMyBits && m_pBits != NULL) {
        ::operator delete(m_pBits);
        m_pBits = NULL;
    }
}

// Save / load the frame set (layout in the overview). Frees any previous frames/owned block before
// loading, validates the block size against the file when allocating, and bounds-checks every frame
// read against m_bitsSize.
// 0x00404610
void CPhasedSprite::SerializeFrames(CArchive& ar, BYTE* pBits)
{
    if (ar.IsStoring())
    {
        WORD count = (WORD)m_frames.GetSize();
        ar.Write(&count, sizeof(WORD));
        DWORD bitsSize = m_bitsSize;
        ar.Write(&bitsSize, sizeof(DWORD));

        for (int i = 0; i < m_frames.GetSize(); i++)
        {
            CSprite* pFrame = (CSprite*)m_frames[i];
            if (pFrame != NULL)
                pFrame->SerializeBits(ar, NULL);
        }
        return;
    }

    for (int j = 0; j < m_frames.GetSize(); j++)
    {
        CSprite* pOld = (CSprite*)m_frames[j];
        if (pOld != NULL)
            delete pOld;
    }
    m_frames.SetSize(0, -1);
    m_phase = 0;

    if (m_pBits != NULL && m_bMyBits)
    {
        ::operator delete(m_pBits);
    }
    m_pBits = NULL;
    m_bitsSize = 0;

    WORD count = 0;
    if (ar.Read(&count, sizeof(WORD)) != sizeof(WORD))
        return;

    DWORD bitsSize = 0;
    if (ar.Read(&bitsSize, sizeof(DWORD)) != sizeof(DWORD))
        return;

    if (pBits == NULL)
    {
        if (bitsSize == 0)
            return;
        if (ar.m_pFile != NULL && bitsSize > ar.m_pFile->GetLength())
            return;
        m_pBits = new BYTE[bitsSize];
        if (m_pBits == NULL)
            return;
        m_bMyBits = TRUE;
    }
    else
    {
        m_bMyBits = FALSE;
        m_pBits = pBits;
    }
    m_bitsSize = bitsSize;
    m_frames.SetSize(count, 0);

    BYTE* p = m_pBits;
    DWORD remaining = m_bitsSize;
    int loaded = 0;
    for (int i = 0; i < count; i++)
    {
        int dims[2] = {0, 0};
        WORD width = 0;
        if (ar.Read(dims, sizeof(dims)) != sizeof(dims) ||
            ar.Read(&width, sizeof(WORD)) != sizeof(WORD)) {
            break;
        }
        int stride = dims[0];
        int height = dims[1];
        if (stride < 0 || height < 0 || (int)width > stride) {
            break;
        }
        if (stride > 0 && (DWORD)height > remaining / (DWORD)stride) {
            break;
        }
        DWORD frameBytes = (DWORD)stride * (DWORD)height;
        CSprite* pFrame = new CSprite;
        if (pFrame == NULL)
            break;
        pFrame->m_stride = stride;
        pFrame->m_height = height;
        pFrame->m_width = width;
        pFrame->m_bMyBits = FALSE;
        pFrame->m_pBits = p;
        if (frameBytes > 0 && ar.Read(p, frameBytes) != frameBytes) {
            delete pFrame;
            break;
        }
        m_frames[loaded++] = pFrame;
        p += frameBytes;
        remaining -= frameBytes;
    }
    if (loaded < count) {
        m_frames.SetSize(loaded, 0);
    }
}

// Draws frame `frame` (ignored if out of range), or with frame -1 the current phase, moving on
// to the next phase (and back to 0 after the last).
// 0x004047f0
void CPhasedSprite::Draw(CDIB* pDst, BOOL transparent, POINT* pPos, RECT* pClip, int frame)
{
    int count = m_frames.GetSize();
    if (count <= 0)
        return;

    if (frame != -1) {
        if (frame >= 0 && frame < count) {
            CSprite* pFrame = (CSprite*)m_frames[frame];
            if (pFrame != NULL)
                pFrame->Draw(pDst, transparent, pPos, pClip);
        }
        return;
    }

    if (m_phase < 0 || m_phase >= count)
        m_phase = 0;

    CSprite* pFrame = (CSprite*)m_frames[m_phase];
    if (pFrame != NULL)
        pFrame->Draw(pDst, transparent, pPos, pClip);

    if (m_phase < count - 1) {
        m_phase++;
        return;
    }
    m_phase = 0;
}
