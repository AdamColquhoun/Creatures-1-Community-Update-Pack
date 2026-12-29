// ---- Overview (plain English) ----
// The sprite: archive / load the pixels and paste them into a bitmap. Archive layout: stride and height as
// two 4-byte ints, width as a WORD, then height * stride pixel bytes.
//
// FuneralKit.exe (Creatures 1 applet "Funeral Kit") sprite (reconstruction; ticks 1-4 scaffold (queue 2), ported from applets/injector; the reference bodies are refs/sprite/ref.cpp). Class declaration: src/sprite.h.
// Expanded from IMPLEMENT_SERIAL(CSprite, CObject, 0) (MFC 4.0, _AFXDLL; the macro's operator>>(CArchive&, CSprite*&) is not in the
// program: nothing referenced it). Compiler-generated, not reconstructed as source: 0x00406450 _GetBaseClass (the static function
// below), 0x00406460 / 0x00406470 the AFX_CLASSINIT initializer (static object 0x0041171c), 0x00406500 the scalar deleting
// destructor, the EH funclets 0x00406442 (CreateObject: CObject::operator delete 0x00401670), 0x004064ee / 0x0040658e (constructor /
// destructor: ~CObject 0x00401650). Load's EH funclets 0x00406876 / 0x0040687e / 0x00406886 / 0x00406898 (m_strFileName's
// ~CString, ~CException 0x004016a0, ~CFileException 0x004017e0, ~CFile) and the inline CFileException constructor of its local (as in
// CDIB::Load). The inline CException / CFileException copies are at the end of Funeral Kit's CDIB file (0x004016a0..).
#include <windows.h>
#include <string.h>
#include "sprite.h"
#include "dib.h"

// RE_CLASS(CSprite)
// RE_HOOK(CreateObject, 0x004063e0)
// RE_HOOK(GetRuntimeClass, 0x00406480)
// RE_HOOK(CSprite, 0x00406490)
// RE_HOOK(~CSprite, 0x00406520)
// RE_HOOK(SerializeBits, 0x004065a0)
// RE_HOOK(Load, 0x004066a0)
// RE_HOOK(GetPixelAddress, 0x004068a0)
// RE_HOOK(Draw, 0x004068d0)

// MFC run-time type information (serialisable, schema 0).
static CRuntimeClass* __stdcall CSprite_GetBaseClass()  // 0x00406450
{
    return RUNTIME_CLASS(CObject);
}

const CRuntimeClass CSprite::classCSprite = {"CSprite", sizeof(CSprite), 0, &CSprite::CreateObject, &CSprite_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_CSprite(RUNTIME_CLASS(CSprite));  // 0x0041171c

// MFC factory function: makes an empty sprite.
// 0x004063e0
CObject* __stdcall CSprite::CreateObject()
{
    return new CSprite;
}

// Returns the run-time class record ("CSprite").
// 0x00406480
CRuntimeClass* CSprite::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CSprite::classCSprite;
}

// Constructor: no pixels yet; any allocated later are its own.
// 0x00406490
CSprite::CSprite()
{
    m_width = 0;
    m_height = 0;
    m_stride = 0;
    m_pBits = NULL;
    m_bMyBits = TRUE;
}

// Destructor: frees the pixels if it owns them.
// 0x00406520
CSprite::~CSprite()
{
    if (m_bMyBits && m_pBits != NULL) {
        ::operator delete(m_pBits);
        m_pBits = NULL;
    }
}

// Writes or reads the sprite (layout in the overview). When reading, pBits may supply memory for the pixels;
// otherwise the sprite allocates its own.
// 0x004065a0
void CSprite::SerializeBits(CArchive& ar, BYTE* pBits)
{
    if (ar.IsStoring())
    {
        if (m_pBits == NULL || m_height <= 0 || m_stride <= 0) {
            int zero[2] = { 0, 0 };
            WORD w = 0;
            ar.Write(zero, sizeof(zero));
            ar << w;
            return;
        }
        ar.Write(&m_stride, 2 * sizeof(int));
        WORD w = (WORD)m_width;
        ar << w;
        ar.Write(m_pBits, m_height * m_stride);
        return;
    }

    // m_stride and m_height are adjacent members: read both at once.
    ar.Read(&m_stride, 2 * sizeof(int));

    WORD width = 0;
    ar >> width;
    m_width = width;

    if (m_pBits != NULL && m_bMyBits) {
        ::operator delete(m_pBits);
        m_pBits = NULL;
    }

    if (m_height <= 0 || m_stride <= 0) {
        m_width = 0;
        m_height = 0;
        m_stride = 0;
        m_bMyBits = TRUE;
        return;
    }

    DWORD totalBytes = (DWORD)m_height * (DWORD)m_stride;
    if (pBits != NULL)
    {
        m_bMyBits = FALSE;
        m_pBits = pBits;
    }
    else
    {
        m_pBits = new BYTE[totalBytes];
        if (m_pBits == NULL)
            return;
        m_bMyBits = TRUE;
    }

    ar.Read(m_pBits, totalBytes);
}

