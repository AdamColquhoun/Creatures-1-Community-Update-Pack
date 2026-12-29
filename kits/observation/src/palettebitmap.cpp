// ---- Overview (plain English) ----
// CPaletteBitmap loads a 256-colour (or fewer) bitmap resource together with a palette built from
// its colour table, so the cover page and the alert box can draw it with the right colours on a
// 256-colour display. It also keeps a copy of the bitmap's header and colour table (unused
// afterwards apart from being freed).
// observation.exe (Creatures 1 applet "Observation Kit") palette bitmap CPaletteBitmap (reconstruction; tick 7-9 scaffold (queue 9): the
// hooked member starts as the placeholder body, the reference body is in refs/coverpage/palettebitmap_ref.cpp). Class declaration (with the
// inline destructor): src/palettebitmap.h. Compiler-generated or inline MFC code of this file, not reconstructed as source: the
// constructor's EH funclets 0x004029d4 / 0x004029dc (~CObject / ~CGdiObject of the new CPalette while it is built inline), 0x00402a3a
// (CObject::operator delete copy 0x00401750 on the new CPalette block), 0x00402a44 / 0x00402a4c / 0x00402a5e (~CObject / ~CGdiObject /
// ~CBitmap of m_bitmap); the inline MFC copies emitted here: CBitmap (vtable 0x00408728: scalar deleting destructor 0x00402a70 with
// 0x00402acf, ~CBitmap 0x00402ae0 with 0x00402b27) and CPalette (vtable 0x00408710: scalar deleting destructor 0x00402b30 with
// 0x00402b8f).
#include <windows.h>
#include <string.h>
#include "palettebitmap.h"

// RE_CLASS(CPaletteBitmap)
// RE_HOOK(CPaletteBitmap, 0x00402800)

// Loads bitmap resource nIDResource as a DIB section, then reads the resource's header for the size
// and colour count, copies header + colour table into a global memory block and makes a CPalette
// from the colours.
// 0x00402800
CPaletteBitmap::CPaletteBitmap(UINT nIDResource)
{
    m_unknown08 = 0;
    m_hDib = NULL;
    m_pDib = NULL;
    m_dibSize = 0;
    m_palette = NULL;
    m_hasPalette = FALSE;
    m_width = 0;
    m_height = 0;

    HANDLE hImg = ::LoadImage(::GetModuleHandle(NULL), MAKEINTRESOURCE(nIDResource), IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION);
    if (hImg != NULL)
        m_bitmap.Attach(hImg);

    HRSRC hRes = ::FindResource(NULL, MAKEINTRESOURCE(nIDResource), RT_BITMAP);
    if (hRes != NULL) {
        HGLOBAL hResData = ::LoadResource(NULL, hRes);
        BITMAPINFOHEADER* lpbi = (hResData != NULL) ? (BITMAPINFOHEADER*)::LockResource(hResData) : NULL;
        if (lpbi != NULL && lpbi->biSize >= sizeof(BITMAPINFOHEADER) && lpbi->biBitCount <= 8) {
            RGBQUAD* pRgb = (RGBQUAD*)((BYTE*)lpbi + lpbi->biSize);
            int nColors = (int)lpbi->biClrUsed;
            if (nColors == 0)
                nColors = 1 << lpbi->biBitCount;
            if (nColors > 0 && nColors <= 256) {
                m_width = lpbi->biWidth;
                m_height = lpbi->biHeight;
                m_dibSize = lpbi->biSize + (DWORD)nColors * sizeof(RGBQUAD);
                m_hDib = ::GlobalAlloc(GHND, m_dibSize);
                if (m_hDib != NULL) {
                    m_pDib = ::GlobalLock(m_hDib);
                    if (m_pDib != NULL) {
                        memcpy(m_pDib, lpbi, m_dibSize);
                        HGLOBAL hPal = ::GlobalAlloc(GHND, sizeof(LOGPALETTE) + (DWORD)nColors * sizeof(PALETTEENTRY));
                        if (hPal != NULL) {
                            LOGPALETTE* pPal = (LOGPALETTE*)::GlobalLock(hPal);
                            if (pPal != NULL) {
                                pPal->palVersion = 0x300;
                                pPal->palNumEntries = (WORD)nColors;
                                for (int i = 0; i < nColors; i++) {
                                    pPal->palPalEntry[i].peRed = pRgb[i].rgbRed;
                                    pPal->palPalEntry[i].peGreen = pRgb[i].rgbGreen;
                                    pPal->palPalEntry[i].peBlue = pRgb[i].rgbBlue;
                                    pPal->palPalEntry[i].peFlags = 0;
                                }
                                m_palette = new CPalette;
                                if (m_palette != NULL) {
                                    if (m_palette->CreatePalette(pPal)) {
                                        m_hasPalette = TRUE;
                                    } else {
                                        delete m_palette;
                                        m_palette = NULL;
                                    }
                                }
                                ::GlobalUnlock(hPal);
                            }
                            ::GlobalFree(hPal);
                        }
                    }
                }
            }
        }
    }
}
