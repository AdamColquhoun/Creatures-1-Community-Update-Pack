// ---- Overview (plain English) ----
// The "Brain scanner" page (see scannerpage.h). The flow: OnCreate gets a
// brain-query macro from the game; OnInitDialog loads Scanner.bmp, saves a
// clean copy, works out where each brain grid cell is in the picture and
// starts a 1-second timer; every tick UpdateDisplay asks the game for the
// active neurons, wipes the picture and draws a "+" per active neuron.
//
// ScienceKit.exe (Creatures 1 applet "Science Kit") "Brain scanner" page CScannerPage (reconstruction; queue groups 15-16 = queues 15 /
// 16, CScannerPage A / B, prep 2026-12-13). Class declaration: src/scannerpage.h (members, layout, constructor / destructor, quirks and
// bugs). Ported from applets/healthkit's scannerpage.cpp (Health Kit's CScannerPage, its FINAL refs/scannerpage/ref.cpp, read-only)
// and checked against ScienceKit.exe's own bytes (archive/match/verify_ported_g15_16.py -> archive/logs/verify-ported-g15-16.log).
// ORIGINAL QUIRKs / BUGs to reproduce (see the header and the reference): OnSetFont ignores its argument; OnCreate overwrites m_macro;
// OnInitDialog returns TRUE when Create fails; the message map lists the palette pair twice; TogglePause leaves m_running;
// ReadActivity / UpdateDisplay / PlotCell have no range checks (m_colours indexed by an unchecked cell value).
// IMPLEMENT_DYNCREATE(CScannerPage, CPropertyPage) and the message map are written out below (not hooked).
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "scannerpage.h"
#include "sciencesheet.h"
#include "dib.h"

// RE_CLASS(CScannerPage)
// RE_HOOK(CreateObject, 0x00401000)
// RE_HOOK(GetRuntimeClass, 0x004010a0)
// RE_HOOK(GetMessageMap, 0x004010c0)
// RE_HOOK(CScannerPage, 0x004010d0)
// RE_HOOK(~CScannerPage, 0x00401210)
// RE_HOOK(DoDataExchange, 0x004012b0)
// RE_HOOK(OnCreate, 0x004012d0)
// RE_HOOK(OnDestroy, 0x00401350)
// RE_HOOK(OnSetFont, 0x004013a0)
// RE_HOOK(OnInitDialog, 0x004013b0)
// RE_HOOK(StopTimer, 0x00401490)
// RE_HOOK(OnPaint, 0x004014c0)
// RE_HOOK(OnPaletteChanged, 0x004014d0)
// RE_HOOK(OnQueryNewPalette, 0x004014e0)
// RE_HOOK(Setup, 0x004014f0)
// RE_HOOK(InitInterval, 0x00401550)
// RE_HOOK(SaveSettings, 0x00401580)
// RE_HOOK(InitPositions, 0x004015a0)
// RE_HOOK(InitColours, 0x004015e0)
// RE_HOOK(SaveBackground, 0x00401660)
// RE_HOOK(RestoreBackground, 0x004016c0)
// RE_HOOK(PlotCell, 0x00401700)
// RE_HOOK(ClearDisplay, 0x00401760)
// RE_HOOK(ClearPicture, 0x00401770)
// RE_HOOK(InitPage, 0x00401780)
// RE_HOOK(ClearActivity, 0x00401790)
// RE_HOOK(TogglePause, 0x004017b0)
// RE_HOOK(LoadSettings, 0x004017d0)
// RE_HOOK(Reload, 0x004017e0)
// RE_HOOK(UpdateDisplay, 0x00401820)
// RE_HOOK(ReadActivity, 0x00401880)
// RE_HOOK(RedrawPicture, 0x00401900)
// RE_HOOK(LoadLobeScript, 0x00401920)
// RE_HOOK(OnKillActive, 0x00401a30)
// RE_HOOK(OnSetActive, 0x00401a40)
// RE_HOOK(OnTimer, 0x00401a50)
// RE_HOOK(OnCmdClose, 0x00401a90)

// MFC run-time type plumbing: the base class is CPropertyPage.
static CRuntimeClass* __stdcall CScannerPage_GetBaseClass()  // 0x00401070
{
    return RUNTIME_CLASS(CPropertyPage);  // MFC40 data ordinal 1662 (inferred)
}

const CRuntimeClass CScannerPage::classCScannerPage = {
    "CScannerPage", sizeof(CScannerPage), 0xFFFF, &CScannerPage::CreateObject, &CScannerPage_GetBaseClass, NULL};  // 0x00416070
