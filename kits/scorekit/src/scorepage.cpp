// ---- Overview (plain English) ----
// The "score" tab of the Score Kit window. Creatures keeps five running counters (eggs hatched, eggs laid,
// creatures died, creatures alive, and a "population sum" that grows with the time creatures have lived;
// see game/src/score.h). This page asks the running game for them through OLE (a tiny CAOS script that
// prints the values back), then draws them: four little 4-digit boards, a total board (laid * 256 +
// population sum, the same figure the game's status bar shows), a game clock (hours and minutes) with a
// blinking indicator, and a 700-pixel wide bar graph with one row of up to 20 bars per counter.
// It refreshes every 50 seconds on its own timer, and at once when the game reports that the score
// changed (the game's CScore::Notify -> CToolOLE::Communicate -> CScoreSheet::OnEventData -> Refresh).
// All the pictures are CDIBStatic controls; the digits and bars are sprites (.spr files) drawn into them.
// ScoreKit.exe ("Score Kit.exe", Creatures 1 applet) property-sheet score page CScorePage (reconstruction; tick 12 scaffold: every hooked member
// starts as the placeholder body, the reference bodies are in refs/scorepage/ref.cpp). Class declaration: src/scorepage.h.
// IMPLEMENT_DYNCREATE(CScorePage, CPropertyPage) and its message map written out (MFC 4.0, _AFXDLL). Compiler-generated or inline MFC
// code, not reconstructed as source: 0x00407340 _GetBaseClass and 0x00407380 _GetBaseMessageMap (the static functions below),
// 0x00407350 / 0x00407360 the AFX_CLASSINIT initializer (static object 0x0040c73c), 0x00407960 the scalar deleting destructor, the EH
// funclets 0x00407335 (CreateObject), 0x004076eb..0x0040794b (constructor: every member in reverse order, ~CPropertyPage),
// 0x00407ac4..0x00407c60 (destructor: the same), 0x00408d47..0x00408d79 / 0x00409080..0x004090aa / 0x004091f8..0x00409222 (the locals of
// LoadPalette / LoadDigitSprites / LoadScoreSprite: ~CArchive, the inline CFileException's ~CString / ~CException, ~CFileException
// 0x00402f00, ~CFile, ~CRegistryHandler), 0x004093b0 the inline CScrollBar's scalar deleting destructor, the CRT helpers __ehvec_ctor
// 0x00409af0 / __ehvec_dtor 0x004099c0 (m_unused350) and __chkstk 0x00409b80 (UpdateScores' 0x107c bytes of locals). The base
// handlers are MFC 4.0 inlines: CWnd::OnCreate / OnDestroy / OnPaint / OnTimer = Default(); CWnd::GetClientRect = ::GetClientRect;
// CWnd::KillTimer / SetTimer / SendMessage / GetSafeHwnd and the CScrollBar members = the USER32 calls on m_hWnd (SB_CTL).
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "scorepage.h"
#include "propsheet.h"
#include "dib.h"

// RE_CLASS(CScorePage)
// RE_HOOK(CreateObject, 0x004072d0)
// RE_HOOK(GetRuntimeClass, 0x00407370)
// RE_HOOK(GetMessageMap, 0x00407390)
// RE_HOOK(CScorePage, 0x004073a0)
// RE_HOOK(~CScorePage, 0x00407980)
// RE_HOOK(DoDataExchange, 0x00407c70)
// RE_HOOK(OnCreate, 0x00407d80)
// RE_HOOK(OnDestroy, 0x00407e10)
// RE_HOOK(OnSetFont, 0x00407e80)
// RE_HOOK(OnTimer, 0x00407e90)
// RE_HOOK(OnInitDialog, 0x00407f10)
// RE_HOOK(StopTimer, 0x00407fe0)
// RE_HOOK(TogglePause, 0x00408010)
// RE_HOOK(OnPaint, 0x00408030)
// RE_HOOK(OnPaletteChanged, 0x00408040)
// RE_HOOK(OnQueryNewPalette, 0x00408050)
// RE_HOOK(Setup, 0x00408060)
// RE_HOOK(MapLabels, 0x004080c0)
// RE_HOOK(Refresh, 0x00408110)
// RE_HOOK(DrawBlink, 0x00408130)
// RE_HOOK(LoadSettings, 0x00408180)
// RE_HOOK(SaveSettings, 0x004081a0)
// RE_HOOK(CreatePictures, 0x004081c0)
// RE_HOOK(UpdateScores, 0x004084e0)
// RE_HOOK(DrawTime, 0x00408980)
// RE_HOOK(GetCombinedScore, 0x00408a60)
// RE_HOOK(InitScrollBar, 0x00408a80)
// RE_HOOK(LoadPalette, 0x00408ae0)
// RE_HOOK(LoadSprites, 0x00408d90)
// RE_HOOK(LoadDigitSprites, 0x00408db0)
// RE_HOOK(LoadScoreSprite, 0x004090c0)
// RE_HOOK(RunScript, 0x00409230)
// RE_HOOK(OnKillActive, 0x00409280)
// RE_HOOK(OnSetActive, 0x00409290)
// RE_HOOK(OnHScroll, 0x004092a0)
// RE_HOOK(OnCmdClose, 0x004093a0)
// RE_HOOK(ParseNumber, 0x00404870)

