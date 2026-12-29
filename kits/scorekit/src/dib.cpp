// ---- Overview (plain English) ----
// An in-memory 256-colour bitmap. Load reads a .bmp file, Create makes a blank one from a colour table;
// the pixel rows are stored bottom-up (the first row in memory is the bottom of the picture) and each row
// is padded to a multiple of 4 bytes, as Windows requires. CDIBStatic later moves the pixels into a DIB
// section so they can be shown; the sprites draw directly into them.
// ScoreKit.exe ("Score Kit.exe", Creatures 1 applet) device-independent bitmap (reconstruction; tick 7 scaffold, the reference bodies are refs/dib/ref.cpp). Class declaration: src/dib.h.
// Expanded from IMPLEMENT_SERIAL(CDIB, CObject, 0) (MFC 4.0, _AFXDLL; the macro's operator>>(CArchive&, CDIB*&) is not in the
// program: nothing referenced it). Compiler-generated, not reconstructed as source: 0x00406cd0 _GetBaseClass (the static function
// below), 0x00406ce0 / 0x00406cf0 the AFX_CLASSINIT initializer (static object 0x0040c738), 0x00406d80 the scalar deleting
// destructor, the EH funclets 0x00406cc2 (CreateObject: CObject::operator delete 0x00401320), 0x00406d71 / 0x00406e2b (constructor /
// destructor: ~CObject 0x00401300), 0x004070f5 / 0x004070fd / 0x00407105 / 0x00407117 (Load: m_strFileName's ~CString, ~CException
// 0x00402880, ~CFileException 0x00402f00, ~CFile), and the inline CFileException constructor of Load's local (CException() MFC40
// ordinal 336, CString() 486, vtable 0x0040a360, m_cause = none, m_lOsError = -1, m_strFileName = NULL through operator= 762).
#include <windows.h>
#include <string.h>
#include "dib.h"

// RE_CLASS(CDIB)
// RE_HOOK(CreateObject, 0x00406c60)
// RE_HOOK(GetRuntimeClass, 0x00406d00)
// RE_HOOK(CDIB, 0x00406d10)
// RE_HOOK(~CDIB, 0x00406da0)
// RE_HOOK(Serialize, 0x00406e40)
// RE_HOOK(FreeBits, 0x00406ef0)
// RE_HOOK(Load, 0x00406f30)
// RE_HOOK(Create, 0x00407120)
// RE_HOOK(GetPixelAddress, 0x00407220)
// RE_HOOK(GetRect, 0x00407260)
// RE_HOOK(Fill, 0x00407290)

// MFC run-time type info: the base class of CDIB is CObject.
static CRuntimeClass* __stdcall CDIB_GetBaseClass()  // 0x00406cd0
{
    return RUNTIME_CLASS(CObject);
}

const CRuntimeClass CDIB::classCDIB = {"CDIB", sizeof(CDIB), 0, &CDIB::CreateObject, &CDIB_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_CDIB(RUNTIME_CLASS(CDIB));  // 0x0040c738

// MFC factory: a new, empty bitmap.
// 0x00406c60
CObject* __stdcall CDIB::CreateObject()
{
    return new CDIB;
}

// Returns the class descriptor above.
// 0x00406d00
CRuntimeClass* CDIB::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CDIB::classCDIB;
}

// Constructor: no header, no pixels yet.
// 0x00406d10
CDIB::CDIB()
{
    m_pBMI = NULL;
    m_pBits = NULL;
    m_bMyBits = TRUE;
}

// Destructor: frees the header and, if they are its own, the pixels.
// 0x00406da0
CDIB::~CDIB()
{
    // vtable reset, SEH frame and trailing ~CObject (0x00406e2b) are
    // compiler-generated.
    if (m_bMyBits && m_pBits != NULL) {
        ::operator delete(m_pBits);     // Ordinal_731
        m_pBits = NULL;
    }
    if (m_pBMI != NULL) {
        ::operator delete(m_pBMI);      // Ordinal_731
        m_pBMI = NULL;
    }
}