static const AFX_CLASSINIT _init_CScannerPage(RUNTIME_CLASS(CScannerPage));

// Messages not handled here go on to CPropertyPage's table.
static const AFX_MSGMAP* __stdcall CScannerPage_GetBaseMessageMap()  // 0x004010b0
{
    return &CPropertyPage::messageMap;  // MFC40 data ordinal 3745 (inferred)
}

// message map 0x00412000 (entries 0x00412008): ON_WM_CREATE, ON_WM_DESTROY, ON_WM_TIMER, ON_WM_PAINT, ON_WM_PALETTECHANGED,
// ON_WM_QUERYNEWPALETTE, ON_WM_PALETTECHANGED, ON_WM_QUERYNEWPALETTE (ORIGINAL QUIRK: the pair twice; the second is never reached),
// ON_COMMAND(0x488, OnCmdClose)
static const AFX_MSGMAP_ENTRY CScannerPage_messageEntries[] = {
    {WM_CREATE, 0, 0, 0, AfxSig_is, (AFX_PMSG)(int (CCmdTarget::*)(LPCREATESTRUCT))&CScannerPage::OnCreate},
    {WM_DESTROY, 0, 0, 0, AfxSig_vv, (AFX_PMSG)(void (CCmdTarget::*)())&CScannerPage::OnDestroy},
    {WM_TIMER, 0, 0, 0, AfxSig_vw, (AFX_PMSG)(void (CCmdTarget::*)(UINT))&CScannerPage::OnTimer},
    {WM_PAINT, 0, 0, 0, AfxSig_vv, (AFX_PMSG)(void (CCmdTarget::*)())&CScannerPage::OnPaint},
    {WM_PALETTECHANGED, 0, 0, 0, AfxSig_vW, (AFX_PMSG)(void (CCmdTarget::*)(CWnd*))&CScannerPage::OnPaletteChanged},
    {WM_QUERYNEWPALETTE, 0, 0, 0, AfxSig_bv, (AFX_PMSG)(BOOL (CCmdTarget::*)())&CScannerPage::OnQueryNewPalette},
    {WM_COMMAND, 0, 0x488, 0x488, AfxSig_vv, (AFX_PMSG)(void (CCmdTarget::*)())&CScannerPage::OnCmdClose},
    {0, 0, 0, 0, AfxSig_end, (AFX_PMSG)0}};
const AFX_MSGMAP CScannerPage::messageMap = {&CScannerPage_GetBaseMessageMap, CScannerPage_messageEntries};

// Lets MFC create the page from its class record (DYNCREATE boilerplate).
// 0x00401000
CObject* __stdcall CScannerPage::CreateObject()
{
    return new CScannerPage;
}

// Returns the run-time class record (MFC boilerplate).
// 0x004010a0
CRuntimeClass* CScannerPage::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CScannerPage::classCScannerPage;
}

// Returns the message table (MFC boilerplate).
// 0x004010c0
const AFX_MSGMAP* CScannerPage::GetMessageMap() const
{
    return &CScannerPage::messageMap;
}

// Constructor: uses dialog template 134; nothing connected yet.
// 0x004010d0
CScannerPage::CScannerPage() : CPropertyPage(CScannerPage::IDD)
{
    m_pSheet = NULL;
    m_macro = 0;
    m_scriptLoaded = FALSE;
    m_pFont = NULL;
    m_savedBits = NULL;
    m_savedSize = 0;
    m_timer = 0;
    m_timerRunning = FALSE;
    m_nextTimerId = 0;
    m_interval = 1000;
    m_paused = FALSE;
    m_running = FALSE;
    memset(m_activity, 0, sizeof(m_activity));
    memset(m_colours, 0, sizeof(m_colours));
}

// Destructor: nothing to do (members clean up themselves).
// 0x00401210
CScannerPage::~CScannerPage()
{
}

// Connects dialog control 0x3fb (the picture frame) to m_frame.
// 0x004012b0
void CScannerPage::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX, 0x3fb, m_frame);
}

// WM_CREATE: refuses to exist without a sheet, then asks the game for a macro
// in mode 2 ("ask the brain"), and applies the font. -1 = creation fails.
// 0x004012d0
int CScannerPage::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (m_pSheet == NULL)
        return -1;

    if ((int)Default() == -1)
        return -1;

    m_macro = m_pSheet->InitMacro(2, m_macro);
    if (m_macro == 0)
        return -1;

    m_nextTimerId = 0;

    if (m_pFont != NULL)
        ::SendMessage(m_hWnd, WM_SETFONT, (WPARAM)m_pFont->m_hObject, TRUE);

    return 0;
}