// MFC run-time type info: the base class of CScorePage is CPropertyPage.
static CRuntimeClass* __stdcall CScorePage_GetBaseClass()  // 0x00407340
{
    return RUNTIME_CLASS(CPropertyPage);  // MFC40 data ordinal 1662 (inferred)
}

const CRuntimeClass CScorePage::classCScorePage = {
    "CScorePage", sizeof(CScorePage), 0xFFFF, &CScorePage::CreateObject, &CScorePage_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_CScorePage(RUNTIME_CLASS(CScorePage));  // 0x0040c73c

// MFC message routing: messages this page does not handle go to CPropertyPage's table.
static const AFX_MSGMAP* __stdcall CScorePage_GetBaseMessageMap()  // 0x00407380
{
    return &CPropertyPage::messageMap;  // MFC40 data ordinal 3745 (inferred)
}

// 0x0040aa68: ON_WM_CREATE, ON_WM_TIMER, ON_WM_DESTROY, ON_WM_PAINT, ON_WM_PALETTECHANGED, ON_WM_QUERYNEWPALETTE, ON_WM_HSCROLL,
// ON_COMMAND(0x469, OnCmdClose)
// The page's message table: which window message calls which member below.
static const AFX_MSGMAP_ENTRY CScorePage_messageEntries[] = {
    {WM_CREATE, 0, 0, 0, AfxSig_is, (AFX_PMSG)(int (CCmdTarget::*)(LPCREATESTRUCT))&CScorePage::OnCreate},
    {WM_TIMER, 0, 0, 0, AfxSig_vw, (AFX_PMSG)(void (CCmdTarget::*)(UINT))&CScorePage::OnTimer},
    {WM_DESTROY, 0, 0, 0, AfxSig_vv, (AFX_PMSG)(void (CCmdTarget::*)())&CScorePage::OnDestroy},
    {WM_PAINT, 0, 0, 0, AfxSig_vv, (AFX_PMSG)(void (CCmdTarget::*)())&CScorePage::OnPaint},
    {WM_PALETTECHANGED, 0, 0, 0, AfxSig_vW, (AFX_PMSG)(void (CCmdTarget::*)(CWnd*))&CScorePage::OnPaletteChanged},
    {WM_QUERYNEWPALETTE, 0, 0, 0, AfxSig_bv, (AFX_PMSG)(BOOL (CCmdTarget::*)())&CScorePage::OnQueryNewPalette},
    {WM_HSCROLL, 0, 0, 0, AfxSig_vwwW, (AFX_PMSG)(void (CCmdTarget::*)(UINT, UINT, CScrollBar*))&CScorePage::OnHScroll},
    {WM_COMMAND, CN_COMMAND, 0x469, 0x469, AfxSig_vv, (AFX_PMSG)(void (CCmdTarget::*)())&CScorePage::OnCmdClose},
    {0, 0, 0, 0, AfxSig_end, (AFX_PMSG)0}};
const AFX_MSGMAP CScorePage::messageMap = {&CScorePage_GetBaseMessageMap, CScorePage_messageEntries};

// MFC factory: makes a new, empty score page (DECLARE_DYNCREATE).
// 0x004072d0
CObject* __stdcall CScorePage::CreateObject()
{
    return new CScorePage;
}

// Returns the class descriptor above.
// 0x00407370
CRuntimeClass* CScorePage::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CScorePage::classCScorePage;
}

// Returns the message table above.
// 0x00407390
const AFX_MSGMAP* CScorePage::GetMessageMap() const
{
    return &CScorePage::messageMap;
}

// Constructor: builds the page from dialog template 0x8a and clears the few members the later code
// tests before use. Many other members (m_scores[0..3], m_timer, m_digitBits, m_blinkBits, m_hours,
// m_minutes) are left uninitialised here; see the REVIEW notes in OnDestroy and UpdateScores.
// 0x004073a0
CScorePage::CScorePage() : CPropertyPage(CScorePage::IDD)
{
    // IDD == 0x8a; base is CPropertyPage(0x8a, 0) (nIDCaption defaults to 0).
    // Implicit member construction, in declaration order (unwind states 0..0x28):
    //   m_title +0x90, m_graph +0x94, m_score0 +0xf8, m_total +0x15c,
    //   m_clock +0x1c0, m_score1 +0x224, m_score2 +0x288, m_score3 +0x2ec,
    //   m_unused350[4] +0x350 (0x64 each, ends 0x4e0),
    //   m_bars +0x4e0, m_blinkSprite +0x508, m_unused530 +0x530, m_digits +0x590,
    //   m_font +0x5dc (CWeightFont, ends 0x5f8),
    //   13 x CStatic +0x628..+0x928, m_scroll (CScrollBar) +0x968.
    m_pSheet = NULL;        // +0x8c
    for (int i = 0; i < 5; i++)
        m_scores[i] = 0;
    for (int i = 0; i < 4; i++) {
        m_old[i] = 0;
        m_rowY[i] = 0;
    }
    m_ticks = 0;
    m_spriteSize = 0;
    m_digitBits = NULL;
    m_blinkBits = NULL;
    for (int i = 0; i < 6; i++)
        m_labels[i] = NULL;
    m_macro = 0;            // +0x5f8
    m_scriptLoaded = FALSE; // +0x5fc
    m_blink = FALSE;
    m_paused = FALSE;
    m_running = FALSE;
    m_pFont = NULL;         // +0x60c
    m_timerId = 1;          // +0x610
    m_timer = 0;
    m_graphWidth = 0;
    m_hours = 0;
    m_minutes = 0;
    m_timerOn = FALSE;
}

