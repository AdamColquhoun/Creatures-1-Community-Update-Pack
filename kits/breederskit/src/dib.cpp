// ---- Overview (plain English) ----
// Bodies of the CDIB bitmap class: loading a 256-colour .bmp from disk, making a blank one, saving or
// restoring it through an MFC archive, and a few pixel-level helpers. 0x428 bytes = 40-byte header +
// 256 colours x 4 bytes, the fixed size of the header block used everywhere here.
//
// BreedersKit.exe (Creatures 1 applet "Breeder's Kit") device-independent bitmap (reconstruction; queue item 5; ten members ported from Funeral Kit and two helpers reconstructed from the target). Reference bodies are in refs/dib/ref.cpp; class declaration is src/dib.h.
// Expanded from IMPLEMENT_SERIAL(CDIB, CObject, 0) (MFC 4.0, _AFXDLL; the macro's operator>>(CArchive&, CDIB*&) is not in the
// program: nothing referenced it). Compiler-generated, not reconstructed as source: 0x004040a0 _GetBaseClass (the static function
// below), 0x004040b0 / 0x004040c0 the AFX_CLASSINIT initializer (static object 0x00412768; xpvalidate KD06: was 0x004116a8, Funeral Kit's), 0x00404150 the scalar deleting
// destructor, the EH funclets FuneralKit.exe 0x00401062 (CreateObject: CObject::operator delete 0x00401670), 0x00404141 / FuneralKit.exe 0x004011cb (constructor /
// destructor: ~CObject 0x00401650), 0x004044c5 / 0x004044cd / 0x004044d5 / 0x004044e7 (Load: m_strFileName's ~CString, ~CException
// FuneralKit.exe 0x004016a0, ~CFileException FuneralKit.exe 0x004017e0, ~CFile), and the inline CFileException constructor of Load's local (CException() MFC40
// ordinal 336, CString() 486, vtable FuneralKit.exe 0x0040e030, m_cause = none, m_lOsError = -1, m_strFileName = NULL through operator= 762).
// The inline CObject / CException / CFileException copies at the end of this file (FuneralKit.exe 0x00401630..0x0040184f) were indexed in ticks 1-4.
#include <windows.h>
#include <string.h>
#include "dib.h"

// RE_CLASS(CDIB)
// RE_HOOK(CreateObject, 0x00404030)
// RE_HOOK(GetRuntimeClass, 0x004040d0)
// RE_HOOK(CDIB, 0x004040e0)
// RE_HOOK(~CDIB, 0x00404170)
// RE_HOOK(Serialize, 0x00404210)
// RE_HOOK(FreeBits, 0x004042c0)
// RE_HOOK(Load, 0x00404300)
// RE_HOOK(Create, 0x004044f0)
// RE_HOOK(GetPixelAddress, 0x004045f0)
// RE_HOOK(GetRect, 0x00404630)
// RE_HOOK(ScrollBits, 0x00404660)
// RE_HOOK(FillRect, 0x004046d0)

// Runtime-type plumbing: the parent class is CObject.
static CRuntimeClass* __stdcall CDIB_GetBaseClass()  // 0x004040a0
{
    return RUNTIME_CLASS(CObject);
}

const CRuntimeClass CDIB::classCDIB = {"CDIB", sizeof(CDIB), 0, &CDIB::CreateObject, &CDIB_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_CDIB(RUNTIME_CLASS(CDIB));  // 0x00412768 (xpvalidate KD06: was 0x004116a8, FuneralKit.exe's)

// Builds an empty CDIB (MFC dynamic creation / serialisation).
// 0x00404030
CObject* __stdcall CDIB::CreateObject()
{
    return new CDIB;
}

// MFC boilerplate: runtime type record.
// 0x004040d0
CRuntimeClass* CDIB::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CDIB::classCDIB;
}

// Constructor: empty picture; any pixel memory allocated later will be our own.
// 0x004040e0
CDIB::CDIB()
{
    m_pBMI = NULL;
    m_pBits = NULL;
    m_bMyBits = TRUE;
}