// Save / load in an MFC archive: the 0x428-byte header with colour table, then biSizeImage bytes of
// pixels. Not used by Score Kit.
// 0x00406e40
void CDIB::Serialize(CArchive& ar)
{
    if (ar.IsStoring()) {
        if (m_pBMI == NULL || m_pBits == NULL)
            return;
        ar.Write(m_pBMI, 0x428);
        ar.Write(m_pBits, m_pBMI->bmiHeader.biSizeImage);
        return;
    }

    BITMAPINFO* pNewBMI = (BITMAPINFO*)new BYTE[0x428];
    if (pNewBMI == NULL) {
        return;
    }
    if (ar.Read(pNewBMI, 0x428) != 0x428) {
        ::operator delete(pNewBMI);
        return;
    }

    DWORD imageSize = pNewBMI->bmiHeader.biSizeImage;
    BYTE* pNewBits = new BYTE[imageSize];
    if (pNewBits == NULL) {
        ::operator delete(pNewBMI);
        return;
    }
    if (imageSize > 0 && ar.Read(pNewBits, imageSize) != imageSize) {
        ::operator delete(pNewBits);
        ::operator delete(pNewBMI);
        return;
    }

    if (m_pBits != NULL && m_bMyBits) {
        ::operator delete(m_pBits);
    }
    if (m_pBMI != NULL) {
        ::operator delete(m_pBMI);
    }
    m_pBMI = pNewBMI;
    m_pBits = pNewBits;
    m_bMyBits = TRUE;
}

// Frees the pixels if this object owns them; afterwards the object no longer owns any. Returns TRUE if
// something was freed.
// 0x00406ef0
BOOL CDIB::FreeBits()
{
    if (m_bMyBits == FALSE || m_pBits == NULL) {
        return FALSE;
    }
    ::operator delete(m_pBits);
    m_pBits = NULL;
    m_bMyBits = FALSE;
    return TRUE;
}

