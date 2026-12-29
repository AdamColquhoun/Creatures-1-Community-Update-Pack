// ---- Overview (plain English) ----
// The "Drives and needs" tab. When its window is created it gets a mode-1 (run-and-reply) macro holder
// from the game, builds five meters that share one scale-and-pointer picture and one palette, sets their
// labels, and loads one CAOS script that reports sixteen numbers. Every second (unless paused) it runs
// the script, parses the reply ("n|n|n|...") and moves the five pointers.
//
// HealthKit.exe (Creatures 1 applet "Health Kit") "Drives and needs" page
// CStatePage (reconstruction; queues 22 / 23 = CStatePage A / B, queue groups 22-23 prep 2026-12-12), written from HealthKit.exe's own
// bytes (archive/match/verify_ported_g22_23.py -> archive/logs/verify-ported-g22-23.log). Masked byte-identical to sibling code (only call
// targets / relocated dwords differ): CreateObject / GetRuntimeClass / GetMessageMap (Owner's Kit's CPhotoPage head, CreateObject's size
// immediate aside), OnPaint (Owner's Kit's COwnerPage::OnPaint), OnPaletteChanged (CPhotoPage's), LoadSettings / SaveSettings /
// LoadPalette (Breeder's Kit's CPregnancyPage's), InitPage (Breeder's Kit's CAddObjectPage::InitPage), OnKillActive / OnSetActive
// (CPhotoPage's), OnCmdClose (Owner's Kit's CCertificatePage's): 12 members. The same shape modulo displacements / ids: OnSetFont
// (CPhotoPage's), StopTimer (COwnerPage's), TogglePause (CPhotoPage's), InitControls (COwnerPage::InitFields), DoDataExchange (Breeder's
// Kit's CFertilityPage's), Setup (Score Kit's CScorePage's), Unused5 (an empty stub). NEW (read end to end): the constructor /
// destructor, OnCreate, OnDestroy, OnInitDialog, OnQueryNewPalette, SaveDriveNames, CreateGauges, InitDisplay, InitLabels, UpdateGauges,
// ReadDrives, LoadDriveScript, OnTimer. SaveDriveNames and Unused5 are UNREFERENCED in HealthKit.exe.
// Class declaration (members, constructor / destructor layout): src/statepage.h.
// IMPLEMENT_DYNCREATE(CStatePage, CPropertyPage) and its message map written out (MFC 4.0, _AFXDLL). Compiler-generated or inline MFC
// code, not reconstructed as source: 0x00402cd0 _GetBaseClass and 0x00402d10 _GetBaseMessageMap (the static functions below), 0x00402ce0
// / 0x00402cf0 the AFX_CLASSINIT initializer (static object 0x0041683c), 0x004030a0 the scalar deleting destructor, the EH funclets
// (CreateObject 0x00402cc5; constructor 0x00402f37..0x0040308d; destructor 0x0040317d..0x0040324a; SaveDriveNames 0x00403784..0x004037b9;
// LoadPalette 0x00403b47..0x00403b79; InitLabels 0x00403d75..0x00403d9f; the copies' 0x004040e7..0x0040423f), the file-end inline copies
// ~CException 0x004040a0 / CException's scalar deleting destructor 0x004040f0 / CFileException's 0x00404160 / ~CFileException 0x004041e0.
// The base handlers are MFC 4.0 inlines: CWnd::OnCreate / OnDestroy / OnPaint / OnTimer = Default(); CWnd::SetFont = SendMessage(
// WM_SETFONT, GetSafeHandle(), bRedraw); CWnd::Invalidate / GetClientRect / SetTimer / KillTimer = the USER32 calls on m_hWnd;
// CWnd::GetSafeHwnd = this ? m_hWnd : NULL.
// ORIGINAL QUIRKs: OnSetFont ignores its argument (m_pFont); OnCreate overwrites m_macro with InitMacro's result (0 fails the creation);
// OnInitDialog returns TRUE when CreateGauges fails (no labels, no timer, m_timerRunning unchanged); m_initialised and m_running are
// written, never read; OnQueryNewPalette returns TRUE on both paths; SaveDriveNames returns without ar.Close() / file.Close() (the
// destructors close). ORIGINAL BUGs: CreateGauges leaks the palette block when a gauge's Create fails, and LoadPalette's -1 (no registry
// key) passes its test (the gauges get an unread palette); ReadDrives trusts the reply to hold sixteen numbers (ParseNumber walks past its
// end otherwise) and m_driveIndex to be 1..16; OnTimer's GetSafeHwnd() == NULL branch calls StopTimer() even for this == NULL.
// Uninitialised reads: the constructor leaves m_timer, m_timerRunning (until Setup), m_paused, m_values and m_driveIndex unset; the suite
// gives each an explicit value.
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "statepage.h"
#include "healthsheet.h"
#include "registryhandler.h"
#include "strhelpers.h"

