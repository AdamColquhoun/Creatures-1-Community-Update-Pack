// ---- Overview (plain English) ----
// One sprite frame (see sprite.h): reading / writing its pixels from a sprite
// file and copying it into a destination bitmap.
//
// ScienceKit.exe (Creatures 1 applet "Science Kit") sprite (reconstruction; queue 6 Sprite, queue groups 4-6 prep 2026-12-13). Class
// declaration: src/sprite.h. Generated with refs/sprite/ref.cpp from one table by archive/match/port_g5_6.py: Health Kit's reference
// (applets/healthkit refs/sprite/ref.cpp, read-only; there Owner's Kit's members verbatim) cut to the seven CSprite members this
// program has (the same set as Score Kit's CSprite; no Load / LoadFile / LoadSerialized / operator>> / NEW members here), bodies
// verbatim, every address re-keyed (archive/match/rekey_g4_6.py); every member identical (masked) to this program's bytes
// (archive/logs/verify-ported-g4-6.log). Expanded from IMPLEMENT_SERIAL(CSprite, CObject, 0) (MFC 4.0, _AFXDLL; no operator>> in this
// program). Compiler-generated, not reconstructed as source: 0x00408e90 _GetBaseClass (the static function below), 0x00408ea0 /
// 0x00408eb0 the AFX_CLASSINIT initializer (static object 0x00416840), 0x00408f40 the scalar deleting destructor, the EH funclets
// 0x00408e82 (CreateObject: CObject::operator delete 0x00401ab0), 0x00408f2e / 0x00408fce (constructor / destructor: ~CObject
// 0x00401d10).
#include <windows.h>
#include <string.h>
#include "sprite.h"
#include "dib.h"

// RE_CLASS(CSprite)
// RE_HOOK(CreateObject, 0x00408e20)
// RE_HOOK(GetRuntimeClass, 0x00408ec0)
// RE_HOOK(CSprite, 0x00408ed0)
// RE_HOOK(~CSprite, 0x00408f60)
// RE_HOOK(SerializeBits, 0x00408fe0)
// RE_HOOK(GetPixelAddress, 0x004090e0)
// RE_HOOK(Draw, 0x00409110)

// MFC run-time type plumbing: the base class is CObject.
static CRuntimeClass* __stdcall CSprite_GetBaseClass()  // 0x00408e90
{
    return RUNTIME_CLASS(CObject);
}

const CRuntimeClass CSprite::classCSprite = {"CSprite", sizeof(CSprite), 0, &CSprite::CreateObject, &CSprite_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_CSprite(RUNTIME_CLASS(CSprite));  // 0x00416840

// Lets MFC create a CSprite from its class record (SERIAL boilerplate).
// 0x00408e20
CObject* __stdcall CSprite::CreateObject()
{
    return new CSprite;
}

// Returns the run-time class record (MFC boilerplate).
// 0x00408ec0
CRuntimeClass* CSprite::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CSprite::classCSprite;
}

// Constructor: no pixels yet.
// 0x00408ed0
CSprite::CSprite()
{
    m_pBits = NULL;
    m_bMyBits = TRUE;
}

// Destructor: frees the pixels only if this frame allocated them itself.
// 0x00408f60
CSprite::~CSprite()
{
    if (m_bMyBits && m_pBits != NULL) {
        delete[] m_pBits;
        m_pBits = NULL;
    }
}

// Writes or reads one frame in a sprite file. Layout: row stride and height
// (two 4-byte ints), width (2 bytes), then stride * height pixel bytes. When
// loading, pBits (if given) is where in the caller's shared block to put the
// pixels; otherwise the frame allocates its own.
// 0x00408fe0
void CSprite::SerializeBits(CArchive& ar, BYTE* pBits)
{
    if (ar.IsStoring())
    {
        ar.Write(&m_stride, 2 * sizeof(int));

        // The width is written straight into the archive buffer (an inlined
        // "ar << WORD"): flush first if fewer than 2 bytes are free.
        WORD w = (WORD)m_width;
        if (ar.m_lpBufMax < ar.m_lpBufCur + sizeof(WORD))
            ar.Flush();
        *(WORD*)ar.m_lpBufCur = w;
        ar.m_lpBufCur += sizeof(WORD);

        if (m_pBits != NULL && m_height > 0 && m_stride > 0)
            ar.Write(m_pBits, m_height * m_stride);
        return;
    }

    int hdr[2] = {0, 0};
    if (ar.Read(hdr, 2 * sizeof(int)) != 2 * sizeof(int))
        return;

    // Inlined "ar >> WORD": refill the buffer if fewer than 2 bytes are left.
    if (ar.m_lpBufMax < ar.m_lpBufCur + sizeof(WORD))
        ar.FillBuffer((UINT)(ar.m_lpBufCur - ar.m_lpBufMax) + sizeof(WORD));
    if (ar.m_lpBufMax < ar.m_lpBufCur + sizeof(WORD))
        return;
    WORD width = *(WORD*)ar.m_lpBufCur;
    ar.m_lpBufCur += sizeof(WORD);

    int stride = hdr[0];
    int height = hdr[1];
    if (stride < 0 || height < 0 || (stride > 0 && (DWORD)height > 0x7fffffffU / (DWORD)stride))
        return;

    m_stride = stride;
    m_height = height;
    m_width = width;

    if (m_pBits != NULL && m_bMyBits) {
        delete[] m_pBits;
    }
    m_pBits = NULL;

    DWORD byteCount = (DWORD)m_height * (DWORD)m_stride;
    if (pBits != NULL)
    {
        m_bMyBits = FALSE;
        m_pBits = pBits;
    }
    else
    {
        if (byteCount == 0) {
            m_bMyBits = FALSE;
            return;
        }
        m_pBits = new BYTE[byteCount];
        if (m_pBits == NULL)
            return;
        m_bMyBits = TRUE;
    }

    if (byteCount > 0)
        ar.Read(m_pBits, byteCount);
}

