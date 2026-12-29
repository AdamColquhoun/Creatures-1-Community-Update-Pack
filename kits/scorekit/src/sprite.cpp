// ---- Overview (plain English) ----
// One sprite image, read from a .spr file as part of a CPhasedSprite. Its pixels are stored bottom-up
// with a fixed row length (stride), like a DIB. Draw copies it into a CDIB, either every pixel or skipping
// colour 0 (transparent).
// ScoreKit.exe ("Score Kit.exe", Creatures 1 applet) sprite (reconstruction; tick 8 scaffold, the reference bodies are refs/sprite/ref.cpp). Class declaration: src/sprite.h.
// Expanded from IMPLEMENT_SERIAL(CSprite, CObject, 0) (MFC 4.0, _AFXDLL; the macro's operator>>(CArchive&, CSprite*&) is not in the
// program: nothing referenced it). Compiler-generated, not reconstructed as source: 0x00402ad0 _GetBaseClass (the static function
// below), 0x00402ae0 / 0x00402af0 the AFX_CLASSINIT initializer (static object 0x0040c64c), 0x00402b80 the scalar deleting
// destructor, the EH funclets 0x00402ac2 (CreateObject: CObject::operator delete 0x00401320), 0x00402b6e / 0x00402c0e (constructor /
// destructor: ~CObject 0x00401300). Also in this span but not CSprite's: the CFileException destructor copies 0x00402e80 / 0x00402f00
// (+ funclets 0x00402ee2 / 0x00402ef7 / 0x00402f4a / 0x00402f5f), inline MFC code emitted out of line for CDIB::Load / CScorePage.
#include <windows.h>
#include <string.h>
#include "sprite.h"
#include "dib.h"

// RE_CLASS(CSprite)
// RE_HOOK(CreateObject, 0x00402a60)
// RE_HOOK(GetRuntimeClass, 0x00402b00)
// RE_HOOK(CSprite, 0x00402b10)
// RE_HOOK(~CSprite, 0x00402ba0)
// RE_HOOK(SerializeBits, 0x00402c20)
// RE_HOOK(GetPixelAddress, 0x00402d20)
// RE_HOOK(Draw, 0x00402d50)

// MFC run-time type info: the base class of CSprite is CObject.
static CRuntimeClass* __stdcall CSprite_GetBaseClass()  // 0x00402ad0
{
    return RUNTIME_CLASS(CObject);
}

const CRuntimeClass CSprite::classCSprite = {"CSprite", sizeof(CSprite), 0, &CSprite::CreateObject, &CSprite_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_CSprite(RUNTIME_CLASS(CSprite));  // 0x0040c64c

// MFC factory: a new, empty sprite.
// 0x00402a60
CObject* __stdcall CSprite::CreateObject()
{
    return new CSprite;
}

// Returns the class descriptor above.
// 0x00402b00
CRuntimeClass* CSprite::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CSprite::classCSprite;
}

// Constructor: no pixels yet; size fields are set by SerializeBits.
// 0x00402b10
CSprite::CSprite()
{
    m_stride = 0;
    m_height = 0;
    m_width = 0;
    m_pBits = NULL;
    m_bMyBits = TRUE;
}

// Destructor: frees the pixels if they belong to this sprite (not when they are part of a shared block).
// 0x00402ba0
CSprite::~CSprite()
{
    if (m_bMyBits && m_pBits != NULL) {
        ::operator delete(m_pBits);
        m_pBits = NULL;
    }
}

