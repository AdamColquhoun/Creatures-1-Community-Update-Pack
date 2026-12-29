// ---- Overview (plain English) ----
// Loading, creating, saving and addressing 256-colour bitmaps (see dib.h).
// Load reads a .bmp file from disk, Create makes a blank one with a given
// colour table, GetPixelAddress finds the byte of one pixel so pages can draw
// directly into the picture.
//
// ScienceKit.exe (Creatures 1 applet "Science Kit") device-independent bitmap (reconstruction; queue 5 DIB, queue groups 4-6 prep
// 2026-12-13). Class declaration: src/dib.h. Generated with refs/dib/ref.cpp from one table by archive/match/port_g5_6.py: Health
// Kit's reference (applets/healthkit refs/dib/ref.cpp, read-only; there Owner's Kit's eleven members verbatim) cut to the ten CDIB
// members this program has (Owner's Kit's minus Save; the same set as Funeral Kit's / Injector's CDIB), bodies verbatim, every address
// re-keyed (archive/match/rekey_g4_6.py); every member identical (masked) to this program's bytes
// (archive/logs/verify-ported-g4-6.log). Expanded from IMPLEMENT_SERIAL(CDIB, CObject, 0) (MFC 4.0, _AFXDLL; no operator>> in this
// program). Compiler-generated, not reconstructed as source: 0x00407bc0 _GetBaseClass (the static function below), 0x00407bd0 /
// 0x00407be0 the AFX_CLASSINIT initializer (static object 0x00416834), 0x00407c70 the scalar deleting destructor, the EH funclets
// 0x00407bb2 (CreateObject: CObject::operator delete 0x00401ab0), 0x00407c61 / 0x00407d1b (constructor / destructor: ~CObject
// 0x00401d10), 0x00407fe5 / 0x00407fed / 0x00407ff5 / 0x00408007 (Load: m_strFileName's ~CString, ~CException 0x004056a0,
// ~CFileException 0x00405a60, ~CFile), and the inline CFileException constructor of Load's local (CException() MFC40 ordinal 336,
// CString() 486, vtable 0x00412798, m_cause = none, m_lOsError = -1, m_strFileName = NULL through operator= 762). The out-of-line
// CObject copies sit in other files (0x00401aa0..0x00401ad0 queue 16's Library line, ~CObject 0x00401d10 queue 7's), the CException /
// CFileException destructor copies 0x004056a0 / 0x00405a60 in queue 23's / queue 24's.
#include <windows.h>
#include <string.h>
#include "dib.h"

// RE_CLASS(CDIB)
// RE_HOOK(CreateObject, 0x00407b50)
// RE_HOOK(GetRuntimeClass, 0x00407bf0)
// RE_HOOK(CDIB, 0x00407c00)
// RE_HOOK(~CDIB, 0x00407c90)
// RE_HOOK(Serialize, 0x00407d30)
// RE_HOOK(FreeBits, 0x00407de0)
// RE_HOOK(Load, 0x00407e20)
// RE_HOOK(Create, 0x00408010)
// RE_HOOK(GetPixelAddress, 0x00408110)
// RE_HOOK(GetRect, 0x00408150)

// MFC run-time type plumbing: CDIB derives from CObject.
static CRuntimeClass* __stdcall CDIB_GetBaseClass()  // 0x00407bc0
{
    return RUNTIME_CLASS(CObject);
}

const CRuntimeClass CDIB::classCDIB = {"CDIB", sizeof(CDIB), 0, &CDIB::CreateObject, &CDIB_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_CDIB(RUNTIME_CLASS(CDIB));  // 0x00416834

// Lets MFC create an empty CDIB from its class record (SERIAL boilerplate).
// 0x00407b50
CObject* __stdcall CDIB::CreateObject()
{
    return new CDIB;
}

// Returns the run-time class record (MFC boilerplate).
// 0x00407bf0
CRuntimeClass* CDIB::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CDIB::classCDIB;
}

// Constructor: no header or pixels yet; any pixels allocated later are ours.
// 0x00407c00
CDIB::CDIB()
{
    m_pBMI = NULL;
    m_pBits = NULL;
    m_bMyBits = TRUE;
}

// Destructor: frees the pixels (only if this object allocated them) and the header.
// 0x00407c90
CDIB::~CDIB()
{
    if (m_bMyBits && m_pBits != NULL) {
        delete[] m_pBits;
        m_pBits = NULL;
    }
    if (m_pBMI != NULL) {
        delete[] (BYTE*)m_pBMI;
        m_pBMI = NULL;
    }
}

