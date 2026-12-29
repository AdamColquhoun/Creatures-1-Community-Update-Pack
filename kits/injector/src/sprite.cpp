// ---- Overview (plain English) ----
// CSprite: a small 8-bit (256-colour) picture that can be drawn into a larger CDIB, either opaque or
// with colour 0 treated as transparent. In the Injector it holds each object's picture (read from the
// .cob file by SerializeBits) and the empty canvas Alima.bmp (read by Load). Rows are stored bottom-up,
// the way Windows DIBs are, each padded to a multiple of 4 bytes (the stride).
// Injector.exe (Creatures 1 applet "Object Injector") sprite (reconstruction; queue 9 scaffold, the reference bodies are refs/sprite/ref.cpp). Class declaration: src/sprite.h.
// Expanded from IMPLEMENT_SERIAL(CSprite, CObject, 0) (MFC 4.0, _AFXDLL; the macro's operator>>(CArchive&, CSprite*&) is not in the
// program: nothing referenced it). Compiler-generated, not reconstructed as source: 0x004045c0 _GetBaseClass (the static function
// below), 0x004045d0 / 0x004045e0 the AFX_CLASSINIT initializer (static object 0x0040e6cc), 0x00404670 the scalar deleting
// destructor, the EH funclets 0x004045b2 (CreateObject: CObject::operator delete 0x00401360), 0x0040465e / 0x004046fe (constructor /
// destructor: ~CObject 0x00401340). Load's EH funclets 0x004049e6 / 0x004049ee / 0x004049f6 / 0x00404a08 (m_strFileName's
// ~CString, ~CException 0x00403620, ~CFileException 0x00403920, ~CFile) and the inline CFileException constructor of its local (as in
// CDIB::Load). Score Kit's CFileException copies (its CSprite span) are in Injector's CObjectInjectorDlg file.
#include <windows.h>
#include <string.h>
#include "sprite.h"
#include "dib.h"

// RE_CLASS(CSprite)
// RE_HOOK(CreateObject, 0x00404550)
// RE_HOOK(GetRuntimeClass, 0x004045f0)
// RE_HOOK(CSprite, 0x00404600)
// RE_HOOK(~CSprite, 0x00404690)
// RE_HOOK(SerializeBits, 0x00404710)
// RE_HOOK(Load, 0x00404810)
// RE_HOOK(GetPixelAddress, 0x00404a10)
// RE_HOOK(Draw, 0x00404a40)

// MFC plumbing (IMPLEMENT_SERIAL): base class and run-time class record, schema 0.
static CRuntimeClass* __stdcall CSprite_GetBaseClass()  // 0x004045c0
{
    return RUNTIME_CLASS(CObject);
}

const CRuntimeClass CSprite::classCSprite = {"CSprite", sizeof(CSprite), 0, &CSprite::CreateObject, &CSprite_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_CSprite(RUNTIME_CLASS(CSprite));  // 0x0040e6cc

// Factory function used by MFC's run-time class system.
// 0x00404550
CObject* __stdcall CSprite::CreateObject()
{
    return new CSprite;
}

// MFC run-time type information: says "I am a CSprite".
// 0x004045f0
CRuntimeClass* CSprite::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CSprite::classCSprite;
}

// Constructor: no pixels yet (the size fields are left unset until a load).
// 0x00404600
CSprite::CSprite()
{
    m_width = 0;
    m_height = 0;
    m_stride = 0;
    m_pBits = NULL;
    m_bMyBits = TRUE;
}

// Destructor: frees the pixels if this sprite owns them.
// 0x00404690
CSprite::~CSprite()
{
    if (m_bMyBits && m_pBits != NULL) {
        delete[] m_pBits;
        m_pBits = NULL;
    }
}

