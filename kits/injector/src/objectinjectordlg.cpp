// The original injector uses a bitmap page and a Select button. The Life
// Kit version of the same dialog uses a folder, a sorted list, and paired
// Add and Remove actions. Both layouts share the COB loader and preview.
// Injector.exe (Creatures 1 applet "Object Injector") object injector page CObjectInjectorDlg (reconstruction; ticks 13 / 14 scaffold, NOT_IMPLEMENTED placeholders; the reference bodies are in refs/; bodies written
// from Injector's bytes (ticks 13 / 14 = queue 14 / 15; app-specific, the counterpart of Score Kit's CScorePage; LoadPalette is Score Kit's
// CScorePage::LoadPalette body, unchanged: byte-identical modulo addresses); the scaffold is src/objectinjectordlg.cpp). Class declaration:
// src/objectinjectordlg.h.
// IMPLEMENT_DYNCREATE(CObjectInjectorDlg, CPropertyPage) and its message map written out (MFC 4.0, _AFXDLL). Compiler-generated or inline
// MFC code, not reconstructed as source (named in ghidra-scripts/ApplyInjectorDlg.java, listed by archive/match/dlg_library.py): 0x00401400
// _GetBaseClass and 0x00401440 _GetBaseMessageMap (the static functions below), 0x00401410 / 0x00401420 the AFX_CLASSINIT initializer
// (static object 0x0040e6c4), 0x00401bd0 the scalar deleting destructor, the EH funclets 0x004013f5 (CreateObject), 0x0040186c..0x00401bbe
// (constructor: every member in reverse order, the inline CStatic / CBitmapButton / CBitmap constructions' partial states, ~CPropertyPage),
// 0x00401d2b..0x00401eaf (destructor: the same), the locals' funclets of LoadPalette / Inject / TrimFileName / BrowseFile / ShowItem /
// LoadItems / SaveItems / OnSelect; the inline MFC copies emitted in this file: CException 0x00403620.., CFileException 0x004038a0..,
// CGdiObject 0x00403c80 / 0x00403ce0.., CBitmap 0x00403dc0.., the CWnd vtable copies 0x00403e80 / 0x00403e90 / 0x00403ea0, the CStatic /
// CButton / CBitmapButton scalar deleting destructors 0x00403eb0 / 0x00403ed0 / 0x00403f40, ~CBitmapButton 0x00404000, ~CCommonDialog
// 0x00403ef0 and the implicit ~CFileDialog 0x00403100 (BrowseFile's local; its funclet 0x004030f4). The base handlers are MFC 4.0
// inlines: CWnd::OnCreate / OnDestroy / OnPaint = Default(); CWnd::GetClientRect / Invalidate / SendMessage / SetFont = the USER32 calls on
// m_hWnd; CWinApp::LoadIcon = LoadIcon(AfxFindResourceHandle(id, RT_GROUP_ICON), id); CTime::GetYear / GetMonth / GetDay = GetLocalTm(NULL)
// fields; CObArray::Add / RemoveAll / operator[] and CString::GetLength / operator[] are afx*.inl inlines.
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "objectinjectordlg.h"
#include "propsheet.h"
#include "registryhandler.h"
#include "shopitem.h"
#include "dib.h"

// RE_CLASS(CObjectInjectorDlg)
// RE_HOOK(CreateObject, 0x00401390)
// RE_HOOK(GetRuntimeClass, 0x00401430)
// RE_HOOK(GetMessageMap, 0x00401450)
// RE_HOOK(CObjectInjectorDlg, 0x00401460)
// RE_HOOK(~CObjectInjectorDlg, 0x00401bf0)
// RE_HOOK(DoDataExchange, 0x00401ec0)
// RE_HOOK(OnCreate, 0x00401fb0)
// RE_HOOK(OnDestroy, 0x00402030)
// RE_HOOK(OnSetFont, 0x00402050)
// RE_HOOK(OnInitDialog, 0x00402060)
// RE_HOOK(LoadPalette, 0x00402230)
// RE_HOOK(Setup, 0x004024e0)
// RE_HOOK(Inject, 0x00402550)
// RE_HOOK(CreatePictures, 0x00402b20)
// RE_HOOK(OnPaint, 0x00402da0)
// RE_HOOK(OnPaletteChanged, 0x00402e50)
// RE_HOOK(OnQueryNewPalette, 0x00402e60)
// RE_HOOK(OnQueryDragIcon, 0x00402e70)
// RE_HOOK(TrimFileName, 0x00402e80)
// RE_HOOK(BrowseFile, 0x00402f80)
// RE_HOOK(DrawItem, 0x00403170)
// RE_HOOK(ShowItem, 0x00403240)
// RE_HOOK(LoadItems, 0x00403460)
// RE_HOOK(SaveItems, 0x004036e0)
// RE_HOOK(IsInDate, 0x00403990)
// RE_HOOK(AddItem, 0x00403a50)
// RE_HOOK(OnInject, 0x00403a90)
// RE_HOOK(OnSelect, 0x00403ab0)
// RE_HOOK(LoadBackground, 0x00403bf0)
// RE_HOOK(FreeItems, 0x00403c10)

// MFC plumbing: base class, run-time class record and the message map (window messages and the two
// buttons: 0x3e8 "Select", 0x3e9 "Inject").
static CRuntimeClass* __stdcall CObjectInjectorDlg_GetBaseClass()  // 0x00401400
{
    return RUNTIME_CLASS(CPropertyPage);  // MFC40 data ordinal 1662 (inferred)
}