// Destructor: frees the pixels (only if we own them) and the header.
// 0x00404170
CDIB::~CDIB()
{
    if (m_bMyBits && m_pBits != NULL) {
        operator delete(m_pBits);
        m_pBits = NULL;
    }
    if (m_pBMI != NULL) {
        operator delete(m_pBMI);
        m_pBMI = NULL;
    }
}

// Saves or loads the picture through an MFC archive: the 0x428-byte header block, then biSizeImage
// bytes of pixels. Not used by anything in this kit, as far as the callers show.
// 0x00404210
void CDIB::Serialize(CArchive& ar)
{
    if (ar.IsStoring()) {
        if (m_pBMI == NULL || m_pBits == NULL) {
            return;
        }
        ar.Write(m_pBMI, 0x428);
        ar.Write(m_pBits, m_pBMI->bmiHeader.biSizeImage);
    } else {
        if (m_pBMI != NULL) {
            delete m_pBMI;
        }
        m_pBMI = (BITMAPINFO*)new BYTE[0x428];
        if (m_pBMI == NULL) {
            return;
        }
        ar.Read(m_pBMI, 0x428);
        if (m_pBits != NULL && m_bMyBits) {
            delete m_pBits;
            m_pBits = NULL;
        }
        m_pBits = new BYTE[m_pBMI->bmiHeader.biSizeImage];
        if (m_pBits == NULL) {
            return;
        }
        m_bMyBits = TRUE;
        ar.Read(m_pBits, m_pBMI->bmiHeader.biSizeImage);
    }
}

// Frees our own pixel memory (does nothing if the pixels belong to someone else, e.g. a DIB section).
// 0x004042c0
BOOL CDIB::FreeBits()
{
    if (m_bMyBits == FALSE || m_pBits == NULL) {
        return FALSE;
    }
    delete m_pBits;
    m_pBits = NULL;
    m_bMyBits = FALSE;
    return TRUE;
}