// Destructor: nothing to do by hand; the members' own destructors run afterwards.
// 0x00407980
CScorePage::~CScorePage()
{
}

// Connects the dialog's controls to the member objects (MFC "DDX"): six frames that will hold the
// pictures, six text labels, the graph frame and the graph's scroll bar.
// 0x00407c70
void CScorePage::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX, 0x468, m_score2Frame);
    DDX_Control(pDX, 0x467, m_score1Frame);
    DDX_Control(pDX, 0x466, m_score0Frame);
    DDX_Control(pDX, 0x46a, m_score3Frame);
    DDX_Control(pDX, 0x464, m_clockFrame);
    DDX_Control(pDX, 0x463, m_totalFrame);
    DDX_Control(pDX, 0x455, m_label455);
    DDX_Control(pDX, 0x454, m_label454);
    DDX_Control(pDX, 0x452, m_label452);
    DDX_Control(pDX, 0x453, m_label453);
    DDX_Control(pDX, 0x459, m_label459);
    DDX_Control(pDX, 0x474, m_graphFrame);
    DDX_Control(pDX, 0x461, m_label461);
    DDX_Control(pDX, 0x45a, m_scroll);
}

// WM_CREATE: refuses to open unless Setup gave the page its sheet, then asks the sheet for a fresh
// "macro holder" in the game (mode 1 = run the script at once and send its output back; see
// CSfcOLE::CreateMacro in game/src/sfcole.cpp), sets the sheet's font and builds a 16-pixel bold font.
// 0x00407d80
int CScorePage::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (m_pSheet == NULL)
        return -1;

    if (CPropertyPage::OnCreate(lpCreateStruct) == -1)
        return -1;

    m_macro = m_pSheet->InitMacro(1, m_macro);
    if (m_macro == 0)
        return -1;

    if (m_pFont != NULL)
        SendMessage(WM_SETFONT, (WPARAM)m_pFont->m_hObject, TRUE);

    // REVIEW-QUIRK R-SCO-01: m_font (16 pixels, weight index 4 = FW_BOLD) is created here but never selected
    // into any DC or given to any control; the page's text uses the sheet's font. The font is dead weight.
    m_font.Create(16, 4, 0, VARIABLE_PITCH, FF_SWISS, NULL);
    return 0;
}

// WM_DESTROY: stops the one-second timer, frees the two pixel blocks the digit and clock sprites were
// loaded into, and clears the tab title.
// 0x00407e10
void CScorePage::OnDestroy()
{
    if (m_timer != 0 && m_hWnd != NULL) {
        ::KillTimer(m_hWnd, m_timer);
        m_timer = 0;
        m_timerOn = FALSE;
    }

    if (m_blinkBits != NULL)
    {
        ::operator delete(m_blinkBits);
        m_blinkBits = NULL;
    }

    if (m_digitBits != NULL)
    {
        ::operator delete(m_digitBits);
        m_digitBits = NULL;
    }

    SaveSettings();
    m_title.Empty();
    Default();
}

// WM_SETFONT / CDialog::OnSetFont: always forces the sheet's font (m_pFont), whatever font is offered.
// 0x00407e80
void CScorePage::OnSetFont(CFont* pFont)
{
    // pFont is intentionally unused (as in the binary): the argument forwarded
    // to the base handler is the member at this+0x60c (m_pFont), not the parameter.
    // CPropertyPage::OnSetFont is CDialog::OnSetFont (Ordinal_4450, 0x004097cc).
    CPropertyPage::OnSetFont(m_pFont);
}

// WM_TIMER, once a second: unless paused, every 50th tick re-reads and redraws the scores and scrolls the
// graph back to the start; every tick flips the clock's blinking indicator. If the window is already
// gone the timer is simply stopped.
// 0x00407e90
void CScorePage::OnTimer(UINT nIDEvent)
{
    if (GetSafeHwnd() == NULL) {
        StopTimer();
        return;
    }
    if (!m_paused && m_timer != 0 && nIDEvent == m_timer) {
        // m_ticks counts 0..50: the first update comes 51 seconds after the page opened (Refresh in OnInitDialog
        // already drew the first values), then one every 50 seconds.
        if (m_ticks == 50) {
            UpdateScores();
            // Only the scroll bar's thumb is moved back to 0; UpdateScores has just redrawn the graph from x = 0.
            m_scroll.SetScrollPos(0, TRUE);
            m_ticks = 0;
        }
        m_ticks++;
        m_blink = !m_blink;
        DrawBlink();
    }
    Default();
}