const CRuntimeClass CObjectInjectorDlg::classCObjectInjectorDlg = {
    "CObjectInjectorDlg", sizeof(CObjectInjectorDlg), 0xFFFF, &CObjectInjectorDlg::CreateObject, &CObjectInjectorDlg_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_CObjectInjectorDlg(RUNTIME_CLASS(CObjectInjectorDlg));  // 0x0040e6c4

static const AFX_MSGMAP* __stdcall CObjectInjectorDlg_GetBaseMessageMap()  // 0x00401440
{
    return &CPropertyPage::messageMap;  // MFC40 data ordinal 3745 (inferred)
}

// 0x0040b038: ON_WM_CREATE, ON_WM_DESTROY, ON_WM_PAINT, ON_WM_PALETTECHANGED, ON_WM_QUERYNEWPALETTE, ON_WM_QUERYDRAGICON (AfxSig_hv, the
// same value as AfxSig_bv in MFC 4.0), ON_COMMAND(0x3e9, OnInject), ON_COMMAND(0x3e8, OnSelect)
static const AFX_MSGMAP_ENTRY CObjectInjectorDlg_messageEntries[] = {
    {WM_CREATE, 0, 0, 0, AfxSig_is, (AFX_PMSG)(int (CCmdTarget::*)(LPCREATESTRUCT))&CObjectInjectorDlg::OnCreate},
    {WM_DESTROY, 0, 0, 0, AfxSig_vv, (AFX_PMSG)(void (CCmdTarget::*)())&CObjectInjectorDlg::OnDestroy},
    {WM_PAINT, 0, 0, 0, AfxSig_vv, (AFX_PMSG)(void (CCmdTarget::*)())&CObjectInjectorDlg::OnPaint},
    {WM_PALETTECHANGED, 0, 0, 0, AfxSig_vW, (AFX_PMSG)(void (CCmdTarget::*)(CWnd*))&CObjectInjectorDlg::OnPaletteChanged},
    {WM_QUERYNEWPALETTE, 0, 0, 0, AfxSig_bv, (AFX_PMSG)(BOOL (CCmdTarget::*)())&CObjectInjectorDlg::OnQueryNewPalette},
    {WM_QUERYDRAGICON, 0, 0, 0, AfxSig_bv, (AFX_PMSG)(HCURSOR (CCmdTarget::*)())&CObjectInjectorDlg::OnQueryDragIcon},
    {WM_COMMAND, CN_COMMAND, 0x3e9, 0x3e9, AfxSig_vv, (AFX_PMSG)(void (CCmdTarget::*)())&CObjectInjectorDlg::OnInject},
    {WM_COMMAND, CN_COMMAND, 0x3e8, 0x3e8, AfxSig_vv, (AFX_PMSG)(void (CCmdTarget::*)())&CObjectInjectorDlg::OnSelect},
    {WM_COMMAND, CN_COMMAND, 0x478, 0x478, AfxSig_vv, (AFX_PMSG)&CObjectInjectorDlg::OnSelect},
    {WM_COMMAND, CN_COMMAND, 0x47b, 0x47b, AfxSig_vv, (AFX_PMSG)&CObjectInjectorDlg::OnRemove},
    {WM_COMMAND, CN_COMMAND, 0x3ea, 0x3ea, AfxSig_vv, (AFX_PMSG)&CObjectInjectorDlg::OnCloseKit},
    {WM_COMMAND, LBN_SELCHANGE, 0x464, 0x464, AfxSig_vv, (AFX_PMSG)&CObjectInjectorDlg::OnObjectChanged},
    {0, 0, 0, 0, AfxSig_end, (AFX_PMSG)0}};
const AFX_MSGMAP CObjectInjectorDlg::messageMap = {&CObjectInjectorDlg_GetBaseMessageMap, CObjectInjectorDlg_messageEntries};

// Factory function used by MFC's run-time class system.
// 0x00401390
CObject* __stdcall CObjectInjectorDlg::CreateObject()
{
    return new CObjectInjectorDlg;
}

// MFC run-time type information: says "I am a CObjectInjectorDlg".
// 0x00401430
CRuntimeClass* CObjectInjectorDlg::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CObjectInjectorDlg::classCObjectInjectorDlg;
}

// Returns this page's message table.
// 0x00401450
const AFX_MSGMAP* CObjectInjectorDlg::GetMessageMap() const
{
    return &CObjectInjectorDlg::messageMap;
}

// The original CD and Life Kit use different layouts for dialog 102.
// Detect the folder/list version by its list box, before binding controls.
static BOOL HasObjectList(HWND page)
{
    return ::GetDlgItem(page, 0x464) != NULL;
}

// 0x00401460
CObjectInjectorDlg::CObjectInjectorDlg() : CPropertyPage(IDD)
{
    m_name = "";
    m_quantity = 0;
    // empty list that grows 4 entries at a time
    m_items.SetSize(0, 4);
    m_macro = 0;
    m_pFont = NULL;
    m_pItem = NULL;
    m_pNewItem = NULL;
    m_pSheet = NULL;
    m_hIcon = NULL;
    m_unknown790 = 0;
    m_unknown7a0 = 0;
    m_saved = TRUE;
    m_busy = FALSE;
    SetRect(&m_itemRect, 0, 0, 0, 0);
}

// ImageList_GetIcon returns an owned icon. The fallback resource icon is shared.
// 0x00401bf0
CObjectInjectorDlg::~CObjectInjectorDlg()
{
    if (m_hIcon)
        DestroyIcon(m_hIcon);
}

// MFC data exchange: ties the dialog's controls to the member variables, and copies the object's name
// and the number left into their text controls (UpdateData(FALSE) shows them).
// 0x00401ec0
void CObjectInjectorDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX, 0x45e, m_quantityCtrl);
    DDX_Control(pDX, 0x3ef, m_canvasFrame);
    DDX_Text(pDX, 0x45e, m_quantity);
    if (HasObjectList(m_hWnd))
        return;
    DDX_Control(pDX, 0x45c, m_twoFrame);
    DDX_Control(pDX, 0x45b, m_oneFrame);
    DDX_Control(pDX, 0x45d, m_threeFrame);
    DDX_Control(pDX, 0x45a, m_chosenFrame);
    DDX_Control(pDX, 0x3ec, m_selectFrame);
    DDX_Control(pDX, 0x3f0, m_nameCtrl);
    DDX_Text(pDX, 0x3f0, m_name);
    DDX_Control(pDX, 0x3ed, m_addTextFrame);
    DDX_Control(pDX, 0x459, m_planetFrame);
}