// Writes or reads the picture in a .cob file: stride and height as two raw 32-bit ints, the width as
// a WORD, then height * stride bytes of pixel rows. When loading, pBits may supply the memory (used by
// CPhasedSprite's frames); otherwise the sprite allocates its own.
// 0x00404710
void CSprite::SerializeBits(CArchive& ar, BYTE* pBits)
{
    if (ar.IsStoring())
    {
        if (m_pBits == NULL || m_stride < 0 || m_height < 0)
        {
            int zero[2] = {0, 0};
            WORD zeroW = 0;
            ar.Write(zero, sizeof(zero));
            if (ar.m_lpBufMax < ar.m_lpBufCur + 2)
                ar.Flush();
            *(WORD*)ar.m_lpBufCur = zeroW;
            ar.m_lpBufCur += 2;
            return;
        }
        ar.Write(&m_stride, 2 * sizeof(int));

        WORD width = (WORD)m_width;
        if (ar.m_lpBufMax < ar.m_lpBufCur + 2)
            ar.Flush();
        *(WORD*)ar.m_lpBufCur = width;
        ar.m_lpBufCur += 2;

        ar.Write(m_pBits, (UINT)(m_height * m_stride));
        return;
    }

    // reads m_stride and m_height in one go (they are adjacent members)
    if (ar.Read(&m_stride, 2 * sizeof(int)) != 2 * sizeof(int))
    {
        m_stride = 0;
        m_height = 0;
        m_width = 0;
        return;
    }

    if (ar.m_lpBufMax < ar.m_lpBufCur + 2)
        ar.FillBuffer((UINT)(ar.m_lpBufCur - ar.m_lpBufMax) + 2);
    WORD width = *(WORD*)ar.m_lpBufCur;
    ar.m_lpBufCur += 2;
    m_width = width;

    if (m_pBits != NULL && m_bMyBits)
    {
        delete[] m_pBits;
        m_pBits = NULL;
    }

    // R-INJ-35: validate stride, height, and width before allocating/reading pixel data.
    if (m_stride < 0 || m_height < 0 || m_width < 0 || m_width > m_stride ||
        m_stride > 16384 || m_height > 16384 ||
        (m_stride > 0 && (UINT)m_height > 0x04000000U / (UINT)m_stride))
    {
        m_stride = 0;
        m_height = 0;
        m_width = 0;
        return;
    }

    UINT totalBytes = (UINT)(m_height * m_stride);
    if (totalBytes == 0)
    {
        return;
    }

    if (pBits == NULL)
    {
        m_pBits = new BYTE[totalBytes];
        if (m_pBits == NULL)
        {
            m_stride = 0;
            m_height = 0;
            m_width = 0;
            return;
        }
        m_bMyBits = TRUE;
    }
    else
    {
        m_bMyBits = FALSE;
        m_pBits = pBits;
    }

    if (ar.Read(m_pBits, totalBytes) != totalBytes)
    {
        if (m_bMyBits)
        {
            delete[] m_pBits;
            m_pBits = NULL;
        }
        m_stride = 0;
        m_height = 0;
        m_width = 0;
    }
}

// Loads an uncompressed 256-colour .bmp file as the sprite (the Injector's canvas background).
// 0x00404810
BOOL CSprite::Load(LPCSTR pszFileName)
{
    if (pszFileName == NULL)
        return FALSE;

    CFile file;
    CFileException e;

    if (!file.Open(pszFileName, CFile::modeRead | CFile::shareDenyWrite, &e)) {
        if (!e.ReportError())
            AfxMessageBox("Failed to open file.", MB_OK, 0);
        return FALSE;
    }

    BITMAPFILEHEADER bfh;
    if (file.Read(&bfh, sizeof(bfh)) != sizeof(bfh) || bfh.bfType != 0x4D42) {
        AfxMessageBox("Failed to read file.", MB_OK, 0);
        file.Close();
        return FALSE;
    }

    BITMAPINFOHEADER bih;
    if (file.Read(&bih, sizeof(bih)) != sizeof(bih) || bih.biSize < sizeof(BITMAPINFOHEADER)) {
        AfxMessageBox("Failed to read file.", MB_OK, 0);
        file.Close();
        return FALSE;
    }

    if (bih.biBitCount != 8 || bih.biCompression != BI_RGB) {
        AfxMessageBox("256 colour bit map required.", MB_OK, 0);
        file.Close();
        return FALSE;
    }

    BOOL topDown = (bih.biHeight < 0);
    int width = bih.biWidth;
    int height = topDown ? -bih.biHeight : bih.biHeight;
    if (width <= 0 || height <= 0 || width > 16384 || height > 16384) {
        AfxMessageBox("Failed to read file.", MB_OK, 0);
        file.Close();
        return FALSE;
    }
    int stride = (width + 3) & ~3;
    if ((UINT)height > 0x04000000U / (UINT)stride) {
        AfxMessageBox("Failed to read file.", MB_OK, 0);
        file.Close();
        return FALSE;
    }
    UINT size = (UINT)(height * stride);

    // R-INJ-27: respect bfOffBits (also supports <256 palette entries and top-down BMPs).
    DWORD fileLen = file.GetLength();
    if (bfh.bfOffBits < sizeof(BITMAPFILEHEADER) + bih.biSize || bfh.bfOffBits >= fileLen) {
        AfxMessageBox("Failed to read file.", MB_OK, 0);
        file.Close();
        return FALSE;
    }
    file.Seek((LONG)bfh.bfOffBits, CFile::begin);

    if (m_pBits != NULL && m_bMyBits) {
        delete[] m_pBits;
        m_pBits = NULL;
    }
    m_bMyBits = TRUE;
    m_pBits = new BYTE[size];
    if (m_pBits == NULL) {
        file.Close();
        return FALSE;
    }

    if (!topDown) {
        if (file.Read(m_pBits, size) != size) {
            delete[] m_pBits;
            m_pBits = NULL;
            AfxMessageBox("Failed to read file", MB_OK, 0);
            file.Close();
            return FALSE;
        }
    } else {
        for (int y = height - 1; y >= 0; y--) {
            BYTE* row = m_pBits + y * stride;
            if (file.Read(row, (UINT)stride) != (UINT)stride) {
                delete[] m_pBits;
                m_pBits = NULL;
                AfxMessageBox("Failed to read file", MB_OK, 0);
                file.Close();
                return FALSE;
            }
        }
    }

    m_width = width;
    m_height = height;
    m_stride = stride;
    file.Close();
    return TRUE;
}