// Save / load one frame. Layout: int stride, int height (8 raw bytes), WORD width, then height * stride
// pixel bytes. When loading with pBits given, the pixels are read into the caller's block at that place
// (the frame does not own them); with pBits NULL the frame allocates its own.
// 0x00402c20
void CSprite::SerializeBits(CArchive& ar, BYTE* pBits)
{
    if (ar.IsStoring()) {
        ar.Write(&m_stride, 2 * sizeof(int));

        // inline CArchive::operator<<(WORD)
        WORD wWidth = (WORD)m_width;
        if (ar.m_lpBufMax < ar.m_lpBufCur + sizeof(WORD))
            ar.Flush();
        *(WORD*)ar.m_lpBufCur = wWidth;
        ar.m_lpBufCur += sizeof(WORD);

        ar.Write(m_pBits, m_height * m_stride);
        return;
    }

    ar.Read(&m_stride, 2 * sizeof(int));

    // inline CArchive::operator>>(WORD&)
    if (ar.m_lpBufMax < ar.m_lpBufCur + sizeof(WORD))
        ar.FillBuffer((UINT)(ar.m_lpBufCur - ar.m_lpBufMax) + sizeof(WORD));
    WORD width = *(WORD*)ar.m_lpBufCur;
    ar.m_lpBufCur += sizeof(WORD);
    m_width = width;

    if (m_pBits != NULL && m_bMyBits) {
        ::operator delete(m_pBits);
        m_pBits = NULL;
    }

    if (m_stride < 0 || m_height < 0)
        return;

    UINT frameBytes = (UINT)m_height * (UINT)m_stride;
    if (pBits == NULL) {
        m_pBits = new BYTE[frameBytes];
        if (m_pBits == NULL)
            return;
        m_bMyBits = TRUE;
    } else {
        m_bMyBits = FALSE;
        m_pBits = pBits;
    }

    if (frameBytes > 0)
        ar.Read(m_pBits, frameBytes);
}

// Address of pixel (x, y), y counted from the top (rows are stored bottom-up). NULL if out of range.
// 0x00402d20
BYTE* CSprite::GetPixelAddress(int x, int y)
{
    if (m_pBits == NULL || x < 0 || y < 0 || x >= m_width || y >= m_height)
        return NULL;
    return m_pBits + (size_t)(m_height - y - 1) * (size_t)m_stride + x;
}

// Copies the sprite into pDst with its top-left corner at *pPos, clipped to pClip (if provided),
// the source sprite bounds, and the destination DIB bounds.
// 0x00402d50
void CSprite::Draw(CDIB* pDst, BOOL transparent, POINT* pPos, RECT* pClip)
{
    if (pDst == NULL || pDst->m_pBMI == NULL || pDst->m_pBits == NULL || pPos == NULL || m_pBits == NULL)
        return;

    int srcX = 0;
    int srcY = 0;
    int width = m_width;
    int height = m_height;
    int dstX = pPos->x;
    int dstY = pPos->y;

    if (pClip != NULL) {
        if (pClip->left > dstX) {
            srcX += pClip->left - dstX;
            width -= pClip->left - dstX;
            dstX = pClip->left;
        }
        if (pClip->top > dstY) {
            srcY += pClip->top - dstY;
            height -= pClip->top - dstY;
            dstY = pClip->top;
        }
        if (dstX + width > pClip->right)
            width = pClip->right - dstX;
        if (dstY + height > pClip->bottom)
            height = pClip->bottom - dstY;
    }

    // Clip to source sprite bounds.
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

    // Clip to destination DIB bounds.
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

    BYTE* src = GetPixelAddress(srcX, srcY + height - 1);
    BYTE* dst = pDst->GetPixelAddress(dstX, dstY + height - 1);
    if (src == NULL || dst == NULL)
        return;

    int srcStride = m_stride;
    int dstStride = (int)(((UINT)dstW + 3U) & ~3U);

    if (!transparent) {
        for (int row = 0; row < height; row++) {
            memcpy(dst, src, (size_t)width);
            src += srcStride;
            dst += dstStride;
        }
    } else {
        for (int row = 0; row < height; row++) {
            BYTE* s = src;
            BYTE* d = dst;
            for (int col = 0; col < width; col++) {
                BYTE c = *s++;
                if (c != 0)
                    *d = c;
                d++;
            }
            src += srcStride;
            dst += dstStride;
        }
    }
}