// WM_CREATE: refuses to be created without a sheet, asks the game for a mode-1 script runner (not used
// afterwards, see R-INJ-22) and applies the sheet's font.
// 0x00401fb0
int CObjectInjectorDlg::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (m_pSheet == NULL)
        return -1;
    if (Default() == -1)
        return -1;
    // R-INJ-22: do not create an unused mode-1 macro holder; injection uses CPropSheet::SendMacro.
    m_macro = 0;
    if (m_pFont != NULL)
        SendMessage(WM_SETFONT, (WPARAM)m_pFont->m_hObject, TRUE);
    return 0;
}

// WM_DESTROY: writes the loaded items back to their .cob file (remaining counts) and frees them.
// 0x00402030
void CObjectInjectorDlg::OnDestroy()
{
    FreeItems();
    Default();
}

// Ignores the font Windows suggests and uses the sheet's font instead.
// 0x00402050
void CObjectInjectorDlg::OnSetFont(CFont* pFont)
{
    CPropertyPage::OnSetFont(m_pFont);
}

// Page set-up: creates the pictures, loads the canvas background, makes a 12-pixel bold Swiss font for
// the controls and loads the two bitmap buttons.
// 0x00402060
BOOL CObjectInjectorDlg::OnInitDialog()
{
    CPropertyPage::OnInitDialog();
    m_saved = TRUE;
    m_busy = FALSE;
    // R-INJ-22: avoid creating a redundant, unused mode-1 macro holder (SendMacro creates its own).
    m_macro = 0;
    if (HasObjectList(m_hWnd)) {
        // Leave room for the localized quantity label between the list and count.
        HWND label = ::GetDlgItem(m_hWnd, 0x469);
        RECT rect, list;
        ::GetWindowRect(label, &rect);
        ::GetWindowRect(::GetDlgItem(m_hWnd, 0x464), &list);
        ::MapWindowPoints(NULL, m_hWnd, (POINT*)&rect, 2);
        ::MapWindowPoints(NULL, m_hWnd, (POINT*)&list, 2);
        rect.left = list.right + 3;
        ::MoveWindow(label, rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top, TRUE);

        m_canvasFrame.GetClientRect(&rect);
        m_canvas.Create(&m_canvasFrame, rect, "Alima.bmp", 0x3ef, CDIBStatic::FitFrame, NULL);
        LoadBackground();
        char dir[MAX_PATH];
        DWORD len = GetCurrentDirectoryA(MAX_PATH, dir);
        if (len && len < MAX_PATH) {
            CString objects(dir);
            objects += "\\Objects";
            DWORD attr = GetFileAttributesA(objects);
            ListObjects(attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY)
                        ? (LPCSTR)objects : dir, NULL);
        }
        return TRUE;
    }
    CreatePictures();
    LoadBackground();
    // height 12 pixels, weight index 4 = FW_BOLD, no italic / underline, default face for the Swiss family
    m_font.Create(12, 4, 0, VARIABLE_PITCH, FF_SWISS, NULL);

    WPARAM hFont = (WPARAM)m_font.m_hObject;
    // R-INJ-20: apply font once to each control including m_planetFrame (not m_nameCtrl twice).
    ::SendMessage(m_selectFrame.m_hWnd, WM_SETFONT, hFont, 1);
    ::SendMessage(m_nameCtrl.m_hWnd, WM_SETFONT, hFont, 1);
    ::SendMessage(m_addTextFrame.m_hWnd, WM_SETFONT, hFont, 1);
    ::SendMessage(m_chosenFrame.m_hWnd, WM_SETFONT, hFont, 1);
    ::SendMessage(m_twoFrame.m_hWnd, WM_SETFONT, hFont, 1);
    ::SendMessage(m_oneFrame.m_hWnd, WM_SETFONT, hFont, 1);
    ::SendMessage(m_threeFrame.m_hWnd, WM_SETFONT, hFont, 1);
    ::SendMessage(m_quantityCtrl.m_hWnd, WM_SETFONT, hFont, 1);
    ::SendMessage(m_planetFrame.m_hWnd, WM_SETFONT, hFont, 1);

    // CBitmapButton::AutoLoad: the button's pictures are bitmap resources named after its caption
    // ("ADDU" / "ADDD" / "ADDF" = up / down / focused, "SELECTU" ...).
    m_injectButton.AutoLoad(0x3e9, this);
    m_selectButton.AutoLoad(1000, this);
    return TRUE;
}

// Reads the game's 256-colour palette file palette.dta (folder from the registry value "Palette
// Directory") into 256 RGBQUADs: three bytes per colour, each 0..63 (VGA style), scaled to 0..252 by
// shifting left 2. Copied from the Score Kit.
// 0x00402230
BOOL CObjectInjectorDlg::LoadPalette(RGBQUAD* pColors)
{
    if (pColors == NULL)
        return FALSE;

    CRegistryHandler registry;
    if (!registry.Open("Gameware Development", "Creatures 1", "1.0"))
        // R-INJ-18: return FALSE (0), not -1, when the registry key cannot be opened.
        return FALSE;

    // R-INJ-19: use MAX_PATH buffer and bounded formatting with backslash separator.
    char dir[MAX_PATH];
    dir[0] = '\0';
    registry.GetString(TRUE, "Palette Directory", dir, sizeof(dir), "");

    char path[MAX_PATH];
    size_t len = strlen(dir);
    int written;
    if (len > 0 && dir[len - 1] != '\\' && dir[len - 1] != '/')
        written = _snprintf(path, sizeof(path), "%s\\palette.dta", dir);
    else
        written = _snprintf(path, sizeof(path), "%spalette.dta", dir);
    path[sizeof(path) - 1] = '\0';
    if (written < 0 || (size_t)written >= sizeof(path))
        return FALSE;

    CFile file;
    CFileException e;
    if (!file.Open(path, CFile::modeRead, &e))
    {
        if (!e.ReportError(MB_OK, 0))
            AfxMessageBox("Can not open data file.", MB_OK, 0);
        return FALSE;
    }

    BOOL ok = TRUE;
    try
    {
        CArchive ar(&file, CArchive::load, 0x1000, NULL);
        for (int i = 0; i < 256; i++)
        {
            BYTE c;
            ar >> c;
            // 6-bit VGA colour value to 8 bits
            pColors[i].rgbRed = c << 2;
            ar >> c;
            pColors[i].rgbGreen = c << 2;
            ar >> c;
            pColors[i].rgbBlue = c << 2;
            pColors[i].rgbReserved = 0;
        }
        ar.Close();
    }
    catch (CException* ex)
    {
        if (ex != NULL && ex->m_bAutoDelete)
            delete ex;
        ok = FALSE;
    }

    file.Close();
    return ok;
}