// WM_INITDIALOG: starts paused if the sheet is paused, clears the counters it keeps, creates the seven
// pictures, loads the sprites, sets up the scroll bar, starts the one-second timer and draws the first
// values (Refresh). If a picture or a sprite file cannot be loaded the page stays blank and no timer runs.
// 0x00407f10
BOOL CScorePage::OnInitDialog()
{
    CPropertyPage::OnInitDialog();

    m_paused = (m_pSheet != NULL) ? m_pSheet->IsPaused() : FALSE;
    m_old[0] = 0;
    m_old[1] = 0;
    m_old[2] = 0;
    m_old[3] = 0;
    m_scores[0] = 0;
    m_scores[1] = 0;
    m_scores[2] = 0;
    m_scores[3] = 0;
    m_scores[4] = 0;
    // Y positions of the four graph rows. Never read: UpdateScores uses its own 10, 60, 110, 160.
    m_rowY[0] = 20;
    m_rowY[1] = 69;
    m_rowY[2] = 128;
    m_rowY[3] = 186;
    m_ticks = 0;

    LoadSettings();

    if (!CreatePictures())
        return TRUE;

    if (!LoadSprites())
        return TRUE;

    InitScrollBar();

    m_timer = SetTimer(m_timerId, 1000, NULL);
    m_timerOn = (m_timer != 0);

    Refresh();
    return TRUE;
}

// Stops the one-second timer (the sheet calls this when it shuts down).
// 0x00407fe0
void CScorePage::StopTimer()
{
    if (m_timerOn) {
        if (m_timer != 0 && m_hWnd != NULL) {
            KillTimer(m_timer);
        }
        m_timer = 0;
        m_timerOn = FALSE;
    }
}

// Flips the page between paused and running (the sheet calls this whenever its pause state changes:
// game pause event, auto-pause on activation, minimizing). While paused OnTimer does nothing.
// 0x00408010
void CScorePage::TogglePause()
{
    m_paused = !m_paused;
    m_running = !m_paused;
}

// WM_PAINT: default painting only; the CDIBStatic pictures paint themselves.
// 0x00408030
void CScorePage::OnPaint()
{
    CPropertyPage::OnPaint();
}

// WM_PALETTECHANGED: another window changed the system palette, so re-realise ours (unless we did it).
// 0x00408040
void CScorePage::OnPaletteChanged(CWnd* pFocusWnd)
{
    if (pFocusWnd != this)
        OnQueryNewPalette();
}

// WM_QUERYNEWPALETTE: the page is becoming active; realise the graph's palette (all the pictures share
// the game's colours, so one palette is enough).
// 0x00408050
BOOL CScorePage::OnQueryNewPalette()
{
    return m_graph.OnQueryNewPalette();
}

// Called by the sheet before it adds this page: remembers the sheet, the tab title and the font, and
// sets the property-page flags so the tab shows the title and no icon.
// 0x00408060
BOOL CScorePage::Setup(CPropSheet* sheet, LPCSTR title, CFont* font)
{
    m_pSheet = sheet;
    m_title = title;
    m_psp.pszTitle = m_title;
    m_psp.dwFlags |= PSP_USETITLE;
    m_psp.hIcon = NULL;
    m_psp.dwFlags |= PSP_USEHICON;
    m_pFont = font;
    m_timerOn = FALSE;
    return TRUE;
}

// Fills m_labels[] with pointers to six of the static text controls. Nothing ever reads the array.
// 0x004080c0
void CScorePage::MapLabels()
{
    m_labels[0] = &m_label452;  // this+0x828
    m_labels[1] = &m_label453;  // this+0x868
    m_labels[2] = &m_label454;  // this+0x7e8
    m_labels[3] = &m_label455;  // this+0x7a8
    m_labels[4] = &m_label459;  // this+0x8a8
    m_labels[5] = &m_label461;  // this+0x928
}

// Immediate redraw: turns the clock indicator on and re-reads and redraws all the scores. Called once at
// start-up and whenever the game reports that the score changed.
// 0x00408110
BOOL CScorePage::Refresh()
{
    m_blink = TRUE;
    DrawBlink();
    UpdateScores();
    return TRUE;
}

// Draws the clock's blinking indicator (frame 0 or 1 of Time.spr) at x = 50 on the clock board, then
// copies the board to the screen.
// 0x00408130
void CScorePage::DrawBlink()
{
    if (m_clock.m_pDIB == NULL)
        return;
    POINT pos;
    pos.x = 50;
    pos.y = 0;
    m_blinkSprite.Draw(m_clock.m_pDIB, TRUE, &pos, NULL, m_blink ? 1 : 0);
    m_clock.Draw(NULL, 0, 0);
}

// Leftover from a settings loader: it only tests that the sheet exists and reads nothing.
// 0x00408180
BOOL CScorePage::LoadSettings()
{
    return m_pSheet != NULL;
}