// Loads an 8-bit .bmp file, respecting bfOffBits and biClrUsed (R-FUN-26).
// 0x004066a0
BOOL CSprite::Load(LPCSTR pszFileName)
{
    if (pszFileName == NULL)
        return FALSE;

    CFile file;
    CFileException e;
    BITMAPFILEHEADER bfh;
    BITMAPINFOHEADER bih;
    UINT size;
    LPCSTR pszText;

    if (!file.Open(pszFileName, CFile::modeRead | CFile::shareDenyWrite, &e)) {
        if (e.ReportError()) {
            goto fail;
        }
        pszText = "Failed to open file.";
        goto message;
    }

    if (file.Read(&bfh, sizeof(bfh)) != sizeof(bfh) || bfh.bfType != 0x4D42) {
        pszText = "Failed to read file.";
        goto message;
    }

    if (file.Read(&bih, sizeof(bih)) != sizeof(bih) || bih.biSize < sizeof(BITMAPINFOHEADER)) {
        pszText = "Failed to read file.";
        goto message;
    }

    if (bih.biBitCount != 8 || bih.biWidth <= 0 || bih.biHeight <= 0) {
        pszText = "256 colour bit map required.";
        goto message;
    }

    if (bfh.bfSize <= bfh.bfOffBits) {
        pszText = "Failed to read file.";
        goto message;
    }

    m_width = bih.biWidth;
    m_height = bih.biHeight;
    m_stride = (bih.biWidth + 3) & ~3;

    // R-FUN-26: seek to bfOffBits instead of assuming exactly 40-byte header + 256-entry palette.
    file.Seek(bfh.bfOffBits, CFile::begin);

    size = bfh.bfSize - bfh.bfOffBits;
    {
        UINT minSize = (UINT)m_height * (UINT)m_stride;
        if (size < minSize) {
            pszText = "Failed to read file.";
            goto message;
        }
    }

    if (m_pBits != NULL && m_bMyBits) {
        ::operator delete(m_pBits);
        m_pBits = NULL;
    }
    m_bMyBits = TRUE;
    m_pBits = new BYTE[size];
    if (m_pBits == NULL) {
        goto fail;
    }

    if (file.Read(m_pBits, size) != size) {
        ::operator delete(m_pBits);
        m_pBits = NULL;
        pszText = "Failed to read file";
        goto message;
    }

    file.Close();
    return TRUE;

message:
    AfxMessageBox(pszText, MB_OK, 0);
fail:
    return FALSE;
}

// Address of pixel (x, y), y counted from the top. NULL if out of bounds or no pixel buffer.
// 0x004068a0
BYTE* CSprite::GetPixelAddress(int x, int y)
{
    if (m_pBits == NULL || x < 0 || y < 0 || x >= m_width || y >= m_height)
        return NULL;
    return m_pBits + (m_height - y - 1) * m_stride + x;
}

// Pastes the sprite into pDst with its top-left at *pPos. With pClip, only that rectangle (in pDst coordinates)
// is copied. transparent = TRUE skips colour-0 pixels. Fully clipped against source and destination bounds.
// 0x004068d0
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
        dstX = pClip->left;
        dstY = pClip->top;
        srcY = pClip->top - pPos->y;
        width = pClip->right - dstX;
        srcX = dstX - pPos->x;
        height = pClip->bottom - pClip->top;
    }

    // R-FUN-15: clip against source bounds.
    if (srcX < 0) {
        int d = -srcX;
        srcX = 0;
        dstX += d;
        width -= d;
    }
    if (srcY < 0) {
        int d = -srcY;
        srcY = 0;
        dstY += d;
        height -= d;
    }
    if (srcX + width > m_width)
        width = m_width - srcX;
    if (srcY + height > m_height)
        height = m_height - srcY;

    // R-FUN-15: clip against destination bounds.
    int dstW = pDst->m_pBMI->bmiHeader.biWidth;
    int dstH = pDst->m_pBMI->bmiHeader.biHeight;
    if (dstX < 0) {
        int d = -dstX;
        dstX = 0;
        srcX += d;
        width -= d;
    }
    if (dstY < 0) {
        int d = -dstY;
        dstY = 0;
        srcY += d;
        height -= d;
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

    int stride = m_stride;
    int dstStride = (dstW + 3) & ~3;
    unsigned int uWidth = (unsigned int)width;

    if (!transparent) {
        // Rows go from the bottom one (lowest address) upwards: each step adds one row stride.
        while (height != 0) {
            height--;
            BYTE* s = src;
            BYTE* d = dst;
            for (unsigned int n = uWidth >> 2; n != 0; n--) {
                *(DWORD*)d = *(DWORD*)s;
                s += 4;
                d += 4;
            }
            for (unsigned int n = uWidth & 3; n != 0; n--) {
                *d = *s;
                s++;
                d++;
            }
            src += stride;
            dst += dstStride;
        }
    } else {
        while (height != 0) {
            height--;
            BYTE* s = src;
            BYTE* d = dst;
            for (unsigned int n = uWidth; n != 0; n--) {
                BYTE c = *s++;
                if (c != 0)
                    *d = c;
                d++;
            }
            src += stride;
            dst += dstStride;
        }
    }
}