// WM_DESTROY: stops the timer, frees the saved picture copy, clears the title.
// (If OnInitDialog stopped early, m_timer was never set and an undefined timer
// id is killed, which is harmless: the call just fails.)
// 0x00401350
void CScannerPage::OnDestroy()
{
    if (m_timer != 0) {
        KillTimer(m_timer);
    }
    if (m_savedBits != NULL) {
        delete[] m_savedBits;
        m_savedBits = NULL;
    }
    SaveSettings();
    m_title.Empty();
    Default();
}

// Always uses the sheet's font, whatever Windows suggests.
// 0x004013a0
void CScannerPage::OnSetFont(CFont* pFont)
{
    CPropertyPage::OnSetFont(m_pFont);
}

// Dialog ready: loads the brain picture into the frame, prepares colours,
// the clean copy and the cell positions, starts the 1-second timer and
// gives the game the macro's script.
// 0x004013b0
BOOL CScannerPage::OnInitDialog()
{
    CPropertyPage::OnInitDialog();
    m_paused = m_pSheet->IsSheetPaused();
    m_running = !m_paused;
    RECT rect;
    ::GetClientRect(m_frame.m_hWnd, &rect);
    if (!m_picture.Create(&m_frame, rect, "Scanner.bmp", 0x474, 1, NULL))
        return FALSE;
    InitColours();
    SaveBackground();
    InitPositions();
    InitPage();
    ClearDisplay();
    InitInterval();
    m_timer = SetTimer(++m_nextTimerId, m_interval, NULL);
    m_timerRunning = (m_timer != 0);
    LoadLobeScript();
    return TRUE;
}

// Stops the refresh timer (window closing).
// 0x00401490
void CScannerPage::StopTimer()
{
    if (m_timerRunning) {
        KillTimer(m_timer);
        m_timerRunning = FALSE;
    }
}

// WM_PAINT: default painting (the picture control paints itself).
// 0x004014c0
void CScannerPage::OnPaint()
{
    Default();
}

// Another window changed the palette: re-apply ours.
// 0x004014d0
void CScannerPage::OnPaletteChanged(CWnd* pFocusWnd)
{
    if (pFocusWnd != this) {
        OnQueryNewPalette();
    }
}

// We get the focus: let the picture realise its palette.
// 0x004014e0
BOOL CScannerPage::OnQueryNewPalette()
{
    return m_picture.OnQueryNewPalette();
}

// Prepares the page before it is added to the sheet: owner, tab text (no
// icon), font.
// 0x004014f0
BOOL CScannerPage::Setup(CScienceSheet* sheet, LPCSTR title, CFont* font)
{
    m_pSheet = sheet;
    m_title = title;
    m_psp.pszTitle = m_title;
    m_psp.dwFlags |= PSP_USETITLE;
    m_psp.hIcon = NULL;
    m_psp.dwFlags |= PSP_USEHICON;
    m_pFont = font;
    m_timerRunning = FALSE;
    return TRUE;
}

// Sets the refresh period to 1 second. (The registry test can never fail and
// LoadSettings does nothing: leftovers of a settings feature.)
// 0x00401550
BOOL CScannerPage::InitInterval()
{
    if (m_pSheet == NULL)
        return FALSE;
    m_interval = 1000;
    LoadSettings();
    return TRUE;
}

// Would save settings; does nothing useful (always TRUE).
// 0x00401580
BOOL CScannerPage::SaveSettings()
{
    return m_pSheet != NULL;
}

// Works out the pixel position of each of the 64 x 48 grid cells: brain x
// goes across from pixel 8, brain y goes down from pixel 5, 4 pixels apart.
// (The variable names say rows / cols, but the outer loop is the x axis.)
// 0x004015a0
BOOL CScannerPage::InitPositions()
{
    int x = 8;
    CPoint* cell = m_cellPos;
    int rows = 0x40;
    do {
        int y = 5;
        int cols = 0x30;
        do {
            cell->x = x;
            cell->y = y;
            cell++;
            y += 4;
            cols--;
        } while (cols != 0);
        x += 4;
        rows--;
    } while (rows != 0);
    return TRUE;
}