// Address of pixel (x, y) with y counted from the TOP (rows are stored bottom-up).
// 0x00404a10
BYTE* CSprite::GetPixelAddress(int x, int y)
{
    if (m_pBits != NULL && x >= 0 && y >= 0 && x < m_width && y < m_height) {
        return m_pBits + (m_height - y - 1) * m_stride + x;
    }
    return NULL;
}

// Draws the sprite into pDst with its top-left corner at *pPos. With pClip only the part inside that
// rectangle (in pDst coordinates) is drawn. transparent: pixels of colour 0 are skipped.
// 0x00404a40
void CSprite::Draw(CDIB* pDst, BOOL transparent, POINT* pPos, RECT* pClip)
{
    // R-INJ-23: clip cleanly against both source sprite and destination canvas dimensions.
    if (pDst == NULL || pPos == NULL || m_pBits == NULL || pDst->m_pBits == NULL || pDst->m_pBMI == NULL) {
        return;
    }
    if (m_width <= 0 || m_height <= 0 || m_stride <= 0) {
        return;
    }

    int dstCanvasWidth = pDst->m_pBMI->bmiHeader.biWidth;
    int dstCanvasHeight = pDst->m_pBMI->bmiHeader.biHeight;
    if (dstCanvasWidth <= 0 || dstCanvasHeight <= 0) {
        return;
    }

    int left = pPos->x;
    int top = pPos->y;
    int right = pPos->x + m_width;
    int bottom = pPos->y + m_height;

    if (pClip != NULL) {
        if (left < pClip->left) left = pClip->left;
        if (top < pClip->top) top = pClip->top;
        if (right > pClip->right) right = pClip->right;
        if (bottom > pClip->bottom) bottom = pClip->bottom;
    }

    if (left < 0) left = 0;
    if (top < 0) top = 0;
    if (right > dstCanvasWidth) right = dstCanvasWidth;
    if (bottom > dstCanvasHeight) bottom = dstCanvasHeight;

    int drawWidth = right - left;
    int drawHeight = bottom - top;
    if (drawWidth <= 0 || drawHeight <= 0) {
        return;
    }

    int srcX = left - pPos->x;
    int srcY = top - pPos->y;
    if (srcX < 0 || srcY < 0 || srcX + drawWidth > m_width || srcY + drawHeight > m_height) {
        return;
    }

    // Start at the BOTTOM row of the clipped area (rows are stored bottom-up) and walk up.
    BYTE* srcRow = GetPixelAddress(srcX, srcY + drawHeight - 1);
    BYTE* dstRow = pDst->GetPixelAddress(left, top + drawHeight - 1);
    if (srcRow == NULL || dstRow == NULL) {
        return;
    }

    int srcStride = m_stride;
    int dstStride = (dstCanvasWidth + 3) & ~3;

    if (!transparent) {
        for (int row = 0; row < drawHeight; row++) {
            memcpy(dstRow, srcRow, (size_t)drawWidth);
            srcRow += srcStride;
            dstRow += dstStride;
        }
    } else {
        for (int row = 0; row < drawHeight; row++) {
            BYTE* s = srcRow;
            BYTE* d = dstRow;
            for (int x = 0; x < drawWidth; x++) {
                BYTE c = *s++;
                if (c != 0) {
                    *d = c;
                }
                d++;
            }
            srcRow += srcStride;
            dstRow += dstStride;
        }
    }
}