// Saves the picture to / restores it from an MFC archive: first the 0x428-byte
// header + colour table (40 + 256*4), then biSizeImage bytes of pixels.
// 0x00407d30
void CDIB::Serialize(CArchive& ar)
{
    if (ar.IsStoring())
    {
        if (m_pBMI != NULL && m_pBits != NULL) {
            ar.Write(m_pBMI, 0x428);
            ar.Write(m_pBits, m_pBMI->bmiHeader.biSizeImage);
        }
        return;
    }

    if (m_pBMI != NULL) {
        delete[] (BYTE*)m_pBMI;
        m_pBMI = NULL;
    }

    m_pBMI = (BITMAPINFO*)new BYTE[0x428];
    if (m_pBMI != NULL)
    {
        ar.Read(m_pBMI, 0x428);

        if (m_pBits != NULL && m_bMyBits) {
            delete[] m_pBits;
            m_pBits = NULL;
        }

        DWORD imageSize = m_pBMI->bmiHeader.biSizeImage;
        if (imageSize == 0) {
            m_pBits = NULL;
            m_bMyBits = FALSE;
            return;
        }
        m_pBits = new BYTE[imageSize];
        if (m_pBits != NULL)
        {
            m_bMyBits = TRUE;
            ar.Read(m_pBits, imageSize);
        }
    }
}

// Frees the pixel memory if this object owns it. Returns FALSE if there was
// nothing of ours to free. Used when the pixels are moved into a DIB section.
// 0x00407de0
BOOL CDIB::FreeBits()
{
    // Layout (src/dib.h, packed): m_pBMI +0x4, m_pBits +0x8 (BYTE*), m_bMyBits +0xc (BOOL)
    if (m_bMyBits == FALSE || m_pBits == NULL) {   // this+0xc tested first, then this+0x8
        return FALSE;
    }
    delete[] m_pBits;
    m_pBits = NULL;          // this+0x8
    m_bMyBits = FALSE;       // this+0xc
    return TRUE;
}

// Reads a 256-colour .bmp file, respecting biSize, biClrUsed and bfOffBits.
// Shows a message box and returns FALSE if the file cannot be opened or read,
// or is not 8 bits per pixel.
// 0x00407e20
BOOL CDIB::Load(LPCSTR pszFileName)
{
    CFile file;
    CFileException fexc;
    BITMAPFILEHEADER bfh;
    LPCSTR pszText = NULL;
    BOOL bResult = FALSE;

    if (pszFileName == NULL)
        return FALSE;

    if (file.Open(pszFileName, CFile::modeRead | CFile::shareDenyWrite, &fexc) == 0) {
        if (fexc.ReportError(0, 0) == 0) {
            pszText = "Failed to open file.";
            goto showMessage;
        }
        return FALSE;
    }

    {
        DWORD fileLen = file.GetLength();
        if (file.Read(&bfh, sizeof(BITMAPFILEHEADER)) != sizeof(BITMAPFILEHEADER)) {
            pszText = "Failed to read file.";
            goto showMessage;
        }
        if (bfh.bfType != 0x4d42 ||
            bfh.bfOffBits < sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER) ||
            bfh.bfOffBits > fileLen) {
            pszText = "Failed to read file.";
            goto showMessage;
        }

        if (m_pBMI != NULL) {
            delete[] (BYTE*)m_pBMI;
            m_pBMI = NULL;
        }
        m_pBMI = (BITMAPINFO*)new BYTE[0x428];
        if (m_pBMI == NULL)
            goto fail;
        memset(m_pBMI, 0, 0x428);

        if (file.Read(&m_pBMI->bmiHeader, sizeof(BITMAPINFOHEADER)) != sizeof(BITMAPINFOHEADER)) {
            pszText = "Failed to read file.";
            goto showMessage;
        }
        DWORD biSize = m_pBMI->bmiHeader.biSize;
        if (biSize < sizeof(BITMAPINFOHEADER) ||
            sizeof(BITMAPFILEHEADER) + biSize > bfh.bfOffBits) {
            pszText = "Failed to read file.";
            goto showMessage;
        }
        if (m_pBMI->bmiHeader.biBitCount != 8) {
            pszText = "256 colour bit map required.";
            goto showMessage;
        }
        if (biSize > sizeof(BITMAPINFOHEADER)) {
            file.Seek((LONG)(sizeof(BITMAPFILEHEADER) + biSize), CFile::begin);
            m_pBMI->bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        }

        // Read whatever palette entries lie between the header and bfOffBits (up to 256).
        DWORD availColorBytes = bfh.bfOffBits - (sizeof(BITMAPFILEHEADER) + biSize);
        if (availColorBytes > 256 * sizeof(RGBQUAD))
            availColorBytes = 256 * sizeof(RGBQUAD);
        if (availColorBytes > 0) {
            if (file.Read(m_pBMI->bmiColors, availColorBytes) != availColorBytes) {
                pszText = "Failed to read file.";
                goto showMessage;
            }
        }

        // Seek explicitly to the file's pixel data offset.
        file.Seek((LONG)bfh.bfOffBits, CFile::begin);

        DWORD pixelEnd = (bfh.bfSize >= bfh.bfOffBits && bfh.bfSize <= fileLen) ? bfh.bfSize : fileLen;
        UINT nSize = pixelEnd - bfh.bfOffBits;
        if (nSize == 0) {
            pszText = "Failed to read file.";
            goto showMessage;
        }
        if (m_pBits != NULL && m_bMyBits) {
            delete[] m_pBits;
        }
        m_pBits = NULL;
        m_bMyBits = TRUE;
        m_pBits = new BYTE[nSize];
        if (m_pBits == NULL)
            goto fail;
        UINT nGot = file.Read(m_pBits, nSize);
        if (nGot == nSize) {
            file.Close();
            bResult = TRUE;
            goto done;
        }
        delete[] m_pBits;
        m_pBits = NULL;
        pszText = "Failed to read file";
    }