// Reads an 8-bit .bmp file, respecting bfOffBits and biSize, and committing m_pBMI/m_pBits only after
// the entire load succeeds so failures leave the object unchanged.
// 0x00406f30
BOOL CDIB::Load(LPCSTR pszFileName)
{
    if (pszFileName == NULL) {
        return FALSE;
    }

    CFile file;
    CFileException e;

    if (!file.Open(pszFileName, CFile::modeRead | CFile::shareDenyWrite, &e)) {
        if (!e.ReportError()) {
            AfxMessageBox("Failed to open file.", MB_OK, 0);
        }
        return FALSE;
    }

    DWORD fileLen = file.GetLength();
    BITMAPFILEHEADER bfh;
    if (fileLen < sizeof(bfh) + sizeof(BITMAPINFOHEADER) || file.Read(&bfh, sizeof(bfh)) != sizeof(bfh)) {
        file.Close();
        AfxMessageBox("Failed to read file.", MB_OK, 0);
        return FALSE;
    }

    if (bfh.bfType != 0x4D42 || bfh.bfOffBits < sizeof(bfh) + sizeof(BITMAPINFOHEADER) || bfh.bfOffBits >= fileLen) {
        file.Close();
        AfxMessageBox("Failed to read file.", MB_OK, 0);
        return FALSE;
    }

    BITMAPINFO* pNewBMI = (BITMAPINFO*)new BYTE[0x428];
    if (pNewBMI == NULL) {
        file.Close();
        return FALSE;
    }
    memset(pNewBMI, 0, 0x428);

    if (file.Read(&pNewBMI->bmiHeader, sizeof(BITMAPINFOHEADER)) != sizeof(BITMAPINFOHEADER)) {
        ::operator delete(pNewBMI);
        file.Close();
        AfxMessageBox("Failed to read file.", MB_OK, 0);
        return FALSE;
    }

    if (pNewBMI->bmiHeader.biSize < sizeof(BITMAPINFOHEADER) ||
        pNewBMI->bmiHeader.biSize > bfh.bfOffBits - sizeof(bfh)) {
        ::operator delete(pNewBMI);
        file.Close();
        AfxMessageBox("Failed to read file.", MB_OK, 0);
        return FALSE;
    }

    if (pNewBMI->bmiHeader.biBitCount != 8) {
        ::operator delete(pNewBMI);
        file.Close();
        AfxMessageBox("256 colour bit map required.", MB_OK, 0);
        return FALSE;
    }

    if (pNewBMI->bmiHeader.biWidth <= 0 || pNewBMI->bmiHeader.biHeight <= 0) {
        ::operator delete(pNewBMI);
        file.Close();
        AfxMessageBox("Failed to read file.", MB_OK, 0);
        return FALSE;
    }

    DWORD clrUsed = pNewBMI->bmiHeader.biClrUsed;
    if (clrUsed == 0 || clrUsed > 256)
        clrUsed = 256;

    DWORD palStart = sizeof(bfh) + pNewBMI->bmiHeader.biSize;
    DWORD availPalBytes = bfh.bfOffBits - palStart;
    DWORD palBytes = clrUsed * sizeof(RGBQUAD);
    if (palBytes > availPalBytes)
        palBytes = availPalBytes;
    if (palBytes > 256 * sizeof(RGBQUAD))
        palBytes = 256 * sizeof(RGBQUAD);

    if (pNewBMI->bmiHeader.biSize > sizeof(BITMAPINFOHEADER)) {
        file.Seek((LONG)palStart, CFile::begin);
    }
    if (palBytes > 0 && file.Read(pNewBMI->bmiColors, palBytes) != palBytes) {
        ::operator delete(pNewBMI);
        file.Close();
        AfxMessageBox("Failed to read file.", MB_OK, 0);
        return FALSE;
    }
    pNewBMI->bmiHeader.biSize = sizeof(BITMAPINFOHEADER);

    DWORD stride = ((DWORD)pNewBMI->bmiHeader.biWidth + 3U) & ~3U;
    if (stride == 0 || (DWORD)pNewBMI->bmiHeader.biHeight > 0x10000000U / stride) {
        ::operator delete(pNewBMI);
        file.Close();
        AfxMessageBox("Failed to read file.", MB_OK, 0);
        return FALSE;
    }
    UINT requiredSize = (UINT)(stride * (DWORD)pNewBMI->bmiHeader.biHeight);

    DWORD dataEnd = (bfh.bfSize >= bfh.bfOffBits && bfh.bfSize <= fileLen) ? bfh.bfSize : fileLen;
    UINT size = (UINT)(dataEnd - bfh.bfOffBits);
    if (size < requiredSize) {
        ::operator delete(pNewBMI);
        file.Close();
        AfxMessageBox("Failed to read file", MB_OK, 0);
        return FALSE;
    }

    BYTE* pNewBits = new BYTE[size];
    if (pNewBits == NULL) {
        ::operator delete(pNewBMI);
        file.Close();
        return FALSE;
    }

    file.Seek((LONG)bfh.bfOffBits, CFile::begin);
    if (file.Read(pNewBits, size) != size) {
        ::operator delete(pNewBits);
        ::operator delete(pNewBMI);
        file.Close();
        AfxMessageBox("Failed to read file", MB_OK, 0);
        return FALSE;
    }

    file.Close();

    if (m_pBMI != NULL) {
        ::operator delete(m_pBMI);
    }
    if (m_pBits != NULL && m_bMyBits) {
        ::operator delete(m_pBits);
    }
    m_pBMI = pNewBMI;
    m_pBits = pNewBits;
    m_bMyBits = TRUE;
    return TRUE;
}

