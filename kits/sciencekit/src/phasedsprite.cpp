// ---- Overview (plain English) ----
// The animation class (see phasedsprite.h): reading all frames from a sprite
// file into one shared block, and drawing the current frame.
//
// ScienceKit.exe (Creatures 1 applet "Science Kit") animated sprite (reconstruction; queue 6 Sprite, queue groups 4-6 prep
// 2026-12-13). Class declaration: src/phasedsprite.h. Generated with refs/sprite/phasedsprite_ref.cpp from one table by
// archive/match/port_g5_6.py: Health Kit's reference (applets/healthkit refs/sprite/phasedsprite_ref.cpp, read-only; there Breeder's
// Kit's seven members verbatim) cut to the six members this program has (Score Kit's set; no LoadFrames / operator>> here), bodies
// verbatim, every address re-keyed (archive/match/rekey_g4_6.py); every member identical (masked) to this program's bytes
// (archive/logs/verify-ported-g4-6.log). Expanded from IMPLEMENT_SERIAL(CPhasedSprite, CObject, 0) (MFC 4.0, _AFXDLL; no operator>> in
// this program). Compiler-generated, not reconstructed as source: 0x0040d9b0 _GetBaseClass (the static function below), 0x0040d9c0 /
// 0x0040d9d0 the AFX_CLASSINIT initializer (static object 0x00416988), 0x0040da80 the scalar deleting destructor, the EH funclets
// 0x0040d9a2 (CreateObject: CObject::operator delete 0x00401ab0), 0x0040da5d / 0x0040da72 (constructor: ~CObArray / ~CObject
// 0x00401d10), 0x0040db47 / 0x0040db5c (destructor: ~CObArray / ~CObject), 0x0040dcd6 (SerializeFrames: CObject::operator delete on
// the new CSprite).
#include <windows.h>
#include "phasedsprite.h"
#include "sprite.h"

// RE_CLASS(CPhasedSprite)
// RE_HOOK(CreateObject, 0x0040d940)
// RE_HOOK(GetRuntimeClass, 0x0040d9e0)
// RE_HOOK(CPhasedSprite, 0x0040d9f0)
// RE_HOOK(~CPhasedSprite, 0x0040daa0)
// RE_HOOK(SerializeFrames, 0x0040db70)
// RE_HOOK(Draw, 0x0040dd50)

// MFC run-time type plumbing: the base class is CObject.
static CRuntimeClass* __stdcall CPhasedSprite_GetBaseClass()  // 0x0040d9b0
{
    return RUNTIME_CLASS(CObject);
}

const CRuntimeClass CPhasedSprite::classCPhasedSprite = {"CPhasedSprite", sizeof(CPhasedSprite), 0, &CPhasedSprite::CreateObject,
                                                         &CPhasedSprite_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_CPhasedSprite(RUNTIME_CLASS(CPhasedSprite));  // 0x00416988

// Lets MFC create a CPhasedSprite from its class record (SERIAL boilerplate).
// 0x0040d940
CObject* __stdcall CPhasedSprite::CreateObject()
{
    return new CPhasedSprite;
}

// Returns the run-time class record (MFC boilerplate).
// 0x0040d9e0
CRuntimeClass* CPhasedSprite::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CPhasedSprite::classCPhasedSprite;
}

// Constructor: no frames, start at frame 0.
// 0x0040d9f0
CPhasedSprite::CPhasedSprite()
{
    m_bMyBits = TRUE;
    m_phase = 0;
    m_pBits = NULL;
}

// Destructor: deletes every frame object, then the shared pixel block if it is ours.
// 0x0040daa0
CPhasedSprite::~CPhasedSprite()
{
    for (int i = 0; i < m_frames.GetSize(); i++) {
        CSprite* pFrame = (CSprite*)m_frames[i];
        if (pFrame != NULL) {
            delete pFrame;
        }
    }
    m_frames.SetSize(0, -1);
    if (m_bMyBits != FALSE && m_pBits != NULL) {
        delete[] m_pBits;
        m_pBits = NULL;
    }
}

// Writes or reads the whole animation. File layout: frame count (2 bytes),
// size of the pixel block (4 bytes), then each frame as written by
// CSprite::SerializeBits. When loading, all frames' pixels are placed one
// after another in a single block (the caller's pBits, or a new one).
// 0x0040db70
void CPhasedSprite::SerializeFrames(CArchive& ar, BYTE* pBits)
{
    if (ar.IsStoring()) {
        ar << (WORD)m_frames.GetSize();
        ar << m_bitsSize;
        for (int i = 0; i < m_frames.GetSize(); i++) {
            CSprite* pFrame = (CSprite*)m_frames[i];
            if (pFrame != NULL)
                pFrame->SerializeBits(ar, NULL);
        }
        return;
    }

    // Free any frames from an earlier load.
    for (int i = 0; i < m_frames.GetSize(); i++) {
        CSprite* pOld = (CSprite*)m_frames[i];
        if (pOld != NULL)
            delete pOld;
    }
    m_frames.SetSize(0, -1);
    m_phase = 0;

    if (m_pBits != NULL && m_bMyBits) {
        delete[] m_pBits;
    }
    m_pBits = NULL;

    WORD count = 0;
    ar >> count;
    ar >> m_bitsSize;
    if (pBits != NULL) {
        m_bMyBits = FALSE;
        m_pBits = pBits;
    } else {
        if (m_bitsSize == 0) {
            m_bMyBits = FALSE;
            return;
        }
        m_pBits = new BYTE[m_bitsSize];
        if (m_pBits == NULL)
            return;
        m_bMyBits = TRUE;
    }

    m_frames.SetSize(count, 0);
    BYTE* p = m_pBits;
    DWORD remaining = m_bitsSize;
    for (int i = 0; i < (int)count; i++) {
        int hdr[2] = {0, 0};
        if (ar.Read(hdr, sizeof(hdr)) != sizeof(hdr)) {
            m_frames.SetSize(i, -1);
            return;
        }
        if (ar.m_lpBufMax < ar.m_lpBufCur + sizeof(WORD))
            ar.FillBuffer((UINT)(ar.m_lpBufCur - ar.m_lpBufMax) + sizeof(WORD));
        if (ar.m_lpBufMax < ar.m_lpBufCur + sizeof(WORD)) {
            m_frames.SetSize(i, -1);
            return;
        }
        WORD width = *(WORD*)ar.m_lpBufCur;
        ar.m_lpBufCur += sizeof(WORD);

        int stride = hdr[0];
        int height = hdr[1];
        // Validate frame dimensions against remaining bytes before reading pixels.
        if (stride < 0 || height < 0 || (stride > 0 && (DWORD)height > remaining / (DWORD)stride)) {
            m_frames.SetSize(i, -1);
            return;
        }
        DWORD frameBytes = (DWORD)stride * (DWORD)height;
        if (frameBytes > 0 && ar.Read(p, frameBytes) != frameBytes) {
            m_frames.SetSize(i, -1);
            return;
        }

        CSprite* pFrame = new CSprite;
        if (pFrame == NULL) {
            m_frames.SetSize(i, -1);
            return;
        }
        pFrame->m_stride = stride;
        pFrame->m_height = height;
        pFrame->m_width = width;
        pFrame->m_bMyBits = FALSE;
        pFrame->m_pBits = p;
        m_frames[i] = pFrame;
        p += frameBytes;
        remaining -= frameBytes;
    }
}

// Draws one frame (0, 1, ...) or, with frame -1, the current phase and then
// advances to the next one, wrapping round to frame 0 after the last.
// 0x0040dd50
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
    } else {
        m_phase = 0;
    }
}