// RE_CLASS(CStatePage)
// RE_HOOK(CreateObject, 0x00402c60)
// RE_HOOK(GetRuntimeClass, 0x00402d00)
// RE_HOOK(GetMessageMap, 0x00402d20)
// RE_HOOK(CStatePage, 0x00402d30)
// RE_HOOK(~CStatePage, 0x004030c0)
// RE_HOOK(DoDataExchange, 0x00403260)
// RE_HOOK(OnCreate, 0x00403330)
// RE_HOOK(OnDestroy, 0x004033d0)
// RE_HOOK(OnSetFont, 0x00403410)
// RE_HOOK(OnInitDialog, 0x00403420)
// RE_HOOK(StopTimer, 0x004034b0)
// RE_HOOK(OnPaint, 0x004034e0)
// RE_HOOK(OnPaletteChanged, 0x004034f0)
// RE_HOOK(OnQueryNewPalette, 0x00403500)
// RE_HOOK(Setup, 0x00403550)
// RE_HOOK(LoadSettings, 0x004035b0)
// RE_HOOK(SaveSettings, 0x004035d0)
// RE_HOOK(SaveDriveNames, 0x004035f0)
// RE_HOOK(CreateGauges, 0x004037d0)
// RE_HOOK(LoadPalette, 0x004038e0)
// RE_HOOK(InitDisplay, 0x00403b90)
// RE_HOOK(TogglePause, 0x00403bc0)
// RE_HOOK(InitPage, 0x00403be0)
// RE_HOOK(InitLabels, 0x00403bf0)
// RE_HOOK(UpdateGauges, 0x00403db0)
// RE_HOOK(ReadDrives, 0x00403df0)
// RE_HOOK(InitControls, 0x00403e90)
// RE_HOOK(LoadDriveScript, 0x00403f10)
// RE_HOOK(OnKillActive, 0x00404020)
// RE_HOOK(OnSetActive, 0x00404030)
// RE_HOOK(Unused5, 0x00404040)
// RE_HOOK(OnTimer, 0x00404050)
// RE_HOOK(OnCmdClose, 0x00404090)

// MFC plumbing (IMPLEMENT_DYNCREATE / BEGIN_MESSAGE_MAP written out): type record and message table.
static CRuntimeClass* __stdcall CStatePage_GetBaseClass()  // 0x00402cd0
{
    return RUNTIME_CLASS(CPropertyPage);  // MFC40 data ordinal 1662 (inferred)
}

const CRuntimeClass CStatePage::classCStatePage = {
    "CStatePage", sizeof(CStatePage), 0xFFFF, &CStatePage::CreateObject, &CStatePage_GetBaseClass, NULL};  // 0x00416100
static const AFX_CLASSINIT _init_CStatePage(RUNTIME_CLASS(CStatePage));

static const AFX_MSGMAP* __stdcall CStatePage_GetBaseMessageMap()  // 0x00402d10
{
    return &CPropertyPage::messageMap;  // MFC40 data ordinal 3745 (inferred)
}