// Leftover from a settings saver: the same test, nothing is written.
// 0x004081a0
BOOL CScorePage::SaveSettings()
{
    return m_pSheet != NULL;
}

// Builds the seven pictures. The graph is a blank DIB 700 pixels wide (as tall as its frame) in the game's
// 256 colours from palette.dta, filled with colour 0xd6 (the graph's background, the same index Score.spr
// uses around its bars). The four score boards show Scorebgd.bmp and the total and clock boards
// Brdscore.bmp. Each picture is a child window inside its frame control.
// 0x004081c0
BOOL CScorePage::CreatePictures()
{
    // 0x400 bytes = 256 RGBQUAD entries (4 bytes each).
    RGBQUAD* pColors = (RGBQUAD*)new BYTE[0x400];
    if (pColors == NULL)
        return FALSE;

    BOOL ok = FALSE;
    do {
        if (!LoadPalette(pColors))
            break;

        RECT rect;
        ::GetClientRect(m_graphFrame.m_hWnd, &rect);
        ::SetRect(&rect, 0, 0, 700, rect.bottom - rect.top);
        // The graph is the only picture made from a colour table instead of a file (NULL file name).
        // Style 1 centres the image in the control.
        if (!m_graph.Create(&m_graphFrame, rect, NULL, 0x474, 1, pColors))
            break;
        if (m_graph.m_pDIB == NULL)
            break;

        // 0xd6 = palette index 214, the graph's background colour.
        m_graph.m_pDIB->Fill(0xd6);

        ::GetClientRect(m_score0Frame.m_hWnd, &rect);
        ::SetRect(&rect, 0, 0, rect.right - rect.left, rect.bottom - rect.top);
        if (!m_score0.Create(&m_score0Frame, rect, "Scorebgd.bmp", 0x474, 1, NULL))
            break;

        ::GetClientRect(m_score1Frame.m_hWnd, &rect);
        ::SetRect(&rect, 0, 0, rect.right - rect.left, rect.bottom - rect.top);
        if (!m_score1.Create(&m_score1Frame, rect, "Scorebgd.bmp", 0x474, 1, NULL))
            break;

        ::GetClientRect(m_score2Frame.m_hWnd, &rect);
        ::SetRect(&rect, 0, 0, rect.right - rect.left, rect.bottom - rect.top);
        if (!m_score2.Create(&m_score2Frame, rect, "Scorebgd.bmp", 0x474, 1, NULL))
            break;

        ::GetClientRect(m_score3Frame.m_hWnd, &rect);
        ::SetRect(&rect, 0, 0, rect.right - rect.left, rect.bottom - rect.top);
        if (!m_score3.Create(&m_score3Frame, rect, "Scorebgd.bmp", 0x474, 1, NULL))
            break;

        ::GetClientRect(m_totalFrame.m_hWnd, &rect);
        ::SetRect(&rect, 0, 0, rect.right - rect.left, rect.bottom - rect.top);
        if (!m_total.Create(&m_totalFrame, rect, "Brdscore.bmp", 0x474, 1, NULL))
            break;

        ::GetClientRect(m_clockFrame.m_hWnd, &rect);
        ::SetRect(&rect, 0, 0, rect.right - rect.left, rect.bottom - rect.top);
        if (!m_clock.Create(&m_clockFrame, rect, "Brdscore.bmp", 0x474, 1, NULL))
            break;

        ok = TRUE;
    } while (0);

    ::operator delete(pColors);
    return ok;
}