// Some distributions use identical icons for both tabs. Use the actual
// Object Injector button from the installed game's 16-pixel toolbar.
static HICON ObjectIcon()
{
    HMODULE game = LoadLibraryExA("Creatures.exe", NULL, LOAD_LIBRARY_AS_DATAFILE);
    if (!game)
        return NULL;
    HIMAGELIST icons = ImageList_LoadImageA(game, MAKEINTRESOURCEA(128), 16, 1,
                                           CLR_DEFAULT, IMAGE_BITMAP, 0);
    HICON icon = NULL;
    if (icons) {
        icon = ImageList_GetIcon(icons, 6 + 7, ILD_TRANSPARENT);
        ImageList_Destroy(icons);
    }
    FreeLibrary(game);
    return icon;
}

BOOL CObjectInjectorDlg::Setup(CPropSheet* sheet, LPCSTR title, LPCSTR text, CFont* font)
{
    m_pSheet = sheet;
    m_title = title;
    m_psp.pszTitle = m_title;
    m_psp.dwFlags |= PSP_USETITLE;
    m_psp.dwFlags |= PSP_USEHICON;
    m_hIcon = ObjectIcon();
    m_psp.hIcon = m_hIcon ? m_hIcon : AfxGetApp()->LoadIcon(0xbe);
    m_pFont = font;
    return TRUE;
}

// "Inject": sends the current item's scripts to the game. Every object script first (each a CAOS
// "scrp family genus species event, ..." that installs one of the object's event scripts in the
// game's script dictionary), then either all install scripts (inject-all items) or the next one. An
// install script is an "inst, new: simp ..., mvto ..., endm" script that creates the object in the
// world right away. The counters are updated in memory; the file is rewritten later (SaveItems).
// 0x00402550
void CObjectInjectorDlg::Inject()
{
    // m_busy only matters if a window message is handled while an OLE call to the game is in progress
    // (OLE keeps the message loop turning during calls); OnInject then refuses a second click.
    m_busy = TRUE;

    if (m_items.GetSize() == 0) {
        AfxMessageBox("Select an object first.", MB_OK, 0);
        m_busy = FALSE;
        return;
    }

    m_pItem = (CShopItem*)m_items[0];
    if (m_pItem == NULL || m_pSheet == NULL) {
        m_busy = FALSE;
        return;
    }

    CString script;
    CString name;
    CString text;
    CString suffix;

    // strings 0x70 / 0x71: "There are no more" ... "objects in this file."
    text.LoadString(0x70);
    suffix.LoadString(0x71);

    int quantity = m_pItem->m_quantity;
    if (quantity == 0) {
        name = m_pItem->m_name;
        char buffer[256];
        // R-INJ-16: bounded format of .cob-supplied name.
        _snprintf(buffer, sizeof(buffer), " %s ", (LPCSTR)name);
        buffer[sizeof(buffer) - 1] = '\0';
        text += buffer;
        text += suffix;
        AfxMessageBox(text, MB_OK, 0);
        m_busy = FALSE;
        return;
    }

    // REVIEW-QUIRK R-INJ-17: the object scripts are re-sent with every injection (harmless: SCRP replaces
    // the same scripts), and if a later script fails the earlier ones stay installed while the counter is
    // not decremented. Install scripts are used from the LAST to the first (index count - used - 1),
    // and once they are all used the first one is reused for every remaining injection.
    int count = m_pItem->m_numObjectScripts;
    if (count > m_pItem->m_objectScripts.GetSize())
        count = m_pItem->m_objectScripts.GetSize();
    for (int i = 0; i < count; i++) {
        script = m_pItem->GetObjectScript(i);
        if (!m_pSheet->SendMacro(script)) {
            m_busy = FALSE;
            return;
        }
        script.Empty();
    }

    count = m_pItem->m_numInstallScripts;
    int availInstall = m_pItem->m_installScripts.GetSize();
    if (count > availInstall)
        count = availInstall;
    if (m_pItem->m_injectAll) {
        for (int j = 0; j < count; j++) {
            script = m_pItem->GetInstallScript(j);
            if (!m_pSheet->SendMacro(script)) {
                m_busy = FALSE;
                return;
            }
            script.Empty();
        }
        m_pItem->m_used = count;
        m_pItem->m_quantity = 0;
        m_quantity = 0;
    } else {
        // R-INJ-15: guard against malformed .cob items with zero install scripts.
        if (count <= 0) {
            m_busy = FALSE;
            return;
        }
        int used = m_pItem->m_used;
        int index = count - used;
        if (index < 1)
            index = 1;
        if (index > count)
            index = count;
        script = m_pItem->GetInstallScript(index - 1);
        if (!m_pSheet->SendMacro(script)) {
            m_busy = FALSE;
            return;
        }
        quantity--;
        m_pItem->m_quantity = quantity;
        m_pItem->m_used = used + 1;
        m_quantity = quantity;
    }

    m_saved = FALSE;
    UpdateData(FALSE);
    m_busy = FALSE;
}

