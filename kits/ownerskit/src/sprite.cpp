// ---- Overview (plain English) ----
// The sprite's functions (see sprite.h): create / destroy, archive the pixels, load from a .bmp
// or .spr file, find a pixel and draw into a bitmap. Pixel rows are stored bottom-up like a .bmp,
// each padded to a multiple of 4 bytes (m_stride).
//
// OwnersKit.exe (Creatures 1 applet "Owner's Kit") sprite (reconstruction; queue 6, ticks 6-7 prep 2026-12-06). Class declaration:
// src/sprite.h. The ten members are Breeder's Kit's (Funeral Kit's eight + LoadFile / LoadSerialized) byte for byte modulo addresses.
// Ported from applets/breederskit refs/sprite/ref.cpp (read-only, its FINAL version), every address re-keyed by
// archive/match/rekey_g6_7.py (checked: archive/logs/verify-ported-g6.log; the ten members byte-identical to Breeder's Kit's modulo
// relocations / call targets). Breeder's Kit's stale Funeral Kit addresses in this prose were rewritten by hand; its ParseNumber
// (0x0040c230, absent here) was dropped.
// Expanded from IMPLEMENT_SERIAL(CSprite, CObject, 0) (MFC 4.0, _AFXDLL; the macro's operator>>(CArchive&, CSprite*&) is not in the
// program: nothing referenced it). Compiler-generated, not reconstructed as source: 0x004051d0 _GetBaseClass (the static function
// below), 0x004051e0 / 0x004051f0 the AFX_CLASSINIT initializer (static object 0x00412830), 0x00405280 the scalar deleting
// destructor, the EH funclets 0x004051c2 (CreateObject: CObject::operator delete 0x004022a0), 0x0040526e / 0x0040530e (constructor /
// destructor: ~CObject 0x00402320), 0x004056a6 / 0x004056ae / 0x004056b6 / 0x004056c8 (Load: m_strFileName's ~CString,
// ~CException 0x004022d0, ~CFileException 0x00402440, ~CFile) and 0x004057ed / 0x004057f5 / 0x004057fd / 0x00405805 / 0x00405817
// (LoadSerialized: the same four + ~CArchive), and the inline CFileException constructor of the locals (as in CDIB::Load). The
// out-of-line CException / CFileException / CObject copies sit at the end of COwnerSheet's file (0x00402290..0x004024bf).
#include <windows.h>
#include <string.h>
#include "sprite.h"
#include "dib.h"

// RE_CLASS(CSprite)
// RE_HOOK(CreateObject, 0x00405160)
// RE_HOOK(GetRuntimeClass, 0x00405200)
// RE_HOOK(CSprite, 0x00405210)
// RE_HOOK(~CSprite, 0x004052a0)
// RE_HOOK(SerializeBits, 0x00405320)
// RE_HOOK(LoadFile, 0x00405420)
// RE_HOOK(Load, 0x004054d0)
// RE_HOOK(LoadSerialized, 0x004056d0)
// RE_HOOK(GetPixelAddress, 0x00405820)
// RE_HOOK(Draw, 0x00405850)

// MFC helper: tells the runtime-class system that CSprite derives from CObject.
static CRuntimeClass* __stdcall CSprite_GetBaseClass()  // 0x004051d0
{
    return RUNTIME_CLASS(CObject);
}

const CRuntimeClass CSprite::classCSprite = {"CSprite", sizeof(CSprite), 0, &CSprite::CreateObject, &CSprite_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_CSprite(RUNTIME_CLASS(CSprite));  // 0x00412830

// MFC factory function (DECLARE_SERIAL style).
// 0x00405160
CObject* __stdcall CSprite::CreateObject()
{
    return new CSprite;
}

// MFC boilerplate: returns this class's runtime-class record.
// 0x00405200
CRuntimeClass* CSprite::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CSprite::classCSprite;
}

// Empty sprite that will own its pixel memory.
// 0x00405210
CSprite::CSprite()
{
    // Layout: +0x00 vptr (CObject 0x0040e1c0, then CSprite_vftable 0x0040e9e8,
    // both compiler-generated), +0x04 m_pBits, +0x08 m_bMyBits.
    m_pBits = NULL;
    m_bMyBits = TRUE;
}

// Frees the pixels if this sprite owns them.
// 0x004052a0
CSprite::~CSprite()
{
    if (m_bMyBits && m_pBits != NULL) {
        delete[] m_pBits;
        m_pBits = NULL;
    }
}