// message map 0x00412338 (entries 0x00412340): ON_WM_CREATE, ON_WM_DESTROY, ON_WM_TIMER, ON_WM_PAINT, ON_WM_PALETTECHANGED,
// ON_WM_QUERYNEWPALETTE, ON_COMMAND(0x463, OnCmdClose)
static const AFX_MSGMAP_ENTRY CStatePage_messageEntries[] = {
    {WM_CREATE, 0, 0, 0, AfxSig_is, (AFX_PMSG)(int (CCmdTarget::*)(LPCREATESTRUCT))&CStatePage::OnCreate},
    {WM_DESTROY, 0, 0, 0, AfxSig_vv, (AFX_PMSG)(void (CCmdTarget::*)())&CStatePage::OnDestroy},
    {WM_TIMER, 0, 0, 0, AfxSig_vw, (AFX_PMSG)(void (CCmdTarget::*)(UINT))&CStatePage::OnTimer},
    {WM_PAINT, 0, 0, 0, AfxSig_vv, (AFX_PMSG)(void (CCmdTarget::*)())&CStatePage::OnPaint},
    {WM_PALETTECHANGED, 0, 0, 0, AfxSig_vW, (AFX_PMSG)(void (CCmdTarget::*)(CWnd*))&CStatePage::OnPaletteChanged},
    {WM_QUERYNEWPALETTE, 0, 0, 0, AfxSig_bv, (AFX_PMSG)(BOOL (CCmdTarget::*)())&CStatePage::OnQueryNewPalette},
    {WM_COMMAND, 0, 0x463, 0x463, AfxSig_vv, (AFX_PMSG)(void (CCmdTarget::*)())&CStatePage::OnCmdClose},
    {0, 0, 0, 0, AfxSig_end, (AFX_PMSG)0}};
const AFX_MSGMAP CStatePage::messageMap = {&CStatePage_GetBaseMessageMap, CStatePage_messageEntries};

// MFC plumbing: creates an object for the run-time class system.
// 0x00402c60
CObject* __stdcall CStatePage::CreateObject()
{
    return new CStatePage;
}

// MFC plumbing: run-time type information.
// 0x00402d00
CRuntimeClass* CStatePage::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CStatePage::classCStatePage;
}

// MFC plumbing: this class's message table.
// 0x00402d20
const AFX_MSGMAP* CStatePage::GetMessageMap() const
{
    return &CStatePage::messageMap;
}

// Constructor: builds the member controls; the page is tied to its sheet later by Setup.
// 0x00402d30
CStatePage::CStatePage() : CPropertyPage(CStatePage::IDD)
{
    m_pSheet = NULL;
    m_macro = 0;
    m_scriptLoaded = FALSE;
    m_pFont = NULL;
    m_initialised = FALSE;
    m_timer = 0;
    m_nextTimerId = 1;
    m_paused = FALSE;
    m_running = FALSE;
    m_timerRunning = FALSE;
    memset(m_values, 0, sizeof(m_values));
    memset(m_drives, 0, sizeof(m_drives));
    memset(m_driveIndex, 0, sizeof(m_driveIndex));
    memset(m_gaugeFrames, 0, sizeof(m_gaugeFrames));
    memset(m_labels, 0, sizeof(m_labels));
}

// Destructor: the members clean up after themselves.
// 0x004030c0
CStatePage::~CStatePage()
{
}

// Connects the dialog's controls to the member objects: five label statics and five gauge frames.
// 0x00403260
void CStatePage::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX, 0x43c, m_statics[0]);
    DDX_Control(pDX, 0x43d, m_statics[1]);
    DDX_Control(pDX, 0x43e, m_statics[2]);
    DDX_Control(pDX, 0x43f, m_statics[3]);
    DDX_Control(pDX, 0x440, m_statics[4]);
    DDX_Control(pDX, 0x417, m_statics[5]);
    DDX_Control(pDX, 0x41b, m_statics[6]);
    DDX_Control(pDX, 0x418, m_statics[7]);
    DDX_Control(pDX, 0x442, m_statics[8]);
    DDX_Control(pDX, 0x41a, m_statics[9]);
}

// WM_CREATE: asks the game for a mode-1 macro holder (run now, reply with text), sets the font and
// creates the labels' 18-pixel font. Fails the creation when the game link gives no holder.
// 0x00403330
int CStatePage::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (m_pSheet == NULL)
        return -1;
    if ((int)Default() == -1)
        return -1;
    m_macro = m_pSheet->InitMacro(1, m_macro);
    if (m_macro == 0)
        return -1;
    m_nextTimerId = 1;
    if (m_pFont != NULL)
        ::SendMessage(m_hWnd, WM_SETFONT, (WPARAM)m_pFont->m_hObject, TRUE);
    return m_font.Create(0x12, 4, 0, VARIABLE_PITCH, FF_SWISS, NULL) ? 0 : -1;
}

// WM_DESTROY: kills the polling timer.
// 0x004033d0
void CStatePage::OnDestroy()
{
    if (m_timer != 0) {
        ::KillTimer(m_hWnd, m_timer);
        m_timer = 0;
    }
    SaveSettings();
    m_title.Empty();
    Default();
}