// Builds the page's eight pictures inside their frame controls, each from a .bmp in the game folder,
// and draws the four static ones. Fails (no pictures) if palette.dta cannot be read.
// 0x00402b20
BOOL CObjectInjectorDlg::CreatePictures()
{
    RGBQUAD* pColors = (RGBQUAD*)new BYTE[0x400];
    if (pColors == NULL)
        return FALSE;

    // (R-INJ-18: the palette is loaded only to be deleted below: every picture brings its own colours
    // from its .bmp, the last argument of Create is NULL. Its only effect is that a missing palette.dta
    // leaves the page without any pictures.)
    if (!LoadPalette(pColors)) {
        delete[] (BYTE*)pColors;
        return FALSE;
    }

    RECT canvasRect, planetRect, selectRect, chosenRect, nameRect, addTextRect, oneRect, twoRect, threeRect;
    m_canvasFrame.GetClientRect(&canvasRect);
    m_planetFrame.GetClientRect(&planetRect);
    m_selectFrame.GetClientRect(&selectRect);
    m_chosenFrame.GetClientRect(&chosenRect);
    m_nameCtrl.GetClientRect(&nameRect);
    m_addTextFrame.GetClientRect(&addTextRect);
    m_oneFrame.GetClientRect(&oneRect);
    m_twoFrame.GetClientRect(&twoRect);
    m_threeFrame.GetClientRect(&threeRect);

    m_planet.Create(&m_planetFrame, planetRect, "Planet.bmp", 0x459, 1, NULL);
    m_select.Create(&m_selectFrame, selectRect, "select.bmp", 0x3ec, 1, NULL);
    m_chosen.Create(&m_chosenFrame, chosenRect, "Chosen.bmp", 0x45a, 1, NULL);
    // style 1 = centre the image in its frame. Alima.bmp (312 x 211) is the canvas items are drawn on.
    m_canvas.Create(&m_canvasFrame, canvasRect, "Alima.bmp", 0x3ef, 1, NULL);
    m_addText.Create(&m_addTextFrame, addTextRect, "AddText.bmp", 0x3ed, 1, NULL);
    m_one.Create(&m_oneFrame, oneRect, "One.bmp", 0x45b, 1, NULL);
    m_two.Create(&m_twoFrame, twoRect, "Two.bmp", 0x45c, 1, NULL);
    m_three.Create(&m_threeFrame, threeRect, "Three.bmp", 0x45d, 1, NULL);

    delete[] (BYTE*)pColors;

    m_planet.Draw(NULL, 0, 0);
    m_addText.Draw(NULL, 0, 0);
    m_chosen.Draw(NULL, 0, 0);
    m_select.Draw(NULL, 0, 0);
    return TRUE;
}

// WM_PAINT: default painting, then asks the picture / text controls to repaint themselves (without
// erasing) so they stay on top of the page background.
// 0x00402da0
void CObjectInjectorDlg::OnPaint()
{
    Default();
    if (HasObjectList(m_hWnd))
        return;
    m_canvasFrame.Invalidate(FALSE);
    m_selectFrame.Invalidate(FALSE);
    m_nameCtrl.Invalidate(FALSE);
    m_addTextFrame.Invalidate(FALSE);
    m_chosenFrame.Invalidate(FALSE);
    // R-INJ-20: invalidate m_threeFrame instead of duplicating m_nameCtrl.
    m_threeFrame.Invalidate(FALSE);
    m_quantityCtrl.Invalidate(FALSE);
    m_twoFrame.Invalidate(FALSE);
    m_oneFrame.Invalidate(FALSE);
    if (m_injectButton.m_hWnd)
        m_injectButton.Invalidate(FALSE);
    if (m_selectButton.m_hWnd)
        m_selectButton.Invalidate(FALSE);
}

// WM_PALETTECHANGED: another window changed the system palette: realise ours again (unless it was us).
// 0x00402e50
void CObjectInjectorDlg::OnPaletteChanged(CWnd* pFocusWnd)
{
    if (pFocusWnd != this) {
        OnQueryNewPalette();
    }
}

// WM_QUERYNEWPALETTE: realise the planet picture's palette (the 256-colour displays of the time
// needed this for the pictures to show their proper colours).
// 0x00402e60
BOOL CObjectInjectorDlg::OnQueryNewPalette()
{
    return HasObjectList(m_hWnd) ? m_canvas.OnQueryNewPalette() : m_planet.OnQueryNewPalette();
}

// WM_QUERYDRAGICON: the icon to show while dragging a minimised window.
// 0x00402e70
HCURSOR CObjectInjectorDlg::OnQueryDragIcon()
{
    return (HCURSOR)m_psp.hIcon;
}

// Removes the spaces that come right before the extension's dot (or, without a dot, trailing spaces)
// from a path, e.g. "C:\Game\Cave Fly .cob" becomes "C:\Game\Cave Fly.cob". Works on the reversed
// string: copy up to and including the first dot, skip spaces, copy the rest, reverse back.
// 0x00402e80
CString CObjectInjectorDlg::TrimFileName(CString fileName)
{
    // R-INJ-24: only inspect the filename portion after the last backslash (or slash) so dots in
    // parent folder names are never modified.
    LPCSTR full = (LPCSTR)fileName;
    if (full == NULL)
        return CString("");

    const char* slash = strrchr(full, '\\');
    const char* fwd = strrchr(full, '/');
    if (fwd != NULL && (slash == NULL || fwd > slash))
        slash = fwd;

    const char* base = (slash != NULL) ? (slash + 1) : full;
    const char* dot = strrchr(base, '.');

    CString result;
    if (dot != NULL) {
        const char* end = dot;
        while (end > base && end[-1] == ' ')
            end--;
        for (const char* p = full; p < end; p++)
            result += *p;
        result += dot;
    } else {
        size_t len = strlen(base);
        while (len > 0 && base[len - 1] == ' ')
            len--;
        const char* end = base + len;
        for (const char* p = full; p < end; p++)
            result += *p;
    }
    return CString(result);
}