// Asks the game for the five score counters and the game clock, then redraws every board and the graph.
// The script sent is
//   "inst,dde: putv scor 0,dde: putv scor 1,dde: putv scor 2,dde: putv scor 3,dde: putv scor 4,endm"
// INST makes the game run it in one go; each DDE: PUTV writes a value followed by '|' into the reply,
// and SCOR n is the game's score counter n (CScore::Get). The reply looks like "3|7|1|2|415|":
// hatched | laid | died | alive | population sum. Two more scripts fetch HOUR and MINS (total game hours
// since the world began: 36000 ticks each; minutes 0..59: 600 ticks each).
// 0x004084e0
BOOL CScorePage::UpdateScores()
{
    if (m_pSheet == NULL || m_graph.m_pDIB == NULL || m_score0.m_pDIB == NULL ||
        m_score1.m_pDIB == NULL || m_score2.m_pDIB == NULL || m_score3.m_pDIB == NULL ||
        m_total.m_pDIB == NULL) {
        return FALSE;
    }

    char script[0x1000];
    int written = _snprintf(script, sizeof(script),
                            "inst,dde: putv scor 0,dde: putv scor 1,dde: putv scor 2,dde: putv scor 3,dde: putv scor 4,endm");
    if (written < 0 || written >= (int)sizeof(script)) {
        script[sizeof(script) - 1] = '\0';
        return FALSE;
    }

    int length = 0;
    if (RunScript(script) && m_pSheet->RequestReply(m_macro) && m_pSheet->m_reply != NULL) {
        LPCSTR reply = (LPCSTR)m_pSheet->m_reply;
        for (int i = 0; i < 5 && *reply != '\0'; i++) {
            m_scores[i] = ParseNumber(reply, &length);
            reply += length;
            if (*reply == '|')
                reply++;
        }
    }

    // The bars are only ever added to, never erased, so the graph is wiped only when the "alive" count went
    // down (the only counter that can shrink); the other rows then get redrawn below.
    if (m_scores[3] < m_old[3])
        m_graph.m_pDIB->Fill(0xd6);

    CDIBStatic* boards[4] = {&m_score0, &m_score1, &m_score2, &m_score3};
    for (int i = 0; i < 4; i++) {
        POINT pos = {30, 0};
        int value = (m_scores[i] < 0) ? 0 : m_scores[i];
        for (int d = 0; d < 4; d++) {
            m_digits.Draw(boards[i]->m_pDIB, TRUE, &pos, NULL, value % 10);
            value /= 10;
            pos.x -= 10;
        }
    }

    // Copy the four boards to the screen; then 8 digits of the combined score on the total board.
    m_score2.Draw(NULL, 0, 0);
    m_score1.Draw(NULL, 0, 0);
    m_score3.Draw(NULL, 0, 0);
    m_score0.Draw(NULL, 0, 0);

    POINT totalPos = {72, 0};
    int totalValue = GetCombinedScore();
    for (int d = 0; d < 8; d++) {
        m_digits.Draw(m_total.m_pDIB, TRUE, &totalPos, NULL, totalValue % 10);
        totalValue /= 10;
        totalPos.x -= 10;
    }

    // The bar graph: row i (y = 10, 60, 110, 160) gets one bar of Score.spr frame i per unit of counter i, 30
    // pixels apart starting at x = 10, at most 20 bars (x up to 580).
    MapLabels();
    POINT barPos = {10, 10};
    for (int i = 0; i < 4; i++) {
        barPos.x = 10;
        int bars = m_scores[i];
        if (bars > 20)
            bars = 20;
        for (int k = 0; k < bars; k++) {
            m_bars.Draw(m_graph.m_pDIB, TRUE, &barPos, NULL, i);
            barPos.x += 30;
        }
        barPos.y += 50;
    }

    // HOUR: the game's total hours (g_tickCount / 36000); MINS: minutes within the hour.
    BOOL ok = TRUE;
    if (RunScript("dde: putv hour,endm")) {
        if (m_pSheet->RequestReply(m_macro) && m_pSheet->m_reply != NULL) {
            m_hours = ParseNumber((LPCSTR)m_pSheet->m_reply, &length);
        } else {
            ok = FALSE;
        }
    }

    if (RunScript("dde: putv mins,endm")) {
        if (m_pSheet->RequestReply(m_macro) && m_pSheet->m_reply != NULL) {
            m_minutes = ParseNumber((LPCSTR)m_pSheet->m_reply, &length);
        } else {
            ok = FALSE;
        }
    }

    m_graph.Draw(NULL, 0, 0);
    m_total.Draw(NULL, 0, 0);
    DrawTime();
    m_old[3] = m_scores[3];
    return ok;
}

// Draws the game clock on the clock board: five hour digits right to left from x = 38, then the two
// minute digits at x = 60 (tens) and 70 (units); then copies the board to the screen.
// 0x00408980
void CScorePage::DrawTime()
{
    if (m_clock.m_pDIB == NULL)
        return;

    POINT hourPos = {38, 0};
    POINT minutePos = {70, 0};
    POINT tenPos = {60, 0};
    int minutes = (m_minutes < 0) ? 0 : m_minutes;
    int hours = (m_hours < 0) ? 0 : m_hours;

    if (minutes > 99)
        minutes = minutes % 60;

    for (int i = 5; i != 0; i--) {
        m_digits.Draw(m_clock.m_pDIB, TRUE, &hourPos, NULL, hours % 10);
        hours = hours / 10;
        hourPos.x = hourPos.x - 10;
    }
    m_digits.Draw(m_clock.m_pDIB, TRUE, &minutePos, NULL, minutes % 10);
    m_digits.Draw(m_clock.m_pDIB, TRUE, &tenPos, NULL, minutes / 10);
    m_clock.Draw(NULL, 0, 0);
}

// The "total" score: eggs laid * 256 + population sum, capped at 99999. This is the same formula as the
// score in the game's status bar (see game/src/score.h).
// 0x00408a60
int CScorePage::GetCombinedScore()
{
    int laid = m_scores[1];
    int pop = m_scores[4];
    if (laid >= 391 && pop >= 0)
        return 99999;
    if (laid < 0)
        laid = 0;
    if (pop < 0)
        pop = 0;
    if (laid > 391 || pop > 99999)
        return 99999;
    int score = laid * 256 + pop;
    if (score > 99999)
        score = 99999;
    return score;
}