// Font hook: always uses the sheet's font, whatever font Windows suggests.
// 0x00403410
void CStatePage::OnSetFont(CFont* pFont)
{
    CPropertyPage::OnSetFont(m_pFont);
}

// First display of the page: builds the gauges and labels, starts the 1-second timer and loads the
// script. Note that the page window (and so this polling) only exists once the user has opened the tab.
// 0x00403420
BOOL CStatePage::OnInitDialog()
{
    CPropertyPage::OnInitDialog();
    m_initialised = TRUE;
    m_paused = m_pSheet->IsSheetPaused();
    InitControls();
    if (!CreateGauges())
        return TRUE;
    InitLabels();
    LoadSettings();
    m_timer = ::SetTimer(m_hWnd, m_nextTimerId++, 1000, NULL);
    InitDisplay();
    m_timerRunning = TRUE;
    return TRUE;
}

// Stops the polling timer (window closing).
// 0x004034b0
void CStatePage::StopTimer()
{
    if (m_timerRunning) {
        KillTimer(m_timer);
        m_timerRunning = FALSE;
    }
}

// WM_PAINT: default painting (the gauges paint themselves).
// 0x004034e0
void CStatePage::OnPaint()
{
    Default();
}

// Another window changed the system palette: re-apply ours (unless we caused it).
// 0x004034f0
void CStatePage::OnPaletteChanged(CWnd* pFocusWnd)
{
    if (pFocusWnd != this) {
        OnQueryNewPalette();
    }
}

// Realises the gauges' palette and repaints the five gauges if colours changed.
// 0x00403500
BOOL CStatePage::OnQueryNewPalette()
{
    if (m_gauges[0].OnQueryNewPalette()) {
        for (int i = 0; i < 5; i++)
            m_gauges[i].Invalidate(FALSE);
        return TRUE;
    }
    return TRUE;
}

// Called by the sheet before the page is added: remembers the sheet, the tab title and the font.
// 0x00403550
BOOL CStatePage::Setup(CHealthSheet* sheet, LPCSTR title, CFont* font)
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

// Placeholder for loading settings: only tests that the sheet's registry object exists (always true).
// 0x004035b0
BOOL CStatePage::LoadSettings()
{
    return &m_pSheet->m_registry != NULL;
}

// Placeholder for saving settings: the same do-nothing test.
// 0x004035d0
BOOL CStatePage::SaveSettings()
{
    return &m_pSheet->m_registry != NULL;
}

// Writes the five label texts to "driveout.str" (an archive: WORD 5, then five strings). Dead code: a
// developer tool left in the program; nothing calls it.
// 0x004035f0
BOOL CStatePage::SaveDriveNames()
{
    char name[] = "driveout.str";
    CFile file;
    CFileException e;
    if (!file.Open(name, CFile::modeCreate | CFile::modeWrite, &e)) {
        if (!e.ReportError(MB_OK, 0))
            AfxMessageBox("Can not create data file.", MB_OK, 0);
        return FALSE;
    }
    CArchive ar(&file, CArchive::store, 0x1000, NULL);
    CString text;
    ar << (WORD)5;
    CStatic** label = m_labels;
    int count = 5;
    do {
        (*label)->GetWindowText(text);
        ar << text;
        label++;
        count--;
    } while (count != 0);
    text.Empty();
    return TRUE;
}

// Creates the five gauges inside their frames. Gauge 0 loads the scale / pointer picture ("Gauge.spr");
// gauges 1..4 borrow gauge 0's picture. All use the game's palette.
// 0x004037d0
BOOL CStatePage::CreateGauges()
{
    void* pColors = operator new(0x400);
    if (pColors == NULL)
        return FALSE;
    if (LoadPalette((RGBQUAD*)pColors) == 0) {
        operator delete(pColors);
        return FALSE;
    }
    RECT rect;
    ::GetClientRect(m_gaugeFrames[0]->m_hWnd, &rect);
    if (!m_gauges[0].Create(m_gaugeFrames[0], rect, NULL, 0x474, 1, (RGBQUAD*)pColors, NULL)) {
        operator delete(pColors);
        return FALSE;
    }
    // this+0x19c == m_gauges[0].m_pSprite (0x138 + 0x64), read after the first Create returns
    CPhasedSprite* sprite = m_gauges[0].m_pSprite;
    for (int i = 1; i < 5; i++) {
        ::GetClientRect(m_gaugeFrames[i]->m_hWnd, &rect);
        if (!m_gauges[i].Create(m_gaugeFrames[i], rect, NULL, 0x474, 1, (RGBQUAD*)pColors, sprite)) {
            operator delete(pColors);
            return FALSE;
        }
    }
    operator delete(pColors);
    return TRUE;
}