// Shows the Open File box ("Object Files (*.cob)", title "Choose an object file"), then loads the
// chosen file's items. Paths of 256 characters or more are refused (string 0x6d "Please enter a
// filename of no more than 255 characters").
// 0x00402f80
BOOL CObjectInjectorDlg::BrowseFile(BOOL bOpen, LPSTR fileName, LPCSTR filter, LPCSTR defExt, LPCSTR title)
{
    CFileDialog dialog(bOpen, defExt, fileName, OFN_HIDEREADONLY | OFN_NOCHANGEDIR |
                       OFN_NONETWORKBUTTON | OFN_FILEMUSTEXIST, filter, NULL);
    dialog.m_ofn.lpstrTitle = title;

    char initialDir[MAX_PATH];
    initialDir[0] = '\0';
    CRegistryHandler registry;
    if (registry.Open("Gameware Development", "Creatures 1", "1.0"))
    {
        char mainDir[MAX_PATH];
        mainDir[0] = '\0';
        registry.GetString(TRUE, "Main Directory", mainDir, sizeof(mainDir), "");
        if (mainDir[0] != '\0')
        {
            size_t len = strlen(mainDir);
            while (len > 0 && (mainDir[len - 1] == '\\' || mainDir[len - 1] == '/'))
            {
                mainDir[--len] = '\0';
            }
            char objDir[MAX_PATH];
            int n = _snprintf(objDir, sizeof(objDir), "%s\\Objects", mainDir);
            objDir[sizeof(objDir) - 1] = '\0';
            if (n > 0 && (size_t)n < sizeof(objDir))
            {
                DWORD attr = GetFileAttributesA(objDir);
                if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY))
                {
                    lstrcpynA(initialDir, objDir, sizeof(initialDir));
                }
            }
            if (initialDir[0] == '\0')
            {
                lstrcpynA(initialDir, mainDir, sizeof(initialDir));
            }
        }
    }
    if (HasObjectList(m_hWnd))
        GetDlgItemTextA(m_hWnd, 0x479, initialDir, MAX_PATH);
    if (initialDir[0] != '\0')
    {
        dialog.m_ofn.lpstrInitialDir = initialDir;
    }

    if (dialog.DoModal() != IDOK)
        return FALSE;

    CString path = dialog.GetPathName();
    if (path.GetLength() >= 256)
    {
        AfxMessageBox(0x6d, MB_OK, (UINT)-1);
        return FALSE;
    }

    if (HasObjectList(m_hWnd)) {
        lstrcpynA(fileName, path, 256);
        char* name = strrchr(fileName, '\\');
        if (!name)
            return FALSE;
        *name++ = 0;
        ListObjects(fileName, name);
        return TRUE;
    }
    path = TrimFileName(path);
    lstrcpynA(fileName, (LPCSTR)path, 256);
    // R-INJ-13: only remember m_fileName when LoadItems succeeds; otherwise clear it and reset
    // m_saved so the next Select never truncates a damaged, unreadable, or missing .cob file.
    if (LoadItems(fileName))
    {
        m_fileName = fileName;
        return TRUE;
    }
    m_fileName.Empty();
    m_saved = TRUE;
    return FALSE;
}

// Draws the current item's picture into the canvas, centred, then copies that part of the canvas to
// the screen.
// 0x00403170
void CObjectInjectorDlg::DrawItem()
{
    // R-INJ-23: validate m_pItem, sprite, and canvas BEFORE first dereference, and clip cleanly.
    if (m_pItem == NULL || m_pItem->m_pSprite == NULL)
        return;
    CDIB* canvas = m_canvas.m_pDIB;
    if (canvas == NULL || canvas->m_pBMI == NULL)
        return;

    CSprite* sprite = m_pItem->m_pSprite;
    int width = sprite->m_width;
    int height = sprite->m_height;
    int canvasWidth = canvas->m_pBMI->bmiHeader.biWidth;
    int canvasHeight = canvas->m_pBMI->bmiHeader.biHeight;
    if (width <= 0 || height <= 0 || canvasWidth <= 0 || canvasHeight <= 0)
        return;

    POINT pos;
    pos.x = 0;
    pos.y = 0;
    if (width < canvasWidth)
        // centre: half of the spare width (the shift by 1 halves it)
        pos.x = (canvasWidth - width) >> 1;
    if (height < canvasHeight)
        pos.y = (canvasHeight - height) >> 1;

    int drawWidth = (width <= canvasWidth) ? width : canvasWidth;
    int drawHeight = (height <= canvasHeight) ? height : canvasHeight;

    SetRect(&m_itemRect, pos.x, pos.y, drawWidth + pos.x, drawHeight + pos.y);
    sprite->Draw(canvas, TRUE, &pos, &m_itemRect);
    m_canvas.Draw(&m_itemRect, 0, 0);
}

// Makes the file's first item the current one and shows it (picture, name, number left). If none are
// left it shows "There are no more <name> objects in this file." instead.
// 0x00403240
BOOL CObjectInjectorDlg::ShowItem()
{
    if (m_items.GetSize() == 0)
        return FALSE;

    CString text;
    CString suffix;
    CString name;

    text.LoadString(0x70);
    suffix.LoadString(0x71);

    m_pItem = (CShopItem*)m_items[0];
    if (m_pItem == NULL)
        return FALSE;

    name = m_pItem->m_name;

    char buffer[256];
    // R-INJ-16: bounded format of .cob-supplied name.
    _snprintf(buffer, sizeof(buffer), " %s ", (LPCSTR)name);
    buffer[sizeof(buffer) - 1] = '\0';
    text += buffer;
    text += suffix;

    if (m_pItem->m_quantity == 0 && !HasObjectList(m_hWnd))
    {
        AfxMessageBox(text, MB_OK, 0);
        return FALSE;
    }

    DrawItem();
    m_name = m_pItem->m_name;
    m_quantity = m_pItem->m_quantity;
    UpdateData(FALSE);
    if (HasObjectList(m_hWnd))
        return TRUE;

    m_canvasFrame.Invalidate(FALSE);
    m_quantityCtrl.Invalidate(FALSE);
    m_selectFrame.Invalidate(FALSE);
    m_nameCtrl.Invalidate(FALSE);
    m_addTextFrame.Invalidate(FALSE);
    m_chosenFrame.Invalidate(FALSE);
    // R-INJ-20: invalidate m_threeFrame instead of duplicating m_nameCtrl.
    m_threeFrame.Invalidate(FALSE);
    m_twoFrame.Invalidate(FALSE);
    m_oneFrame.Invalidate(FALSE);
    if (m_injectButton.m_hWnd)
        m_injectButton.Invalidate(FALSE);
    if (m_selectButton.m_hWnd)
        m_selectButton.Invalidate(FALSE);

    return TRUE;
}