// Loads a .bmp file: file header, then exactly 0x428 bytes of info header + 256 colours, then the
// pixels (bfSize - bfOffBits bytes). Only 8-bit (256-colour) files are accepted; errors pop up a message.
// 0x00404300
BOOL CDIB::Load(LPCSTR pszFileName)
{
    CFile file;
    CFileException e;
    BITMAPFILEHEADER bfh;
    LPCSTR lpszText;
    UINT size;

    if (!file.Open(pszFileName, CFile::modeRead | CFile::shareDenyWrite, &e)) {
        if (e.ReportError()) {
            goto fail;
        }
        lpszText = "Failed to open file.";
        goto message;
    }

    if (file.Read(&bfh, sizeof(bfh)) != sizeof(bfh)) {
        lpszText = "Failed to read file.";
        goto message;
    }

    if (bfh.bfType != 0x4D42) {  // "BM"
        lpszText = "Invalid bitmap file.";
        goto message;
    }

    if (m_pBMI != NULL) {
        operator delete(m_pBMI);
        m_pBMI = NULL;
    }
    m_pBMI = (BITMAPINFO*)operator new(0x428);
    if (m_pBMI == NULL) {
        goto fail;
    }
    memset(m_pBMI, 0, 0x428);

    if (file.Read(&m_pBMI->bmiHeader, sizeof(BITMAPINFOHEADER)) != sizeof(BITMAPINFOHEADER)) {
        lpszText = "Failed to read file.";
        goto message;
    }

    if (m_pBMI->bmiHeader.biSize < sizeof(BITMAPINFOHEADER) ||
        m_pBMI->bmiHeader.biWidth <= 0 || m_pBMI->bmiHeader.biHeight <= 0) {
        lpszText = "Invalid bitmap header.";
        goto message;
    }

    if (m_pBMI->bmiHeader.biBitCount != 8) {
        lpszText = "256 colour bit map required.";
        goto message;
    }

    if (m_pBMI->bmiHeader.biCompression != BI_RGB) {
        lpszText = "Uncompressed bitmap required.";
        goto message;
    }

    {
        DWORD fileLen = file.GetLength();
        DWORD palOffset = sizeof(BITMAPFILEHEADER) + m_pBMI->bmiHeader.biSize;
        if (bfh.bfOffBits < palOffset || bfh.bfOffBits > fileLen) {
            lpszText = "Invalid bitmap offset.";
            goto message;
        }
        DWORD numColors = m_pBMI->bmiHeader.biClrUsed;
        if (numColors == 0 || numColors > 256) {
            numColors = 256;
        }
        DWORD availPalBytes = bfh.bfOffBits - palOffset;
        DWORD palBytes = numColors * sizeof(RGBQUAD);
        if (palBytes > availPalBytes) {
            palBytes = availPalBytes - (availPalBytes % sizeof(RGBQUAD));
        }
        file.Seek((LONG)palOffset, CFile::begin);
        if (palBytes > 0 && file.Read(m_pBMI->bmiColors, palBytes) != palBytes) {
            lpszText = "Failed to read file.";
            goto message;
        }
        file.Seek((LONG)bfh.bfOffBits, CFile::begin);

        DWORD stride = (DWORD)((m_pBMI->bmiHeader.biWidth + 3) & ~3);
        DWORD expected = stride * (DWORD)m_pBMI->bmiHeader.biHeight;
        DWORD remaining = fileLen - bfh.bfOffBits;
        if (bfh.bfSize > bfh.bfOffBits && bfh.bfSize <= fileLen) {
            size = bfh.bfSize - bfh.bfOffBits;
        } else {
            size = expected;
        }
        if (size == 0 || size > remaining) {
            lpszText = "Failed to read file.";
            goto message;
        }
        if (m_pBMI->bmiHeader.biSizeImage == 0) {
            m_pBMI->bmiHeader.biSizeImage = expected;
        }
    }

    if (m_pBits != NULL && m_bMyBits) {
        operator delete(m_pBits);
        m_pBits = NULL;
    }
    m_bMyBits = TRUE;
    m_pBits = (BYTE*)operator new(size);
    if (m_pBits == NULL) {
        goto fail;
    }

    if (file.Read(m_pBits, size) != size) {
        lpszText = "Failed to read file";
        goto message;
    }

    file.Close();
    return TRUE;

message:
    AfxMessageBox(lpszText, MB_OK, 0);
fail:
    file.Close();
    return FALSE;
}

// Makes a blank (uninitialised pixels) 8-bit picture of the given size using the 256 colours in pColors.
// The width is rounded up to a multiple of 4 so each row is exactly its stored size.
// 0x004044f0
BOOL CDIB::Create(int width, int height, RGBQUAD* pColors)
{
    if (width <= 0 || height <= 0 || pColors == NULL) {
        return FALSE;
    }
    UINT storageWidth = (width + 3U) & 0xfffffffc;

    if (m_pBMI != NULL) {
        operator delete(m_pBMI);
        m_pBMI = NULL;
    }

    m_pBMI = (BITMAPINFO*)operator new(0x428);
    if (m_pBMI == NULL) {
        return FALSE;
    }

    DWORD* pZero = (DWORD*)m_pBMI;
    // 0x10a dwords = 0x428 bytes: zero the whole header + colour table.
    for (int n = 0x10a; n != 0; n--) {
        *pZero = 0;
        pZero++;
    }

    m_pBMI->bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    m_pBMI->bmiHeader.biWidth = storageWidth;
    m_pBMI->bmiHeader.biHeight = height;
    m_pBMI->bmiHeader.biPlanes = 1;
    m_pBMI->bmiHeader.biBitCount = 8;
    m_pBMI->bmiHeader.biCompression = BI_RGB;
    m_pBMI->bmiHeader.biSizeImage = height * storageWidth;
    // 0xece / 0xec4 pixels per metre = about 96 dpi (print resolution hint only).
    m_pBMI->bmiHeader.biXPelsPerMeter = 0xece;
    m_pBMI->bmiHeader.biYPelsPerMeter = 0xec4;
    m_pBMI->bmiHeader.biClrUsed = 0;
    m_pBMI->bmiHeader.biClrImportant = 0;

    // 0x28 = 40 = just past the header: copy the 256 colours.
    DWORD* pDst = (DWORD*)((BYTE*)m_pBMI + 0x28);
    DWORD* pSrc = (DWORD*)pColors;
    for (int n = 0x100; n != 0; n--) {
        *pDst = *pSrc;
        pSrc++;
        pDst++;
    }

    if (m_pBits != NULL && m_bMyBits) {
        operator delete(m_pBits);
        m_pBits = NULL;
    }
    m_bMyBits = TRUE;
    m_pBits = (BYTE*)operator new(m_pBMI->bmiHeader.biSizeImage);

    return m_pBits != NULL;
}