// Reads the game's 256-colour palette: <Palette Directory>\palette.dta from the registry, 3 bytes
// (red, green, blue) per colour on a 0..63 scale, multiplied by 4 to get 0..252.
// 0x004038e0
BOOL CStatePage::LoadPalette(RGBQUAD* pColors)
{
    if (pColors == NULL)
        return FALSE;
    CRegistryHandler registry;
    if (!registry.Open("Gameware Development", "Creatures 1", "1.0"))
        return FALSE;

    // FIXED (R-HLT-15): widen path buffer to MAX_PATH and append safely.
    char path[MAX_PATH];
    memset(path, 0, sizeof(path));
    registry.GetString(TRUE, "Palette Directory", path, sizeof(path), "");
    path[sizeof(path) - 1] = '\0';

    const char name[] = "palette.dta";
    size_t len = strlen(path);
    if (len + sizeof(name) > sizeof(path))
        return FALSE;
    memcpy(path + len, name, sizeof(name));

    CFile file;
    CFileException e;
    if (!file.Open(path, CFile::modeRead, &e)) {
        if (!e.ReportError(MB_OK, 0))
            AfxMessageBox("Can not open data file.", MB_OK, 0);
        return 0;
    }

    CArchive ar(&file, CArchive::load, 0x1000, NULL);
    for (int i = 0; i < 256; i++) {
        BYTE c;
        ar >> c;
        pColors[i].rgbRed = c << 2;
        ar >> c;
        pColors[i].rgbGreen = c << 2;
        ar >> c;
        pColors[i].rgbBlue = c << 2;
        pColors[i].rgbReserved = 0;
    }
    return 1;
}

// Resets the five gauge values and loads the polling script.
// 0x00403b90
BOOL CStatePage::InitDisplay()
{
    for (int i = 0; i < 5; i++)
        m_values[i] = 0;
    InitPage();
    LoadDriveScript();
    return TRUE;
}

// Flips this page's pause flag (the timer does nothing while paused).
// 0x00403bc0
void CStatePage::TogglePause()
{
    m_paused = (m_paused == 0);
    m_running = (m_paused == 0);
}

// Empty placeholder.
// 0x00403be0
void CStatePage::InitPage()
{
}

// Sets the five label texts (strings 0x68..0x6c: Pain, Hunger, Exhaustion, Sleepiness, Boredom) and
// chooses which of the sixteen reply numbers each gauge shows: numbers 1, 3, 6, 7 and 11 (counted
// from 1). These are exactly the positions of pain, hunger, tiredness, sleepiness and boredom in
// Creatures 1's list of 16 drives (pain, need for pleasure, hunger, coldness, hotness, tiredness,
// sleepiness, loneliness, crowdedness, fear, boredom, ...; the order players' documentation gives,
// the game source does not name the drives), counted from 1. See R-HLT-07.
// 0x00403bf0
BOOL CStatePage::InitLabels()
{
    CString pain;
    pain.LoadString(0x68);
    m_labels[0]->SetWindowText(pain);
    m_driveIndex[0] = 1;

    CString hunger;
    hunger.LoadString(0x69);
    m_labels[1]->SetWindowText(hunger);
    m_driveIndex[1] = 3;

    CString tiredness;
    tiredness.LoadString(0x6a);
    m_labels[2]->SetWindowText(tiredness);
    m_driveIndex[2] = 6;

    CString sleepiness;
    sleepiness.LoadString(0x6b);
    m_labels[3]->SetWindowText(sleepiness);
    m_driveIndex[3] = 7;

    CString boredom;
    boredom.LoadString(0x6c);
    m_labels[4]->SetWindowText(boredom);
    m_driveIndex[4] = 11;

    for (int i = 0; i < 5; i++) {
        WPARAM wParam = 0;
        if (&m_font != NULL)
            wParam = (WPARAM)m_font.m_hObject;
        ::SendMessage(m_labels[i]->m_hWnd, WM_SETFONT, wParam, 0);
    }

    return TRUE;
}