// The 16 activity colours, as slots in the picture's palette, from dim
// (level 0) to bright (level 15).
// 0x004015e0
BOOL CScannerPage::InitColours()
{
    m_colours[0] = 0x25;
    m_colours[1] = 0x29;
    m_colours[2] = 0x2b;
    m_colours[3] = 0x67;
    m_colours[4] = 0x6b;
    m_colours[5] = 0x72;
    m_colours[6] = 0x80;
    m_colours[7] = 0x82;
    m_colours[8] = 0x86;
    m_colours[9] = 0xa9;
    m_colours[10] = 0xac;
    m_colours[11] = 0xb5;
    m_colours[12] = 0xbc;
    m_colours[13] = 0xbd;
    m_colours[14] = 0xe4;
    m_colours[15] = 0xf2;
    return TRUE;
}

// Keeps a copy of the picture's pixels (the empty brain map) so that old
// marks can be wiped by copying it back.
// 0x00401660
BOOL CScannerPage::SaveBackground()
{
    CDIB* pDIB = m_picture.m_pDIB;
    if (pDIB == NULL || pDIB->m_pBMI == NULL || pDIB->m_pBits == NULL)
        return FALSE;
    m_savedSize = pDIB->m_pBMI->bmiHeader.biSizeImage;
    if (m_savedBits != NULL) {
        delete[] m_savedBits;
        m_savedBits = NULL;
    }
    if (m_savedSize == 0)
        return FALSE;
    m_savedBits = new BYTE[m_savedSize];
    if (m_savedBits == NULL)
        return FALSE;
    memcpy(m_savedBits, pDIB->m_pBits, m_savedSize);
    return TRUE;
}

// Copies the clean picture back over the displayed one, erasing all marks.
// 0x004016c0
BOOL CScannerPage::RestoreBackground()
{
    if (m_savedBits == NULL || m_picture.m_pDIB == NULL ||
        m_picture.m_pDIB->m_pBMI == NULL || m_picture.m_pDIB->m_pBits == NULL)
        return FALSE;

    DWORD imgSize = m_picture.m_pDIB->m_pBMI->bmiHeader.biSizeImage;
    DWORD size = (m_savedSize < imgSize) ? m_savedSize : imgSize;
    memcpy(m_picture.m_pDIB->m_pBits, m_savedBits, size);
    return TRUE;
}

// Draws a "+" of 5 pixels (centre, left, right, above, below) in the given
// colour at the cell's position. "row" is the brain x, "col" the brain y.
// 0x00401700
void CScannerPage::PlotCell(int row, int col, BYTE colour)
{
    if (row < 0 || row >= 64 || col < 0 || col >= 48)
        return;
    CDIB* pDIB = m_picture.m_pDIB;
    if (pDIB == NULL || pDIB->m_pBMI == NULL || pDIB->m_pBits == NULL)
        return;
    int x = m_cellPos[row * 48 + col].x;
    int y = m_cellPos[row * 48 + col].y;
    BYTE* p;
    if ((p = pDIB->GetPixelAddress(x, y)) != NULL) *p = colour;
    if ((p = pDIB->GetPixelAddress(x - 1, y)) != NULL) *p = colour;
    if ((p = pDIB->GetPixelAddress(x + 1, y)) != NULL) *p = colour;
    if ((p = pDIB->GetPixelAddress(x, y - 1)) != NULL) *p = colour;
    if ((p = pDIB->GetPixelAddress(x, y + 1)) != NULL) *p = colour;
}

// Wipes the marks from the picture.
// 0x00401760
BOOL CScannerPage::ClearDisplay()
{
    ClearPicture();
    return TRUE;
}

// Wipes the marks from the picture (same as ClearDisplay).
// 0x00401770
BOOL CScannerPage::ClearPicture()
{
    RestoreBackground();
    return TRUE;
}

// Placeholder for page set-up; does nothing.
// 0x00401780
BOOL CScannerPage::InitPage()
{
    return TRUE;
}

// Forgets all activity (the whole 64 x 64 grid to 0).
// 0x00401790
BOOL CScannerPage::ClearActivity()
{
    static_assert(sizeof(m_activity) == 0x1000, "m_activity must span 0x400 DWORDs");
    memset(m_activity, 0, sizeof(m_activity));
    return TRUE;
}

// Pause state of the kit changed: flip the flag (OnTimer skips while paused).
// 0x004017b0
void CScannerPage::TogglePause()
{
    m_paused = !m_paused;
}

// Placeholder for loading settings; does nothing.
// 0x004017d0
BOOL CScannerPage::LoadSettings()
{
    return TRUE;
}