// Saves or loads the sprite: stride and height (8 raw bytes), width (16 bits), then the pixels.
// When loading, pBits can give a ready-made block to read the pixels into (NULL = allocate).
// 0x00405320
void CSprite::SerializeBits(CArchive& ar, BYTE* pBits)
{
    if (ar.IsStoring())
    {
        ar.Write(&m_stride, 8);

        // The 16-bit width is put straight into the archive's buffer (what CArchive's << does
        // inline): make room first if the buffer is full.
        WORD width = (WORD)m_width;
        if (ar.m_lpBufMax < ar.m_lpBufCur + 2)
        {
            ar.Flush();
        }
        *(WORD*)ar.m_lpBufCur = width;
        ar.m_lpBufCur += 2;

        ar.Write(m_pBits, m_height * m_stride);
        return;
    }

    // Loading mirrors the above; the width is taken straight from the archive's buffer.
    ar.Read(&m_stride, 8);

    if (ar.m_lpBufMax < ar.m_lpBufCur + 2)
    {
        ar.FillBuffer((UINT)(ar.m_lpBufCur - ar.m_lpBufMax) + 2);
    }
    WORD width = *(WORD*)ar.m_lpBufCur;
    ar.m_lpBufCur += 2;
    m_width = width;

    if (m_pBits != NULL && m_bMyBits != 0)
    {
        delete[] m_pBits;
    }

    if (pBits == NULL)
    {
        // (If the allocation fails the pixels are not read, leaving the archive out of step.)
        m_pBits = new BYTE[m_height * m_stride];
        if (m_pBits == NULL)
        {
            return;
        }
        m_bMyBits = TRUE;
    }
    else
    {
        m_bMyBits = FALSE;
        m_pBits = pBits;
    }

    ar.Read(m_pBits, m_height * m_stride);
}

// Loads a picture file, choosing the reader by its extension: ".bmp" or ".spr" (exact, lower case).
// 0x00405420
BOOL CSprite::LoadFile(LPCSTR pszFileName)
{
    const char* pszExt = strrchr(pszFileName, '.');
    if (pszExt == NULL) {
        return FALSE;
    }
    if (strcmp(pszExt, ".bmp") == 0) {
        return Load(pszFileName);
    }
    if (strcmp(pszExt, ".spr") == 0) {
        return LoadSerialized(pszFileName);
    }
    return FALSE;
}

// Loads an 8-bit .bmp file into the sprite. Shows a message box and returns FALSE on problems.
// 0x004054d0
BOOL CSprite::Load(LPCSTR pszFileName)
{
    CFile file;
    CFileException e;
    BITMAPFILEHEADER bfh;
    BITMAPINFOHEADER bih;
    BYTE palette[0x400];

    if (!file.Open(pszFileName, CFile::modeRead | CFile::shareDenyWrite, &e)) {
        if (!e.ReportError(0, 0)) {
            AfxMessageBox("Failed to open file.", 0, 0);
        }
        return FALSE;
    }

    if (file.Read(&bfh, sizeof(BITMAPFILEHEADER)) != sizeof(BITMAPFILEHEADER) ||
        bfh.bfType != 0x4d42 ||
        bfh.bfOffBits < sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER) + 0x400 ||
        bfh.bfSize <= bfh.bfOffBits) {
        AfxMessageBox("Failed to read file.", 0, 0);
        return FALSE;
    }

    if (file.Read(&bih, sizeof(BITMAPINFOHEADER)) != sizeof(BITMAPINFOHEADER)) {
        AfxMessageBox("Failed to read file.", 0, 0);
        return FALSE;
    }

    if (bih.biBitCount != 8) {
        AfxMessageBox("256 colour bit map required.", 0, 0);
        return FALSE;
    }

    m_width = bih.biWidth;
    m_height = bih.biHeight;
    m_stride = (bih.biWidth + 3) & ~3;

    // The 256-entry colour table is read and thrown away: sprites use the page's palette.
    if (file.Read(palette, 0x400) != 0x400) {
        AfxMessageBox("Failed to read file.", 0, 0);
        return FALSE;
    }

    if (bfh.bfOffBits != sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER) + 0x400)
        file.Seek(bfh.bfOffBits, CFile::begin);

    // Pixel byte count from the file header (file size minus pixel offset).
    UINT size = bfh.bfSize - bfh.bfOffBits;

    if (m_pBits != NULL && m_bMyBits != 0) {
        delete[] m_pBits;
        m_pBits = NULL;
    }
    m_bMyBits = TRUE;

    m_pBits = new BYTE[size];
    if (m_pBits == NULL) {
        return FALSE;
    }

    if (file.Read(m_pBits, size) != size) {
        delete[] m_pBits;
        m_pBits = NULL;
        AfxMessageBox("Failed to read file", 0, 0);
        return FALSE;
    }

    file.Close();
    return TRUE;
}