// Makes a blank 8-bit bitmap of the given size with the given 256 colours. The width is rounded up to a
// multiple of 4 and stored as the bitmap's width. The pixels are not cleared (Fill does that).
// 0x00407120
BOOL CDIB::Create(int width, int height, RGBQUAD* pColors)
{
    if (width <= 0 || height <= 0 || pColors == NULL) {
        return FALSE;
    }
    UINT storageWidth = ((UINT)width + 3U) & ~3U;
    if (storageWidth == 0 || (UINT)height > 0x10000000U / storageWidth) {
        return FALSE;
    }
    UINT imageSize = storageWidth * (UINT)height;

    BITMAPINFO* pNewBMI = (BITMAPINFO*)::operator new(0x428);
    if (pNewBMI == NULL) {
        return FALSE;
    }
    BYTE* pNewBits = (BYTE*)::operator new(imageSize);
    if (pNewBits == NULL) {
        ::operator delete(pNewBMI);
        return FALSE;
    }

    memset(pNewBMI, 0, 0x428);
    pNewBMI->bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    pNewBMI->bmiHeader.biWidth = (LONG)storageWidth;
    pNewBMI->bmiHeader.biHeight = height;
    pNewBMI->bmiHeader.biPlanes = 1;
    pNewBMI->bmiHeader.biBitCount = 8;
    pNewBMI->bmiHeader.biCompression = BI_RGB;
    pNewBMI->bmiHeader.biSizeImage = imageSize;
    // 0xece / 0xec4 = 3790 / 3780 pixels per metre, about 96 dots per inch.
    pNewBMI->bmiHeader.biXPelsPerMeter = 0xece;
    pNewBMI->bmiHeader.biYPelsPerMeter = 0xec4;
    pNewBMI->bmiHeader.biClrUsed = 0;
    pNewBMI->bmiHeader.biClrImportant = 0;
    memcpy(pNewBMI->bmiColors, pColors, 256 * sizeof(RGBQUAD));

    if (m_pBMI != NULL) {
        ::operator delete(m_pBMI);
    }
    if (m_pBits != NULL && m_bMyBits) {
        ::operator delete(m_pBits);
    }
    m_pBMI = pNewBMI;
    m_pBits = pNewBits;
    m_bMyBits = TRUE;
    return TRUE;
}

// Address of pixel (x, y), y counted from the top. Rows are stored bottom-up, hence (height - y - 1).
// NULL if out of bounds or uninitialised.
// 0x00407220
BYTE* CDIB::GetPixelAddress(int x, int y)
{
    if (m_pBMI == NULL || m_pBits == NULL || x < 0 || y < 0)
        return NULL;
    int width = m_pBMI->bmiHeader.biWidth;
    int height = m_pBMI->bmiHeader.biHeight;
    if (x < width && y < height) {
        return m_pBits + (size_t)((height - y) - 1) * (((UINT)width + 3U) & ~3U) + x;
    }
    return NULL;
}

// The bitmap's rectangle: (0, 0) to (width, height).
// 0x00407260
void CDIB::GetRect(RECT* pRect)
{
    if (pRect == NULL || m_pBMI == NULL)
        return;
    pRect->top = 0;
    pRect->left = 0;
    pRect->bottom = m_pBMI->bmiHeader.biHeight;
    pRect->right = m_pBMI->bmiHeader.biWidth;
}

// Fills every pixel with one colour index, 4 bytes at a time.
// 0x00407290
void CDIB::Fill(BYTE index)
{
    if (m_pBMI == NULL || m_pBits == NULL)
        return;
    if (m_pBMI->bmiHeader.biWidth <= 0 || m_pBMI->bmiHeader.biHeight <= 0)
        return;
    DWORD fill = ((DWORD)index << 24) | ((DWORD)index << 16) | ((DWORD)index << 8) | (DWORD)index;
    UINT totalBytes = (((UINT)m_pBMI->bmiHeader.biWidth + 3U) & ~3U) * (UINT)m_pBMI->bmiHeader.biHeight;
    DWORD* p = (DWORD*)m_pBits;
    for (UINT count = totalBytes >> 2; count != 0; count--) {
        *p++ = fill;
    }
}