// Address of pixel (x, y), y counted from the top (rows are stored bottom-up).
// NULL if x or y is negative or out of bounds.
// 0x004090e0
BYTE* CSprite::GetPixelAddress(int x, int y)
{
    if (m_pBits == NULL || x < 0 || y < 0)
        return NULL;
    if (x < m_width && y < m_height) {
        return m_pBits + (m_height - y - 1) * m_stride + x;
    }
    return NULL;
}

// Copies this frame into the bitmap pDst with its top-left corner at *pPos.
// pClip (if given) limits the copy to that rectangle of pDst. With
// "transparent" set, pixels of colour 0 are skipped so the background shows.
// Clips against both source sprite bounds and destination DIB bounds.
// 0x00409110
void CSprite::Draw(CDIB* pDst, BOOL transparent, POINT* pPos, RECT* pClip)
{
    if (pDst == NULL || pDst->m_pBMI == NULL || pDst->m_pBits == NULL || pPos == NULL || m_pBits == NULL)
        return;

    int dstX = pPos->x;
    int dstY = pPos->y;
    int srcX = 0;
    int srcY = 0;
    int width = m_width;
    int height = m_height;

    if (pClip != NULL) {
        if (pClip->left > dstX) {
            int delta = pClip->left - dstX;
            srcX += delta;
            width -= delta;
            dstX = pClip->left;
        }
        if (pClip->top > dstY) {
            int delta = pClip->top - dstY;
            srcY += delta;
            height -= delta;
            dstY = pClip->top;
        }
        if (pClip->right < dstX + width) {
            width = pClip->right - dstX;
        }
        if (pClip->bottom < dstY + height) {
            height = pClip->bottom - dstY;
        }
    }

    // Clip against source sprite bounds.
    if (srcX < 0) {
        dstX -= srcX;
        width += srcX;
        srcX = 0;
    }
    if (srcY < 0) {
        dstY -= srcY;
        height += srcY;
        srcY = 0;
    }
    if (srcX + width > m_width)
        width = m_width - srcX;
    if (srcY + height > m_height)
        height = m_height - srcY;

    // Clip against destination DIB bounds.
    int dstW = pDst->m_pBMI->bmiHeader.biWidth;
    int dstH = pDst->m_pBMI->bmiHeader.biHeight;
    if (dstX < 0) {
        srcX -= dstX;
        width += dstX;
        dstX = 0;
    }
    if (dstY < 0) {
        srcY -= dstY;
        height += dstY;
        dstY = 0;
    }
    if (dstX + width > dstW)
        width = dstW - dstX;
    if (dstY + height > dstH)
        height = dstH - dstY;

    if (width <= 0 || height <= 0)
        return;

    // Start at the lowest row of the area: because rows are stored bottom-up it is
    // the first in memory, and adding the stride then moves one row up.
    BYTE* src = GetPixelAddress(srcX, srcY + height - 1);
    BYTE* dst = pDst->GetPixelAddress(dstX, dstY + height - 1);
    if (src == NULL || dst == NULL)
        return;

    int srcStride = m_stride;
    UINT dstStride = ((UINT)dstW + 3U) & ~3U;
    UINT copyW = (UINT)width;

    if (transparent == 0) {
        while (height != 0) {
            height--;
            memcpy(dst, src, copyW);
            src += srcStride;
            dst += dstStride;
        }
    } else {
        do {
            height--;
            BYTE* s = src;
            BYTE* d = dst;
            UINT n = copyW;
            while (n != 0) {
                n--;
                BYTE c = *s++;
                if (c != 0) {
                    *d = c;
                }
                d++;
            }
            src += srcStride;
            dst += dstStride;
        } while (height != 0);
    }
}