// A different creature was selected: clear everything, reload the script and
// refresh at once. Does nothing if the page window does not exist yet
// (pages are only created when first shown).
// 0x004017e0
BOOL CScannerPage::Reload()
{
    if (m_hWnd == NULL) {
        return TRUE;
    }
    // Recreate the mode-2 macro holder so its cached TARG rebinds to the
    // newly selected creature (prevents R-HLT-21-style stale brain reads).
    if (m_pSheet != NULL) {
        LONG newMacro = m_pSheet->InitMacro(2, m_macro);
        if (newMacro != 0)
            m_macro = newMacro;
    }
    ClearActivity();
    ClearDisplay();
    LoadLobeScript();
    UpdateDisplay();
    return TRUE;
}

// One refresh: if the game answered, draw a "+" for every active cell in
// brain columns x 0-63 and rows y 0-47, then copy the picture to the screen.
// 0x00401820
void CScannerPage::UpdateDisplay()
{
    if (ReadActivity() != 0) {
        int row = 0;
        int offset = 0;
        do {
            int col = 0;
            do {
                BYTE v = ((BYTE*)m_activity)[offset + col];
                if (v != 0) {
                    if (v > 15)
                        v = 15;
                    PlotCell(row, col, m_colours[v]);
                }
                col = col + 1;
            } while (col < 0x30);
            offset = offset + 0x40;
            row = row + 1;
        } while (offset < 0x1000);
        RedrawPicture();
    }
}

// Asks the game for the current neuron activity and fills m_activity from it.
// The reply is a string of 3-character groups, one per active neuron: x, y and
// level, each as a character '0' + value (so '0'..'o' for 0..63).
// 0x00401880
BOOL CScannerPage::ReadActivity()
{
    if (m_scriptLoaded == 0)
        return FALSE;
    // Runs the brain query in the game; the reply text lands in the sheet's buffer.
    if (!m_pSheet->RequestReply(m_macro) || m_pSheet->m_reply == NULL)
        return FALSE;
    ClearActivity();
    ClearPicture();
    const char* p = (const char*)m_pSheet->m_reply;
    while (p[0] != '\0' && p[1] != '\0' && p[2] != '\0') {
        BYTE x = (BYTE)(p[0] - '0');
        BYTE y = (BYTE)(p[1] - '0');
        BYTE v = (BYTE)(p[2] - '0');
        if (x < 64 && y < 64) {
            if (v > 15)
                v = 15;
            ((BYTE*)m_activity)[x * 64 + y] = v;
        }
        p += 3;
    }
    return TRUE;
}

// 0x00401900
void CScannerPage::RedrawPicture()
{
    m_picture.Draw(NULL, 0, 0);
}

// Gives the macro its script: "inst,setv var0 1,endm", i.e. run instantly,
// set variable 0 to 1, end.
// REVIEW-QUIRK R-SCI-13: kept as-is for wire compatibility; the game's mode-2
// handler (CMacroHolder::AskBrain) does not execute this script text and always
// queries with m_vars[0] == 0 (neuron outputs).
// 0x00401920
BOOL CScannerPage::LoadLobeScript()
{
    if (m_macro == 0) {
        m_scriptLoaded = FALSE;
        return FALSE;
    }

    char script[0x1000] = "";
    int n = _snprintf(script, sizeof(script), "inst,setv var0 %d,endm", 1);
    if (n < 0 || n >= (int)sizeof(script)) {
        m_scriptLoaded = FALSE;
        return FALSE;
    }
    script[sizeof(script) - 1] = '\0';

    m_scriptLoaded = m_pSheet->LoadScript(m_macro, script);
    return m_scriptLoaded;
}

// Leaving the page: default behaviour.
// 0x00401a30
BOOL CScannerPage::OnKillActive()
{
    return CPropertyPage::OnKillActive();
}

// Entering the page: default behaviour.
// 0x00401a40
BOOL CScannerPage::OnSetActive()
{
    return CPropertyPage::OnSetActive();
}

// WM_TIMER: the refresh timer updates the display unless the kit is paused.
// The "this == NULL" test is a defensive leftover that can never be true.
// 0x00401a50
void CScannerPage::OnTimer(UINT nIDEvent)
{
    if (m_hWnd == NULL) {
        StopTimer();
        return;
    }
    if (m_timer != nIDEvent) {
        Default();
        return;
    }
    if (!m_paused) {
        UpdateDisplay();
    }
}

// The page's Close button: closes the whole kit.
// 0x00401a90
void CScannerPage::OnCmdClose()
{
    m_pSheet->OnClose();
}
