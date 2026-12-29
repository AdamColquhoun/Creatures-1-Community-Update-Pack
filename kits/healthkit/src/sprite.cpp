// ---- Overview (plain English) ----
// The sprite class (see sprite.h): creating, loading (.bmp or archived .spr), archiving, flipping and
// drawing small 8-bit pictures. Rows are stored bottom-up like a .bmp, padded to 4 bytes (m_stride).
//
// HealthKit.exe (Creatures 1 applet "Health Kit") sprite (reconstruction; queue 8 Sprite A, queue groups 8-9 prep 2026-12-12). Class
// declaration: src/sprite.h. Generated with refs/sprite/ref.cpp from one table by archive/match/gen_sprite_g8_9.py. Owner's Kit's ten
// members (applets/ownerskit refs/sprite/ref.cpp, read-only, its FINAL version) copied verbatim, LoadFile with strchr for strrchr;
// every one identical (masked) to this program's bytes but that import (archive/logs/verify-ported-g8-9.log). NEW (from the
// disassembly, same log section 3): operator>> 0x0040e510, the second constructor 0x0040e5c0, CreateFromBits 0x0040e7c0, Create
// 0x0040e850, FlipVertical 0x0040ece0, Mirror 0x0040edc0.
// Expanded from IMPLEMENT_SERIAL(CSprite, CObject, 0) (MFC 4.0, _AFXDLL; its operator>>(CArchive&, CSprite*&) 0x0040e510 is in the
// program, unreferenced, and written out below). Compiler-generated, not reconstructed as source: 0x0040e4d0 _GetBaseClass (the static
// function below), 0x0040e4e0 / 0x0040e4f0 the AFX_CLASSINIT initializer (static object 0x00416990), 0x0040e5a0 the scalar deleting
// destructor, the EH funclets 0x0040e4c2 (CreateObject: CObject::operator delete 0x004013b0), 0x0040e58e / 0x0040e634 / 0x0040e6ae
// (the two constructors / destructor: ~CObject 0x00401390), 0x0040eb36 / 0x0040eb3e / 0x0040eb46 / 0x0040eb58 (Load: m_strFileName's
// ~CString, ~CException 0x004040a0, ~CFileException 0x004041e0, ~CFile) and 0x0040ec7d / 0x0040ec85 / 0x0040ec8d / 0x0040ec95 /
// 0x0040eca7 (LoadSerialized: ~CArchive + the same four), and the inline CFileException constructor of the locals (as in CDIB::Load).
// The out-of-line CException / CFileException / CObject copies sit in CDIBPal's file (0x00401370..0x004042bf).
#include <windows.h>
#include <string.h>
#include "sprite.h"
#include "dib.h"

// RE_CLASS(CSprite)
// RE_HOOK(CreateObject, 0x0040e460)
// RE_HOOK(GetRuntimeClass, 0x0040e500)
// RE_HOOK(operator>>, 0x0040e510)
// RE_HOOK(CSprite, 0x0040e530)
// RE_HOOK(CSprite, 0x0040e5c0)
// RE_HOOK(~CSprite, 0x0040e640)
// RE_HOOK(SerializeBits, 0x0040e6c0)
// RE_HOOK(CreateFromBits, 0x0040e7c0)
// RE_HOOK(Create, 0x0040e850)
// RE_HOOK(LoadFile, 0x0040e8b0)
// RE_HOOK(Load, 0x0040e960)
// RE_HOOK(LoadSerialized, 0x0040eb60)
// RE_HOOK(GetPixelAddress, 0x0040ecb0)
// RE_HOOK(FlipVertical, 0x0040ece0)
// RE_HOOK(Mirror, 0x0040edc0)
// RE_HOOK(Draw, 0x0040eea0)

static CRuntimeClass* __stdcall CSprite_GetBaseClass()  // 0x0040e4d0
{
    return RUNTIME_CLASS(CObject);
}

const CRuntimeClass CSprite::classCSprite = {"CSprite", sizeof(CSprite), 0, &CSprite::CreateObject, &CSprite_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_CSprite(RUNTIME_CLASS(CSprite));  // 0x00416990

// MFC plumbing: creates an object for the run-time class system.
// 0x0040e460
CObject* __stdcall CSprite::CreateObject()
{
    return new CSprite;
}

// MFC plumbing: run-time type information.
// 0x0040e500
CRuntimeClass* CSprite::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CSprite::classCSprite;
}