// One timer tick: read the numbers from the game and move the five pointers.
// 0x00403db0
void CStatePage::UpdateGauges()
{
    if (ReadDrives()) {
        for (int i = 0; i < 5; i++)
            m_gauges[i].SetValue(m_values[i]);
    }
}

// Runs the script in the game and parses the reply: sixteen decimal numbers each followed by "|"
// (CAOS PUTV writes "%d|"), then picks the five that the gauges show.
// 0x00403df0
BOOL CStatePage::ReadDrives()
{
    if (m_scriptLoaded != 0 && m_pSheet != NULL) {
        if (m_pSheet->RequestReply(m_macro) != 0 && m_pSheet->m_reply != NULL) {
            LPCSTR psz = (LPCSTR)m_pSheet->m_reply;
            for (int i = 0; i < 16; i++) {
                if (*psz == '\0') {
                    m_drives[i] = 0;
                    continue;
                }
                int length = 0;
                m_drives[i] = ParseNumber(psz, &length);
                psz += length;
                if (*psz != '\0')
                    psz++;
            }

            for (int i = 0; i < 5; i++) {
                int index = m_driveIndex[i];
                if (index >= 1 && index <= 16)
                    m_values[i] = m_drives[index - 1];
                else
                    m_values[i] = 0;
            }
            return TRUE;
        }
    }
    return FALSE;
}

// Fills the two pointer tables: gauges' frames are statics 5..9, labels are statics 0..4.
// 0x00403e90
BOOL CStatePage::InitControls()
{
    for (int i = 0; i < 5; i++)
        m_gaugeFrames[i] = &m_statics[5 + i];
    for (int i = 0; i < 5; i++)
        m_labels[i] = &m_statics[i];
    return TRUE;
}

// Builds and loads the polling script
//   "inst,dde: putv driv 0,dde: putv driv 1, ... ,dde: putv driv 15,endm"
// FIXED (R-HLT-07): query DRIV 0..15 (the creature's actual drives, matching InitLabels' 1-based
// indices 1=Pain->0, 3=Hunger->2, 6=Tiredness->5, 7=Sleepiness->6, 11=Boredom->10) instead of CHEM 1..16.
// 0x00403f10
BOOL CStatePage::LoadDriveScript()
{
    if (m_macro == 0) {
        m_scriptLoaded = FALSE;
        return FALSE;
    }

    char script[0x1000];
    size_t pos = 0;
    int n = _snprintf(script, sizeof(script), "inst,");
    if (n < 0 || n >= (int)sizeof(script)) {
        m_scriptLoaded = FALSE;
        return FALSE;
    }
    pos = (size_t)n;

    for (int i = 0; i < 16; i++) {
        n = _snprintf(script + pos, sizeof(script) - pos, "dde: putv driv %d,", i);
        if (n < 0 || (size_t)n >= sizeof(script) - pos) {
            m_scriptLoaded = FALSE;
            return FALSE;
        }
        pos += (size_t)n;
    }

    n = _snprintf(script + pos, sizeof(script) - pos, "endm");
    if (n < 0 || (size_t)n >= sizeof(script) - pos) {
        m_scriptLoaded = FALSE;
        return FALSE;
    }
    script[sizeof(script) - 1] = '\0';

    m_scriptLoaded = m_pSheet->LoadScript(m_macro, script);
    return m_scriptLoaded;
}

// Tab is being left: default behaviour.
// 0x00404020
BOOL CStatePage::OnKillActive()
{
    return CPropertyPage::OnKillActive();
}

// Tab is being shown: default behaviour.
// 0x00404030
BOOL CStatePage::OnSetActive()
{
    return CPropertyPage::OnSetActive();
}

// Empty function with five unused arguments. Dead code.
// 0x00404040
void CStatePage::Unused5(UINT a, UINT b, UINT c, UINT d, UINT e)
{
}

// WM_TIMER: the 1-second tick updates the gauges unless the page is paused.
// 0x00404050
void CStatePage::OnTimer(UINT nIDEvent)
{
    if (this == NULL)
        return;
    if (m_hWnd == NULL) {
        StopTimer();
        return;
    }
    if (m_timer != nIDEvent) {
        Default();
        return;
    }
    if (m_paused == 0) {
        UpdateGauges();
    }
}

// The dialog's Close button: closes the whole kit like the window's close box.
// 0x00404090
void CStatePage::OnCmdClose()
{
    m_pSheet->OnClose();
}