// Reads a .cob object file: a 16-bit item count, then that many CShopItem records (see shopitem.h for
// the layout). Every item must pass the "use by" date check, otherwise the whole file is refused.
// 0x00403460
BOOL CObjectInjectorDlg::LoadItems(LPCSTR fileName)
{
    if (fileName == NULL || fileName[0] == '\0')
    {
        m_fileName.Empty();
        m_saved = TRUE;
        return FALSE;
    }

    CFile file;
    if (!file.Open(fileName, CFile::modeRead, NULL))
    {
        m_fileName.Empty();
        m_saved = TRUE;
        return FALSE;
    }

    BOOL ok = FALSE;
    m_pNewItem = NULL;

    try
    {
        CArchive ar(&file, CArchive::load, 0x1000, NULL);

        WORD count = 0;
        ar >> count;
        if (count == 0)
        {
            ar.Close();
            file.Close();
            m_fileName.Empty();
            m_saved = TRUE;
            return FALSE;
        }

        ok = TRUE;
        for (int i = 0; i < count; i++)
        {
            m_pNewItem = new CShopItem;
            if (m_pNewItem == NULL)
            {
                ok = FALSE;
                break;
            }

            m_pNewItem->Serialize(ar);

            // R-INJ-14: delete rejected item (not yet added to m_items) and clean up without saving.
            if (!IsInDate(m_pNewItem))
            {
                AfxMessageBox("This file is past it's 'use by' date!", MB_OK, 0);
                delete m_pNewItem;
                m_pNewItem = NULL;
                ok = FALSE;
                break;
            }

            if (!AddItem(m_pNewItem))
            {
                delete m_pNewItem;
                m_pNewItem = NULL;
                ok = FALSE;
                break;
            }
            m_pNewItem = NULL;
        }

        ar.Close();
    }
    catch (CException* e)
    {
        if (e != NULL && e->m_bAutoDelete)
            delete e;
        // R-INJ-14: clean up half-read item on archive exception.
        if (m_pNewItem != NULL)
        {
            delete m_pNewItem;
            m_pNewItem = NULL;
        }
        AfxMessageBox("Failed to read object file.", MB_OK | MB_ICONEXCLAMATION, 0);
        ok = FALSE;
    }

    file.Close();

    if (!ok || m_items.GetSize() == 0)
    {
        for (int i = 0; i < m_items.GetSize(); i++)
        {
            CShopItem* pItem = (CShopItem*)m_items[i];
            if (pItem != NULL)
                delete pItem;
        }
        m_items.RemoveAll();
        m_pItem = NULL;
        m_fileName.Empty();
        m_saved = TRUE;
        return FALSE;
    }

    m_fileName = fileName;
    ShowItem();
    m_saved = TRUE;  // Previewing a file must never rewrite it.
    return TRUE;
}

// Writes all items back to the open .cob file (same layout as LoadItems reads, with the updated
// remaining counts), then deletes them and forgets the file. Nothing is written if the file cannot
// be opened; the items are then kept (and freed by FreeItems).
// 0x004036e0
BOOL CObjectInjectorDlg::SaveItems()
{
    if (m_fileName.IsEmpty() || m_items.GetSize() == 0)
    {
        m_saved = TRUE;
        return FALSE;
    }

    CFile file;
    CFileException e;
    // modeCreate empties the file first: if writing fails half-way (disk full, read-only media that
    // still opens) the object file is lost.
    if (!file.Open(m_fileName, CFile::modeCreate | CFile::modeWrite, &e))
        return FALSE;

    BOOL ok = TRUE;
    try
    {
        CArchive ar(&file, CArchive::store, 0x1000, NULL);
        // the 16-bit item count, as LoadItems expects
        ar << (WORD)m_items.GetSize();
        for (int i = 0; i < m_items.GetSize(); i++)
        {
            CObject* item = m_items[i];
            if (item != NULL)
            {
                item->Serialize(ar);
            }
        }
        ar.Close();
    }
    catch (CException* ex)
    {
        if (ex != NULL && ex->m_bAutoDelete)
            delete ex;
        ok = FALSE;
    }

    file.Close();

    for (int i = 0; i < m_items.GetSize(); i++)
    {
        CObject* item = m_items[i];
        if (item != NULL)
            delete item;
    }
    m_items.SetSize(0, -1);
    m_pItem = NULL;
    m_fileName.Empty();
    m_saved = TRUE;
    return ok;
}

// The "use by" check: always bypassed so official 1996/1997/1998 CyberLife .cob packs remain usable.
// 0x00403990
BOOL CObjectInjectorDlg::IsInDate(CShopItem* item)
{
    // R-INJ-25: official CyberLife .cob packs shipped with 1997/1998 expiry dates, so always allow
    // loading regardless of the PC clock.
    (void)item;
    return TRUE;
}

// Adds an item to the list and tells it which canvas it will be drawn on.
// 0x00403a50
BOOL CObjectInjectorDlg::AddItem(CShopItem* item)
{
    if (item == NULL)
        return FALSE;

    m_items.Add(item);
    item->m_pCanvas = m_canvas.m_pDIB;
    return TRUE;
}

// "Inject" button: runs Inject unless an injection is still in progress.
// 0x00403a90
void CObjectInjectorDlg::OnInject()
{
    if (m_busy == 0) {
        HWND list = ::GetDlgItem(m_hWnd, 0x464);
        if (list)
            ::EnableWindow(list, FALSE);
        Inject();
        if (list) {
            ::EnableWindow(list, TRUE);
            UpdateButtons();
        }
        return;
    }
    AfxMessageBox("Still processing the last object added", MB_OK, 0);
    return;
}