// Sets the graph's scroll bar range to 0..max(0, graph width - visible width) and moves the thumb to the left end.
// 0x00408a80
void CScorePage::InitScrollBar()
{
    CDIB* pDIB = m_graph.m_pDIB;
    if (pDIB == NULL || pDIB->m_pBMI == NULL)
        return;

    RECT rect;
    m_graphFrame.GetClientRect(&rect);
    int visibleWidth = rect.right - rect.left;
    m_graphWidth = pDIB->m_pBMI->bmiHeader.biWidth;
    int maxScroll = m_graphWidth - visibleWidth;
    if (maxScroll < 0)
        maxScroll = 0;
    m_scroll.SetScrollRange(0, maxScroll, TRUE);
    m_scroll.SetScrollPos(0, TRUE);
}

// Reads the game's palette file "<Palette Directory>palette.dta" (directory from the Creatures 1 registry
// key) into 256 RGBQUAD colours. The file holds 256 red/green/blue triples of 6-bit VGA values (0..63);
// shifting left by 2 turns them into 0..252.
// 0x00408ae0
BOOL CScorePage::LoadPalette(RGBQUAD* pColors)
{
    if (pColors == NULL)
        return FALSE;

    CRegistryHandler registry;
    if (!registry.Open("Gameware Development", "Creatures 1", "1.0"))
        return FALSE;

    char dir[MAX_PATH] = "";
    registry.GetString(TRUE, "Palette Directory", dir, sizeof(dir), "");

    char path[MAX_PATH];
    int n = _snprintf(path, sizeof(path), "%spalette.dta", dir);
    if (n < 0 || n >= (int)sizeof(path)) {
        path[sizeof(path) - 1] = '\0';
        AfxMessageBox("Can not open data file.", MB_OK, 0);
        return FALSE;
    }

    CFile file;
    CFileException e;
    if (!file.Open(path, CFile::modeRead, &e)) {
        if (!e.ReportError(MB_OK, 0))
            AfxMessageBox("Can not open data file.", MB_OK, 0);
        return FALSE;
    }

    BYTE raw[256 * 3];
    if (file.Read(raw, sizeof(raw)) != sizeof(raw)) {
        file.Close();
        AfxMessageBox("Can not read data file.", MB_OK, 0);
        return FALSE;
    }
    file.Close();

    for (int i = 0; i < 256; i++) {
        pColors[i].rgbRed = raw[i * 3 + 0] << 2;
        pColors[i].rgbGreen = raw[i * 3 + 1] << 2;
        pColors[i].rgbBlue = raw[i * 3 + 2] << 2;
        pColors[i].rgbReserved = 0;
    }
    return TRUE;
}

// Loads the bar sprites, then the digit and clock sprites. Only the second result counts: a missing
// Score.spr is ignored (the graph rows then simply stay empty, since Draw checks the frame count).
// 0x00408d90
BOOL CScorePage::LoadSprites()
{
    LoadScoreSprite();
    return LoadDigitSprites();
}

// Loads AllNumbers.spr (11 frames: the digits 0..9 used here, plus one more) into m_digits and Time.spr
// (2 frames: the clock indicator off / on) into m_blinkSprite. Unlike Score.spr, these two files store
// their header (WORD frame count, DWORD pixel-block size) twice: this code reads the first copy itself to
// size the pixel block, and SerializeFrames then reads the second copy (checked against the game's files).
// 0x00408db0
BOOL CScorePage::LoadDigitSprites()
{
    CFile file;
    CFileException e;

    const char* name = "AllNumbers.spr";
    if (!file.Open(name, CFile::modeRead, &e)) {
        if (!e.ReportError(MB_OK, 0))
            AfxMessageBox("Can not create data file.", MB_OK, 0);
        return FALSE;
    }

    DWORD fileLen = file.GetLength();
    WORD count1 = 0, count2 = 0;
    DWORD size1 = 0, size2 = 0;
    if (fileLen < 12 ||
        file.Read(&count1, sizeof(count1)) != sizeof(count1) ||
        file.Read(&size1, sizeof(size1)) != sizeof(size1) ||
        file.Read(&count2, sizeof(count2)) != sizeof(count2) ||
        file.Read(&size2, sizeof(size2)) != sizeof(size2) ||
        size1 == 0 || size1 > fileLen || size2 > size1) {
        file.Close();
        AfxMessageBox("Can not read data file.", MB_OK, 0);
        return FALSE;
    }
    file.Seek(6, CFile::begin);

    m_spriteSize = size1;
    if (m_digitBits != NULL) {
        ::operator delete(m_digitBits);
        m_digitBits = NULL;
    }
    m_digitBits = new BYTE[m_spriteSize];
    if (m_digitBits == NULL) {
        file.Close();
        return FALSE;
    }

    {
        CArchive ar(&file, CArchive::load, 0x1000, NULL);
        m_digits.SerializeFrames(ar, m_digitBits);
        ar.Flush();
    }
    file.Close();

    const char* timeName = "Time.spr";
    if (!file.Open(timeName, CFile::modeRead, &e)) {
        if (!e.ReportError(MB_OK, 0))
            AfxMessageBox("Can not create data file.", MB_OK, 0);
        return FALSE;
    }

    fileLen = file.GetLength();
    if (fileLen < 12 ||
        file.Read(&count1, sizeof(count1)) != sizeof(count1) ||
        file.Read(&size1, sizeof(size1)) != sizeof(size1) ||
        file.Read(&count2, sizeof(count2)) != sizeof(count2) ||
        file.Read(&size2, sizeof(size2)) != sizeof(size2) ||
        size1 == 0 || size1 > fileLen || size2 > size1) {
        file.Close();
        AfxMessageBox("Can not read data file.", MB_OK, 0);
        return FALSE;
    }
    file.Seek(6, CFile::begin);

    m_spriteSize = size1;
    if (m_blinkBits != NULL) {
        ::operator delete(m_blinkBits);
        m_blinkBits = NULL;
    }
    m_blinkBits = new BYTE[m_spriteSize];
    if (m_blinkBits == NULL) {
        file.Close();
        return FALSE;
    }

    {
        CArchive ar(&file, CArchive::load, 0x1000, NULL);
        m_blinkSprite.SerializeFrames(ar, m_blinkBits);
        ar.Flush();
    }
    file.Close();
    return TRUE;
}