// MFC plumbing: reads a CSprite pointer from an archive.
// 0x0040e510
CArchive& AFXAPI operator>>(CArchive& ar, CSprite*& pOb)
{
    pOb = (CSprite*)ar.ReadObject(RUNTIME_CLASS(CSprite));
    return ar;
}

// Constructor: an empty sprite.
// 0x0040e530
CSprite::CSprite()
{
    m_width = 0;
    m_height = 0;
    m_stride = 0;
    m_pBits = NULL;
    m_bMyBits = TRUE;
}

// Constructor that wraps an existing pixel block (borrowed, not freed by this sprite).
// 0x0040e5c0
CSprite::CSprite(int width, int height, BYTE* pBits)
{
    m_bMyBits = FALSE;
    m_width = width;
    m_height = height;
    m_pBits = pBits;
    m_stride = (width + 3) & ~3;
}

// Destructor: frees the pixels if this sprite owns them.
// 0x0040e640
CSprite::~CSprite()
{
    if (m_bMyBits != 0 && m_pBits != NULL) {
        delete[] m_pBits;
        m_pBits = NULL;
    }
}

// Archive layout of one sprite: DWORD stride, DWORD height, WORD width, then height * stride pixels.
// When reading, pBits (if given) is a shared block to read the pixels into, so that all frames of a
// sprite file share one allocation.
// 0x0040e6c0
void CSprite::SerializeBits(CArchive& ar, BYTE* pBits)
{
    if (ar.IsStoring())
    {
        ar.Write(&m_stride, 8);
        WORD width = (WORD)m_width;
        if (ar.m_lpBufMax < ar.m_lpBufCur + sizeof(WORD))
        {
            ar.Flush();
        }
        *(WORD*)ar.m_lpBufCur = width;
        ar.m_lpBufCur += sizeof(WORD);
        ar.Write(m_pBits, m_height * m_stride);
    }
    else
    {
        ar.Read(&m_stride, 8);
        if (ar.m_lpBufMax < ar.m_lpBufCur + sizeof(WORD))
        {
            ar.FillBuffer(sizeof(WORD) - (UINT)(ar.m_lpBufMax - ar.m_lpBufCur));
        }
        WORD width = *(WORD*)ar.m_lpBufCur;
        ar.m_lpBufCur += sizeof(WORD);
        m_width = width;
        if (m_pBits != NULL && m_bMyBits)
        {
            delete[] m_pBits;
            m_pBits = NULL;
        }
        if (pBits == NULL)
        {
            UINT byteCount = (UINT)(m_height * m_stride);
            if (byteCount == 0)
                return;
            m_pBits = new BYTE[byteCount];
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
}

// Makes the sprite from a copy of the given pixels.
// 0x0040e7c0
BOOL CSprite::CreateFromBits(int width, int height, const BYTE* pBits)
{
    if (width <= 0 || height <= 0 || pBits == NULL)
        return FALSE;
    m_width = width;
    m_stride = (width + 3) & ~3;
    m_height = height;
    if (m_pBits != NULL && m_bMyBits) {
        delete[] m_pBits;
        m_pBits = NULL;
    }
    m_bMyBits = TRUE;
    UINT byteCount = (UINT)(m_stride * m_height);
    m_pBits = new BYTE[byteCount];
    if (m_pBits == NULL) {
        return FALSE;
    }
    memcpy(m_pBits, pBits, byteCount);
    return TRUE;
}

// Makes an empty (uninitialised) sprite of the given size.
// 0x0040e850
void CSprite::Create(int width, int height)
{
    if (width <= 0 || height <= 0) {
        if (m_pBits != NULL && m_bMyBits)
            delete[] m_pBits;
        m_pBits = NULL;
        m_width = 0;
        m_height = 0;
        m_stride = 0;
        return;
    }
    m_width = width;
    m_height = height;
    m_stride = (width + 3) & ~3;
    if (m_pBits != NULL && m_bMyBits) {
        delete[] m_pBits;
        m_pBits = NULL;
    }
    m_bMyBits = TRUE;
    m_pBits = new BYTE[m_stride * m_height];
}

// Loads a sprite, choosing the format by the file name's extension: ".bmp" or ".spr".
// 0x0040e8b0
BOOL CSprite::LoadFile(LPCSTR pszFileName)
{
    if (pszFileName == NULL)
        return FALSE;
    const char* pszExt = strrchr(pszFileName, '.');
    if (pszExt == NULL) {
        return FALSE;
    }
    if (_stricmp(pszExt, ".bmp") == 0) {
        return Load(pszFileName);
    }
    if (_stricmp(pszExt, ".spr") == 0) {
        return LoadSerialized(pszFileName);
    }
    return FALSE;
}

// Loads an 8-bit .bmp as a sprite (respects bfOffBits / biClrUsed per R-HLT-14).
// 0x0040e960
BOOL CSprite::Load(LPCSTR pszFileName)
{
    CFile file;
    CFileException e;
    BITMAPFILEHEADER bfh;
    BITMAPINFOHEADER bih;
    LPCSTR pszMessage = NULL;
    BOOL result = FALSE;

    if (pszFileName == NULL) {
        return FALSE;
    }
    if (!file.Open(pszFileName, CFile::modeRead | CFile::shareDenyWrite, &e)) {
        if (!e.ReportError(0, 0)) {
            pszMessage = "Failed to open file.";
        }
    }
    else if (file.Read(&bfh, sizeof(BITMAPFILEHEADER)) != sizeof(BITMAPFILEHEADER)) {
        pszMessage = "Failed to read file.";
    }
    else if (file.Read(&bih, sizeof(BITMAPINFOHEADER)) != sizeof(BITMAPINFOHEADER)) {
        pszMessage = "Failed to read file.";
    }
    else if (bfh.bfType != 0x4d42 || bih.biSize < sizeof(BITMAPINFOHEADER)) {
        pszMessage = "Failed to read file.";
    }
    else if (bih.biBitCount != 8) {
        pszMessage = "256 colour bit map required.";
    }
    else if (bih.biWidth <= 0 || bih.biHeight <= 0 || bfh.bfOffBits >= bfh.bfSize) {
        pszMessage = "Failed to read file.";
    }
    else {
        UINT stride = (bih.biWidth + 3U) & 0xfffffffc;
        UINT expectedSize = stride * (UINT)bih.biHeight;
        UINT fileDataSize = bfh.bfSize - bfh.bfOffBits;
        UINT readSize = (fileDataSize < expectedSize) ? fileDataSize : expectedSize;
        // FIXED (R-HLT-14): seek directly to bfOffBits instead of assuming a 256-entry colour table.
        file.Seek(bfh.bfOffBits, CFile::begin);
        if (m_pBits != NULL && m_bMyBits) {
            delete[] m_pBits;
            m_pBits = NULL;
        }
        m_width = bih.biWidth;
        m_height = bih.biHeight;
        m_stride = stride;
        m_bMyBits = TRUE;
        m_pBits = new BYTE[expectedSize];
        if (m_pBits != NULL) {
            if (readSize < expectedSize)
                memset(m_pBits, 0, expectedSize);
            if (file.Read(m_pBits, readSize) == readSize) {
                file.Close();
                result = TRUE;
            }
            else {
                delete[] m_pBits;
                m_pBits = NULL;
                pszMessage = "Failed to read file";
            }
        }
    }

    if (pszMessage != NULL) {
        AfxMessageBox(pszMessage, 0, 0);
    }
    return result;
}

// Loads a sprite stored by SerializeBits in a file of its own.
// 0x0040eb60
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

// Address of pixel (x, y), y counted from the top. NULL when x or y is too large; negative values are
// not caught.
// 0x0040ecb0
BYTE* CSprite::GetPixelAddress(int x, int y)
{
    if (m_pBits != NULL && x >= 0 && x < m_width && y >= 0 && y < m_height) {
        return m_pBits + x + ((m_height - y) - 1) * m_stride;
    }
    return NULL;
}

// Turns the sprite upside down (game .spr pictures are stored top-down). Only called from
// CAddObjectPage::AddSpriteItem, which is itself dead code.
// 0x0040ece0
BOOL CSprite::FlipVertical()
{
    if (m_pBits == NULL || m_height <= 0 || m_stride == 0)
        return FALSE;
    int rows = m_height;
    UINT stride = m_stride;
    UINT size = stride * (UINT)rows;
    BYTE* pNew = new BYTE[size];
    if (pNew == NULL) {
        return FALSE;
    }
    BYTE* src = m_pBits - stride + size;
    BYTE* dst = pNew;
    while (rows != 0) {
        rows--;
        memcpy(dst, src, stride);
        dst += stride;
        src -= stride;
    }
    if (m_bMyBits == 0) {
        memcpy(m_pBits, pNew, size);
        delete[] pNew;
    } else {
        delete[] m_pBits;
        m_pBits = pNew;
    }
    return TRUE;
}

// Mirrors the sprite left to right. Dead code.
// 0x0040edc0
BOOL CSprite::Mirror()
{
    if (m_pBits == NULL || m_height <= 0 || m_stride == 0)
        return FALSE;
    UINT stride = m_stride;
    int rows = m_height;
    UINT size = stride * (UINT)rows;
    BYTE* pNew = new BYTE[size];
    if (pNew == NULL) {
        return FALSE;
    }
    BYTE* src = m_pBits;
    BYTE* dst = pNew;
    for (int r = 0; r < rows; r++) {
        for (int x = 0; x < m_width; x++) {
            dst[x] = src[m_width - 1 - x];
        }
        src += stride;
        dst += stride;
    }
    if (m_bMyBits == 0) {
        memcpy(m_pBits, pNew, size);
        delete[] pNew;
    } else {
        delete[] m_pBits;
        m_pBits = pNew;
    }
    return TRUE;
}

// Draws the sprite into a picture with its top-left corner at *pPos; with pClip, only that rectangle
// of the destination is drawn. transparent: colour 0 pixels are skipped. Rows are copied from the
// bottom row upwards (both pictures are stored bottom-up).
// FIXED (R-HLT-13): clip strictly against both source sprite and destination DIB bounds.
// 0x0040eea0
void CSprite::Draw(CDIB* pDst, BOOL transparent, POINT* pPos, RECT* pClip)
{
    if (pDst == NULL || pPos == NULL || m_pBits == NULL || pDst->m_pBMI == NULL || pDst->m_pBits == NULL)
        return;

    int dibWidth = pDst->m_pBMI->bmiHeader.biWidth;
    int dibHeight = pDst->m_pBMI->bmiHeader.biHeight;
    if (dibWidth <= 0 || dibHeight <= 0 || m_width <= 0 || m_height <= 0)
        return;

    int dstLeft = pPos->x;
    int dstTop = pPos->y;
    int dstRight = dstLeft + m_width;
    int dstBottom = dstTop + m_height;

    if (pClip != NULL) {
        if (pClip->left > dstLeft) dstLeft = pClip->left;
        if (pClip->top > dstTop) dstTop = pClip->top;
        if (pClip->right < dstRight) dstRight = pClip->right;
        if (pClip->bottom < dstBottom) dstBottom = pClip->bottom;
    }

    if (dstLeft < 0) dstLeft = 0;
    if (dstTop < 0) dstTop = 0;
    if (dstRight > dibWidth) dstRight = dibWidth;
    if (dstBottom > dibHeight) dstBottom = dibHeight;

    int srcX = dstLeft - pPos->x;
    int srcY = dstTop - pPos->y;
    int width = dstRight - dstLeft;
    int height = dstBottom - dstTop;

    if (srcX < 0) {
        width += srcX;
        dstLeft -= srcX;
        srcX = 0;
    }
    if (srcY < 0) {
        height += srcY;
        dstTop -= srcY;
        srcY = 0;
    }
    if (srcX + width > m_width)
        width = m_width - srcX;
    if (srcY + height > m_height)
        height = m_height - srcY;

    if (width <= 0 || height <= 0)
        return;

    BYTE* pSrc = GetPixelAddress(srcX, srcY + height - 1);
    BYTE* pDstBits = pDst->GetPixelAddress(dstLeft, dstTop + height - 1);
    if (pSrc == NULL || pDstBits == NULL)
        return;

    int srcStride = m_stride;
    int dstStride = (dibWidth + 3) & ~3;
    if (!transparent) {
        for (int row = 0; row < height; row++) {
            memcpy(pDstBits, pSrc, (size_t)width);
            pSrc += srcStride;
            pDstBits += dstStride;
        }
    } else {
        for (int row = 0; row < height; row++) {
            const BYTE* s = pSrc;
            BYTE* d = pDstBits;
            for (int col = 0; col < width; col++) {
                BYTE pixel = s[col];
                if (pixel != 0)
                    d[col] = pixel;
            }
            pSrc += srcStride;
            pDstBits += dstStride;
        }
    }
}