showMessage:
    AfxMessageBox(pszText, 0, 0);
fail:
    file.Close();
    bResult = FALSE;
done:
    return bResult;
}

// Makes a blank picture of the given size with the given 256-colour table.
// The width is rounded up to a multiple of 4 (stored as the picture width too,
// so the picture becomes slightly wider). Pixel contents are left undefined.
// 0x00408010
BOOL CDIB::Create(int width, int height, RGBQUAD* pColors)
{
    if (width <= 0 || height <= 0 || pColors == NULL)
        return FALSE;

    DWORD stride = ((DWORD)width + 3U) & 0xfffffffc;
    if ((DWORD)height > 0x7fffffffU / stride)
        return FALSE;

    if (m_pBMI != NULL) {
        delete[] (BYTE*)m_pBMI;
        m_pBMI = NULL;
    }

    m_pBMI = (BITMAPINFO*)new BYTE[0x428];
    if (m_pBMI == NULL) {
        return FALSE;
    }

    memset(m_pBMI, 0, 0x428);

    // 0x28 = 40, the size of BITMAPINFOHEADER.
    m_pBMI->bmiHeader.biSize = 0x28;
    m_pBMI->bmiHeader.biWidth = (LONG)stride;
    m_pBMI->bmiHeader.biHeight = height;
    m_pBMI->bmiHeader.biPlanes = 1;
    m_pBMI->bmiHeader.biBitCount = 8;
    m_pBMI->bmiHeader.biCompression = 0;
    m_pBMI->bmiHeader.biSizeImage = (DWORD)height * stride;
    // About 96 dots per inch, expressed in pixels per metre (3790 / 3780).
    m_pBMI->bmiHeader.biXPelsPerMeter = 0xece;
    m_pBMI->bmiHeader.biYPelsPerMeter = 0xec4;
    m_pBMI->bmiHeader.biClrUsed = 0;
    m_pBMI->bmiHeader.biClrImportant = 0;

    memcpy(m_pBMI->bmiColors, pColors, 256 * sizeof(RGBQUAD));

    if (m_pBits != NULL && m_bMyBits) {
        delete[] m_pBits;
    }
    m_pBits = NULL;

    m_bMyBits = TRUE;
    m_pBits = new BYTE[m_pBMI->bmiHeader.biSizeImage];
    return m_pBits != NULL;
}

// Returns the address of the byte for pixel (x, y), with y counted from the
// top. Because rows are stored bottom-up, row y is at (height - 1 - y). NULL
// if x or y is negative or out of bounds, or if there is no bitmap.
// 0x00408110
BYTE* CDIB::GetPixelAddress(int x, int y)
{
    if (m_pBMI == NULL || m_pBits == NULL || x < 0 || y < 0)
        return NULL;
    int width = m_pBMI->bmiHeader.biWidth;
    if (x < width) {
        int height = m_pBMI->bmiHeader.biHeight;
        if (y < height) {
            return (BYTE*)(((height - y) - 1) * ((width + 3U) & 0xfffffffc) + (UINT_PTR)m_pBits + x);
        }
    }
    return NULL;
}

// Fills *pRect with the picture's size, (0,0)-(width,height).
// 0x00408150
void CDIB::GetRect(RECT* pRect)
{
    if (pRect == NULL)
        return;
    pRect->top = 0;
    pRect->left = 0;
    if (m_pBMI == NULL) {
        pRect->bottom = 0;
        pRect->right = 0;
        return;
    }
    pRect->bottom = m_pBMI->bmiHeader.biHeight;
    pRect->right = m_pBMI->bmiHeader.biWidth;
}