// Loads a ".spr" file: just the archived sprite data (see SerializeBits).
// 0x004056d0
BOOL CSprite::LoadSerialized(LPCSTR pszFileName)
{
    CFile file;
    CFileException e;

    if (!file.Open(pszFileName, CFile::modeRead | CFile::shareDenyWrite, &e)) {
        if (!e.ReportError()) {
            AfxMessageBox("Failed to open file.", MB_OK, 0);
        }
        return FALSE;
    }

    CArchive ar(&file, CArchive::load, 0x1000, NULL);
    SerializeBits(ar, NULL);
    ar.Flush();
    file.Close();
    return TRUE;
}

// Returns the address of pixel (x, y), y counted from the top, or NULL if x or y is too large.
// Negative values are not checked.
// 0x00405820
BYTE* CSprite::GetPixelAddress(int x, int y)
{
    if (m_pBits != NULL && x >= 0 && x < m_width && y >= 0 && y < m_height) {
        return m_pBits + x + ((m_height - y) - 1) * m_stride;
    }
    return NULL;
}

// Copies the sprite into pDst with its top-left corner at *pPos, clipped to pClip (if given),
// the sprite bounds, and the destination DIB bounds. With "transparent", pixels of colour 0 are
// skipped so the background shows through.
// 0x00405850
void CSprite::Draw(CDIB* pDst, BOOL transparent, POINT* pPos, RECT* pClip)
{
    if (pDst == NULL || pPos == NULL || m_pBits == NULL || pDst->m_pBMI == NULL || pDst->m_pBits == NULL)
        return;

    int dstWidth = pDst->m_pBMI->bmiHeader.biWidth;
    int dstHeight = pDst->m_pBMI->bmiHeader.biHeight;
    if (m_width <= 0 || m_height <= 0 || dstWidth <= 0 || dstHeight <= 0)
        return;

    // Start with the destination rectangle where the sprite lands.
    int left = pPos->x;
    int top = pPos->y;
    int right = left + m_width;
    int bottom = top + m_height;

    if (pClip != NULL) {
        if (pClip->left > left) left = pClip->left;
        if (pClip->top > top) top = pClip->top;
        if (pClip->right < right) right = pClip->right;
        if (pClip->bottom < bottom) bottom = pClip->bottom;
    }

    // Clip to destination DIB bounds.
    if (left < 0) left = 0;
    if (top < 0) top = 0;
    if (right > dstWidth) right = dstWidth;
    if (bottom > dstHeight) bottom = dstHeight;

    int srcX = left - pPos->x;
    int srcY = top - pPos->y;
    int width = right - left;
    int rows = bottom - top;

    if (srcX < 0) {
        left -= srcX;
        width += srcX;
        srcX = 0;
    }
    if (srcY < 0) {
        top -= srcY;
        rows += srcY;
        srcY = 0;
    }
    if (srcX + width > m_width)
        width = m_width - srcX;
    if (srcY + rows > m_height)
        rows = m_height - srcY;

    if (width <= 0 || rows <= 0)
        return;

    // Start at the bottom row of the area in both pictures (rows are stored bottom-up), and walk
    // forward in memory, which is upwards in the picture.
    BYTE* pSrc = GetPixelAddress(srcX, srcY + rows - 1);
    BYTE* pDest = pDst->GetPixelAddress(left, top + rows - 1);
    if (pSrc == NULL || pDest == NULL)
        return;

    int srcStride = m_stride;
    UINT dstStride = (dstWidth + 3U) & 0xfffffffc;
    if (transparent == 0) {
        while (rows-- != 0) {
            memcpy(pDest, pSrc, (size_t)width);
            pSrc += srcStride;
            pDest += dstStride;
        }
    } else {
        while (rows-- != 0) {
            BYTE* s = pSrc;
            BYTE* d = pDest;
            for (int n = width; n != 0; n--) {
                BYTE pixel = *s++;
                if (pixel != 0)
                    *d = pixel;
                d++;
            }
            pSrc += srcStride;
            pDest += dstStride;
        }
    }
}