// Address of pixel (x, y), counting y from the TOP of the picture (the rows are stored upside down,
// hence "height - y - 1"). NULL when x or y is out of bounds.
// 0x004045f0
BYTE* CDIB::GetPixelAddress(int x, int y)
{
    if (m_pBMI == NULL || m_pBits == NULL) {
        return NULL;
    }
    int width = m_pBMI->bmiHeader.biWidth;
    if (x >= 0 && x < width) {
        int height = m_pBMI->bmiHeader.biHeight;
        if (y >= 0 && y < height) {
            return m_pBits + ((height - y) - 1) * ((width + 3U) & 0xfffffffc) + x;
        }
    }
    return NULL;
}

// The picture's bounds as a rectangle starting at (0, 0).
// 0x00404630
void CDIB::GetRect(RECT* pRect)
{
    if (pRect == NULL) {
        return;
    }
    if (m_pBMI == NULL) {
        pRect->top = 0;
        pRect->left = 0;
        pRect->bottom = 0;
        pRect->right = 0;
        return;
    }
    pRect->top = 0;
    pRect->left = 0;
    pRect->bottom = m_pBMI->bmiHeader.biHeight;
    pRect->right = m_pBMI->bmiHeader.biWidth;
}

// Shifts every pixel row left (offset < 0) or right (offset > 0) by |offset| pixels.
// Used for scrolling graph-like displays.
// 0x00404660 (inferred name from the caller and byte behavior)
void CDIB::ScrollBits(int offset)
{
    if (m_pBMI == NULL || m_pBits == NULL || offset == 0) {
        return;
    }
    int stride = (m_pBMI->bmiHeader.biWidth + 3) & ~3;
    if (offset <= -stride || offset >= stride) {
        return;
    }
    BYTE* row = m_pBits;
    BYTE* dst;
    BYTE* src;
    int count;
    if (offset < 0) {
        int shift = -offset;
        count = stride - shift;
        dst = row;
        src = row + shift;
    } else {
        count = stride - offset;
        dst = row + offset;
        src = row;
    }
    for (int rows = m_pBMI->bmiHeader.biHeight; rows > 0; --rows) {
        memmove(dst, src, (size_t)count);
        dst += stride;
        src += stride;
    }
}

// Fills a rectangle (right / bottom edges excluded) with one palette colour, clipped to image bounds.
// 0x004046d0 (inferred name from the caller and byte behavior)
void CDIB::FillRect(BYTE index, RECT* pRect)
{
    if (m_pBMI == NULL || m_pBits == NULL || pRect == NULL) {
        return;
    }
    int left = pRect->left < 0 ? 0 : pRect->left;
    int top = pRect->top < 0 ? 0 : pRect->top;
    int right = pRect->right > m_pBMI->bmiHeader.biWidth ? m_pBMI->bmiHeader.biWidth : pRect->right;
    int bottom = pRect->bottom > m_pBMI->bmiHeader.biHeight ? m_pBMI->bmiHeader.biHeight : pRect->bottom;
    if (left >= right || top >= bottom) {
        return;
    }
    UINT width = (UINT)(right - left);
    int height = bottom - top;
    BYTE* bits = GetPixelAddress(left, bottom - 1);
    if (bits == NULL) {
        return;
    }
    int stride = (m_pBMI->bmiHeader.biWidth + 3) & ~3;
    while (height != 0) {
        memset(bits, index, width);
        bits += stride;
        --height;
    }
}