// Loads Score.spr (4 frames of 23 x 31 pixels: the bar of each graph row) into m_bars, which allocates
// its own pixel block (NULL block argument). This file has the header only once.
// 0x004090c0
BOOL CScorePage::LoadScoreSprite()
{
    CFile file;
    CFileException e;
    char name[] = "Score.spr";

    if (!file.Open(name, CFile::modeRead, &e)) {
        if (!e.ReportError(MB_OK, 0))
            AfxMessageBox("Can not create data file.", MB_OK, 0);
        return FALSE;
    }

    CArchive ar(&file, CArchive::load, 0x1000, NULL);
    m_bars.SerializeFrames(ar, NULL);
    ar.Flush();
    file.Close();
    return TRUE;
}

// Gives a CAOS script to this page's macro holder in the game (through the sheet's LoadScript). Fails
// if the page has no holder or no script. The result is also kept in m_scriptLoaded (never read).
// 0x00409230
BOOL CScorePage::RunScript(LPCSTR script)
{
    if (m_pSheet == NULL || m_macro == 0 || script == NULL) {
        m_scriptLoaded = FALSE;
        return FALSE;
    }
    m_scriptLoaded = m_pSheet->LoadScript(m_macro, script);
    return m_scriptLoaded;
}

// Leaving the tab: default behaviour.
// 0x00409280
BOOL CScorePage::OnKillActive()
{
    return CPropertyPage::OnKillActive();
}

// Entering the tab: default behaviour.
// 0x00409290
BOOL CScorePage::OnSetActive()
{
    return CPropertyPage::OnSetActive();
}

// WM_HSCROLL: scrolls the graph. Arrows and page clicks both move 10 pixels; dropping the thumb jumps to
// its position. The graph picture is then redrawn starting at that x offset.
// 0x004092a0
void CScorePage::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
    if (pScrollBar == NULL) {
        CPropertyPage::OnHScroll(nSBCode, nPos, pScrollBar);
        return;
    }

    RECT rect;
    m_graphFrame.GetClientRect(&rect);
    int pageStep = rect.right - rect.left;
    if (pageStep < 10)
        pageStep = 10;

    int pos = pScrollBar->GetScrollPos();
    int minPos = 0, maxPos = 0;
    pScrollBar->GetScrollRange(&minPos, &maxPos);

    switch (nSBCode) {
    case SB_LEFT:
        pos = minPos;
        break;
    case SB_RIGHT:
        pos = maxPos;
        break;
    case SB_LINELEFT:
        pos -= 10;
        break;
    case SB_LINERIGHT:
        pos += 10;
        break;
    case SB_PAGELEFT:
        pos -= pageStep;
        break;
    case SB_PAGERIGHT:
        pos += pageStep;
        break;
    case SB_THUMBPOSITION:
    case SB_THUMBTRACK:
        pos = (int)nPos;
        break;
    }

    if (pos < minPos)
        pos = minPos;
    if (pos > maxPos)
        pos = maxPos;

    pScrollBar->SetScrollPos(pos, TRUE);

    if (m_graph.m_pDIB != NULL)
        m_graph.Draw(&rect, pos, 0);

    CPropertyPage::OnHScroll(nSBCode, nPos, pScrollBar);
}

// Command 0x469 (a button on the page): closes the whole sheet, as the window's close box does.
// 0x004093a0
void CScorePage::OnCmdClose()
{
    if (m_pSheet != NULL)
        m_pSheet->OnClose();
}

// Reads the signed decimal integer at the start of s and returns it; *length gets the number of
// characters consumed, so the caller can step over the number and its separator.
// 0x00404870
int __cdecl CScorePage::ParseNumber(const char* s, int* length)
{
    if (s == NULL) {
        if (length != NULL)
            *length = 0;
        return 0;
    }
    int value = 0;
    int sign = 1;
    const char* p = s;
    if (*p == '-') {
        sign = -1;
        p++;
    }
    while (*p >= '0' && *p <= '9') {
        value = (*p - '0') + value * 10;
        p++;
    }
    if (length != NULL)
        *length = (int)(p - s);
    return value * sign;
}