// Life Kit folder browser. Keep actual filenames in the list and load only
// the selected file. Pair a COB with its RCB without parsing any other files.
static BOOL IsRemover(LPCSTR name)
{
    const char* ext = strrchr(name, '.');
    return ext && !lstrcmpiA(ext, ".rcb");
}

static CString Companion(LPCSTR path, LPCSTR ext)
{
    char name[MAX_PATH];
    lstrcpynA(name, path, MAX_PATH);
    char* dot = strrchr(name, '.');
    if (!dot || strlen(dot) != 4)
        return CString("");
    lstrcpyA(dot, ext);
    return CString(name);
}

void CObjectInjectorDlg::ListObjects(LPCSTR directory, LPCSTR selected)
{
    CString folder(directory);
    if (folder.GetLength() && directory[folder.GetLength()-1] != '\\')
        folder += '\\';
    SetDlgItemTextA(m_hWnd, 0x479, folder);
    HWND list = ::GetDlgItem(m_hWnd, 0x464);
    ::SendMessage(list, LB_RESETCONTENT, 0, 0);
    CString pattern(folder);
    pattern += "*";
    WIN32_FIND_DATAA data;
    HANDLE find = FindFirstFileA(pattern, &data);
    if (find != INVALID_HANDLE_VALUE) {
        do {
            LPCSTR name = data.cFileName;
            const char* ext = strrchr(name, '.');
            if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || !ext ||
                (lstrcmpiA(ext, ".cob") && !IsRemover(name)) ||
                folder.GetLength() + strlen(name) >= MAX_PATH)
                continue;
            if (IsRemover(name) && (!selected || lstrcmpiA(selected, name))) {
                CString cob(folder);
                cob += Companion(name, ".cob");
                if (GetFileAttributesA(cob) != INVALID_FILE_ATTRIBUTES)
                    continue;
            }
            ::SendMessageA(list, LB_ADDSTRING, 0, (LPARAM)name);
        } while (FindNextFileA(find, &data));
        FindClose(find);
    }
    int index = selected ? ::SendMessageA(list, LB_FINDSTRINGEXACT, -1, (LPARAM)selected) : 0;
    ::SendMessage(list, LB_SETCURSEL, index, 0);
    OnObjectChanged();
}

void CObjectInjectorDlg::UpdateButtons()
{
    BOOL add = m_pItem && !IsRemover(m_fileName) && m_quantity > 0;
    BOOL remove = m_pItem && (IsRemover(m_fileName) ? m_quantity > 0 :
        GetFileAttributesA(Companion(m_fileName, ".rcb")) != INVALID_FILE_ATTRIBUTES);
    ::EnableWindow(::GetDlgItem(m_hWnd, 0x3e9), add);
    ::EnableWindow(::GetDlgItem(m_hWnd, 0x47b), remove);
}

void CObjectInjectorDlg::ClearPreview()
{
    FreeItems();
    m_fileName.Empty();
    m_name.Empty();
    if (!HasObjectList(m_hWnd))
        UpdateData(FALSE);
    POINT pos = {0, 0};
    m_background.Draw(m_canvas.m_pDIB, FALSE, &pos, NULL);
    m_canvas.Draw(NULL, 0, 0);
}

void CObjectInjectorDlg::OnObjectChanged()
{
    if (m_busy)
        return;
    ClearPreview();
    HWND list = ::GetDlgItem(m_hWnd, 0x464);
    int index = ::SendMessage(list, LB_GETCURSEL, 0, 0);
    if (index != LB_ERR) {
        char dir[MAX_PATH] = "", name[MAX_PATH] = "";
        GetDlgItemTextA(m_hWnd, 0x479, dir, MAX_PATH);
        ::SendMessageA(list, LB_GETTEXT, index, (LPARAM)name);
        CString path(dir);
        path += name;
        LoadItems(path);
    }
    UpdateButtons();
}

void CObjectInjectorDlg::OnRemove()
{
    if (m_busy || !m_pItem || AfxMessageBox(0x79, MB_YESNO | MB_ICONQUESTION, 0) != IDYES)
        return;
    if (IsRemover(m_fileName)) {
        OnInject();
        return;
    }
    CString remover = Companion(m_fileName, ".rcb");
    ClearPreview();
    if (LoadItems(remover))
        OnInject();
    OnObjectChanged();
}

void CObjectInjectorDlg::OnCloseKit()
{
    if (!m_busy)
        ::PostMessage(m_pSheet->m_hWnd, WM_CLOSE, 0, 0);
}

void CObjectInjectorDlg::OnSelect()
{
    if (m_busy)
        return;
    if (!HasObjectList(m_hWnd))
        ClearPreview();

    // the dialog starts with an empty file name; BrowseFile receives the chosen path back in it
    char fileName[280] = "";

    const char* filter = "Object Files (*.cob; *.rcb)|*.cob;*.rcb|Remover Files (*.rcb)|*.rcb|All Files (*.*)|*.*||";
    CString title;
    title.LoadString(0x6f);

    BrowseFile(TRUE, fileName, filter, "cob", title);
}

// Loads the empty canvas picture Alima.bmp (used to wipe the canvas).
// 0x00403bf0
BOOL CObjectInjectorDlg::LoadBackground()
{
    return m_background.Load("Alima.bmp");
}

// Writes the items back to their file (if any are loaded) and frees them.
// 0x00403c10
void CObjectInjectorDlg::FreeItems()
{
    m_quantity = 0;
    UpdateData(FALSE);

    // SaveItems also deletes the items and empties the list when it runs.
    if (!m_saved && m_items.GetSize() != 0 && !m_fileName.IsEmpty())
        SaveItems();

    for (int i = 0; i < m_items.GetSize(); i++)
    {
        m_pNewItem = (CShopItem*)m_items[i];
        if (m_pNewItem != NULL)
            delete m_pNewItem;
    }

    m_pNewItem = NULL;
    m_pItem = NULL;
    m_items.RemoveAll();
    m_saved = TRUE;
}
