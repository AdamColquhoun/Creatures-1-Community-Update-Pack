// ---- Overview (plain English) ----
// The "Fitness page" tab. Everything is drawn into the bitmap of one picture control (m_picture) and
// then copied to the screen piece by piece:
//   - a heart trace: a pen moves right 4 pixels every 50 ms; most steps are flat, and once per "beat"
//     it draws a spike shape (up, down, half up, half down, back). The beat length comes from
//     chemical 62 and the spike height from chemical 59 (0 means no spikes and no animation at all).
//     Older parts of the trace fade out like the glow on an oscilloscope;
//   - a heart sprite that pulses, and an eye that blinks now and then;
//   - a thermometer whose level is "middle - f(chemical 4) + f(chemical 5)", updated once a second.
// The chemical numbers come from the game via the CAOS script loaded in OnInitDialog. The game source
// does not name chemicals, so what 62, 59, 4 and 5 stand for is not stated in it (see R-HLT-08 for a
// guess about 4 and 5).
//
// HealthKit.exe (Creatures 1 applet "Health Kit") "Fitness page"
// CFitnessPage (reconstruction; queues 26 / 27 / 28 = CFitnessPage A / B / C, queue groups 26-28 prep 2026-12-13), written from
// HealthKit.exe's own bytes (archive/match/verify_ported_g26_28.py -> archive/logs/verify-ported-g26-28.log). Masked byte-identical to
// sibling code (only call targets / relocated dwords differ): CreateObject / GetRuntimeClass / GetMessageMap (Owner's Kit's CPhotoPage
// head, CreateObject's size immediate aside), OnPaletteChanged (CPhotoPage's), OnQueryNewPalette (Score Kit's CScorePage's),
// LoadSettings / SaveSettings (Breeder's Kit's CPregnancyPage's), LoadPalette / InitPage / Unused5 (Health Kit's CStatePage's),
// OnKillActive / OnSetActive (CPhotoPage's), OnCmdClose (Owner's Kit's CCertificatePage's): 13 members. The same shape modulo
// displacements / call targets: ~CFitnessPage (Funeral Kit's ~CFuneralSheet text), DoDataExchange, OnCreate (CPregnancyPage's), OnSetFont
// (Funeral Kit's CGravePage's), TogglePause / Setup (CStatePage's), OnPaint (Observation Kit's COptionsPage::OnDestroy shape),
// SaveBackground (CScannerPage's), ClearTraceArea (CPhotoPage::InitPictures), Tick, LoadSprites / LoadHeartScript (Score Kit's
// CScorePage::LoadSprites / RunScript), LoadTherm, RedrawRect: 14. Adapted: the constructor, StopTimer (two timers), InitTrace,
// LoadHeartSprites (Score Kit's LoadDigitSprites: "Hearts.spr" / "Blink.spr"), ReadReply (CStatePage::ReadDrives' ParseNumber loop).
// NEW (read end to end): OnDestroy, OnInitDialog, InitPalette, InitThermRect, RestoreBackground, RedrawTrace, ResetBeat,
// UpdateThermometer, DrawBeat, CheckTraceWrap, TraceFlat, TraceDown, TraceUp, PlotPoint, PlotDown, PlotUp, FadeTrace, OnTimer.
// UNREFERENCED in HealthKit.exe: InitPage, Unused5.
// Class declaration (members, constructor / destructor layout): src/fitnesspage.h.
// IMPLEMENT_DYNCREATE(CFitnessPage, CPropertyPage) and its message map written out (MFC 4.0, _AFXDLL). Compiler-generated or inline MFC
// code, not reconstructed as source: 0x0040c140 _GetBaseClass and 0x0040c180 _GetBaseMessageMap (the static functions below), 0x0040c150
// / 0x0040c160 the AFX_CLASSINIT initializer (static object 0x00416988), 0x0040c310 the scalar deleting destructor, the EH funclets
// (CreateObject 0x0040c135; constructor 0x0040c280..0x0040c2fa; destructor 0x0040c3b7..0x0040c423; LoadPalette 0x0040cc17..0x0040cc49;
// LoadHeartSprites 0x0040d280..0x0040d2aa). DrawBeat's switch table 0x0040d514 is data.
// The base handlers are MFC 4.0 inlines: CWnd::OnCreate / OnDestroy / OnPaint / OnTimer = Default(); CWnd::SetFont = SendMessage(
// WM_SETFONT, GetSafeHandle(), bRedraw); CWnd::GetClientRect / SetTimer / KillTimer = the USER32 calls on m_hWnd; CWnd::GetSafeHwnd =
// this ? m_hWnd : NULL; CArchive's >> of WORD / DWORD expanded inline (FillBuffer when the buffer is short).
// ORIGINAL QUIRKs: OnSetFont ignores its argument (m_pFont); OnCreate overwrites m_macro with InitMacro's result (0 fails the creation);
// OnInitDialog returns TRUE without the timers when the picture's Create, InitThermRect or InitPalette fails, and ignores LoadSprites' /
// SaveBackground's / LoadSettings' / LoadHeartScript's results (a failed LoadSprites only skips the thermometer's first drawing);
// InitPalette frees the palette LoadPalette filled (and counts its -1 as success); LoadSettings / SaveSettings test
// &m_pSheet->m_registry; DrawBeat drops two rand() results; FadeTrace's first redraw rectangle when the faded columns wrap ends at the DIB's row width;
// RedrawRect's second argument is unused; m_thermPos2, m_thermLeft, m_interval and m_running are written, never read;
// LoadHeartSprites names the error "Can not create data file." for a read (as Score Kit's).
// ORIGINAL BUGs: ReadReply trusts the reply (no range check: the numbers index the 256-entry tables directly); LoadHeartSprites' failed
// allocation leaves m_bitsSize set; the trace members do not check the pen against the picture (m_traceRight / m_traceY come from
// InitPalette / InitTrace).
// Uninitialised reads: the constructor leaves the timers, m_timerRunning (until Setup), m_paused, the trace / thermometer fields and the
// tables unset; the suite gives each an explicit value.
#include <windows.h>
#include <string.h>
#include "fitnesspage.h"
#include "healthsheet.h"
#include "registryhandler.h"
#include "strhelpers.h"
#include "dib.h"

// RE_CLASS(CFitnessPage)
// RE_HOOK(CreateObject, 0x0040c0d0)
// RE_HOOK(GetRuntimeClass, 0x0040c170)
// RE_HOOK(GetMessageMap, 0x0040c190)
// RE_HOOK(CFitnessPage, 0x0040c1a0)
// RE_HOOK(~CFitnessPage, 0x0040c330)
// RE_HOOK(DoDataExchange, 0x0040c430)
// RE_HOOK(OnCreate, 0x0040c450)
// RE_HOOK(OnDestroy, 0x0040c4d0)
// RE_HOOK(OnSetFont, 0x0040c580)
// RE_HOOK(OnInitDialog, 0x0040c590)
// RE_HOOK(StopTimer, 0x0040c7d0)
// RE_HOOK(TogglePause, 0x0040c810)
// RE_HOOK(InitTrace, 0x0040c830)
// RE_HOOK(OnPaint, 0x0040c870)
// RE_HOOK(OnPaletteChanged, 0x0040c890)
// RE_HOOK(OnQueryNewPalette, 0x0040c8a0)
// RE_HOOK(Setup, 0x0040c8b0)
// RE_HOOK(LoadSettings, 0x0040c910)
// RE_HOOK(SaveSettings, 0x0040c930)
// RE_HOOK(InitPalette, 0x0040c950)
// RE_HOOK(LoadPalette, 0x0040c9b0)
// RE_HOOK(InitThermRect, 0x0040cc60)
// RE_HOOK(SaveBackground, 0x0040ccc0)
// RE_HOOK(RestoreBackground, 0x0040cd20)
// RE_HOOK(ClearTraceArea, 0x0040cdc0)
// RE_HOOK(RedrawTrace, 0x0040cdd0)
// RE_HOOK(ResetBeat, 0x0040ce20)
// RE_HOOK(Tick, 0x0040ce40)
// RE_HOOK(UpdateThermometer, 0x0040ce50)
// RE_HOOK(LoadSprites, 0x0040cf60)
// RE_HOOK(LoadTherm, 0x0040cf80)
// RE_HOOK(InitPage, 0x0040cfa0)
// RE_HOOK(LoadHeartSprites, 0x0040cfb0)
// RE_HOOK(DrawBeat, 0x0040d2c0)
// RE_HOOK(CheckTraceWrap, 0x0040d530)
// RE_HOOK(TraceFlat, 0x0040d560)
// RE_HOOK(TraceDown, 0x0040d5d0)
// RE_HOOK(TraceUp, 0x0040d680)
// RE_HOOK(PlotPoint, 0x0040d730)
// RE_HOOK(PlotDown, 0x0040d760)
// RE_HOOK(PlotUp, 0x0040d780)
// RE_HOOK(FadeTrace, 0x0040d7a0)
// RE_HOOK(RedrawRect, 0x0040d990)
// RE_HOOK(ReadReply, 0x0040d9b0)
// RE_HOOK(LoadHeartScript, 0x0040da90)
// RE_HOOK(OnKillActive, 0x0040dae0)
// RE_HOOK(OnSetActive, 0x0040daf0)
// RE_HOOK(Unused5, 0x0040db00)
// RE_HOOK(OnTimer, 0x0040db10)
// RE_HOOK(OnCmdClose, 0x0040dcd0)

// MFC plumbing (IMPLEMENT_DYNCREATE / BEGIN_MESSAGE_MAP written out): type record and message table.
static CRuntimeClass* __stdcall CFitnessPage_GetBaseClass()  // 0x0040c140
{
    return RUNTIME_CLASS(CPropertyPage);  // MFC40 data ordinal 1662 (inferred)
}

const CRuntimeClass CFitnessPage::classCFitnessPage = {
    "CFitnessPage", sizeof(CFitnessPage), 0xFFFF, &CFitnessPage::CreateObject, &CFitnessPage_GetBaseClass, NULL};  // 0x00416600
static const AFX_CLASSINIT _init_CFitnessPage(RUNTIME_CLASS(CFitnessPage));

static const AFX_MSGMAP* __stdcall CFitnessPage_GetBaseMessageMap()  // 0x0040c180
{
    return &CPropertyPage::messageMap;  // MFC40 data ordinal 3745 (inferred)
}

// message map 0x00413058 (entries 0x00413060): ON_WM_CREATE, ON_WM_DESTROY, ON_WM_TIMER, ON_WM_PAINT, ON_WM_PALETTECHANGED,
// ON_WM_QUERYNEWPALETTE, ON_COMMAND(0x463, OnCmdClose)
static const AFX_MSGMAP_ENTRY CFitnessPage_messageEntries[] = {
    {WM_CREATE, 0, 0, 0, AfxSig_is, (AFX_PMSG)(int (CCmdTarget::*)(LPCREATESTRUCT))&CFitnessPage::OnCreate},
    {WM_DESTROY, 0, 0, 0, AfxSig_vv, (AFX_PMSG)(void (CCmdTarget::*)())&CFitnessPage::OnDestroy},
    {WM_TIMER, 0, 0, 0, AfxSig_vw, (AFX_PMSG)(void (CCmdTarget::*)(UINT))&CFitnessPage::OnTimer},
    {WM_PAINT, 0, 0, 0, AfxSig_vv, (AFX_PMSG)(void (CCmdTarget::*)())&CFitnessPage::OnPaint},
    {WM_PALETTECHANGED, 0, 0, 0, AfxSig_vW, (AFX_PMSG)(void (CCmdTarget::*)(CWnd*))&CFitnessPage::OnPaletteChanged},
    {WM_QUERYNEWPALETTE, 0, 0, 0, AfxSig_bv, (AFX_PMSG)(BOOL (CCmdTarget::*)())&CFitnessPage::OnQueryNewPalette},
    {WM_COMMAND, 0, 0x463, 0x463, AfxSig_vv, (AFX_PMSG)(void (CCmdTarget::*)())&CFitnessPage::OnCmdClose},
    {0, 0, 0, 0, AfxSig_end, (AFX_PMSG)0}};
const AFX_MSGMAP CFitnessPage::messageMap = {&CFitnessPage_GetBaseMessageMap, CFitnessPage_messageEntries};

// MFC plumbing: creates an object for the run-time class system.
// 0x0040c0d0
CObject* __stdcall CFitnessPage::CreateObject()
{
    return new CFitnessPage;
}

// MFC plumbing: run-time type information.
// 0x0040c170
CRuntimeClass* CFitnessPage::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CFitnessPage::classCFitnessPage;
}

// MFC plumbing: this class's message table.
// 0x0040c190
const AFX_MSGMAP* CFitnessPage::GetMessageMap() const
{
    return &CFitnessPage::messageMap;
}

// Constructor: builds the member objects; the page is tied to its sheet later by Setup.
// 0x0040c1a0
CFitnessPage::CFitnessPage() : CPropertyPage(CFitnessPage::IDD)
{
    m_pSheet = NULL;
    m_macro = 0;
    m_scriptLoaded = FALSE;
    m_pFont = NULL;
    m_bgSize = 0;
    m_bgBits = NULL;
    m_traceLeft = 0;
    m_traceRight = 0;
    m_pThermRect = NULL;
    m_pLevelRect = NULL;
    m_thermTop = 0;
    m_thermBottom = 0;
    m_thermRight = 0;
    m_thermLeft = 0;
    m_traceX = 0;
    m_traceY = 0;
    m_amplitude = 0;
    m_period = 20;
    m_temperature = 0;
    m_thermTarget = 0;
    m_thermLevel = 0;
    m_beatCount = 0;
    m_timerRunning = FALSE;
    m_bitsSize = 0;
    m_heartBits = NULL;
    m_blinkBits = NULL;
    m_heartFrame = 0;
    m_blinkCount = 0;
    m_beatPhase = 0;
    m_firstBeat = 0;
    m_nextTimerId = 1;
    m_timer = 0;
    m_timer2 = 0;
    m_interval = 0;
    m_paused = FALSE;
    m_running = FALSE;
    memset(m_reply, 0, sizeof(m_reply));
    memset(m_periodTable, 0, sizeof(m_periodTable));
    memset(m_ampTable, 0, sizeof(m_ampTable));
    memset(m_tempTable, 0, sizeof(m_tempTable));
}

// Destructor: the members clean up after themselves.
// 0x0040c330
CFitnessPage::~CFitnessPage()
{
}

// Connects the dialog's picture frame (control 0x3fb) to m_frame.
// 0x0040c430
void CFitnessPage::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX, 0x3fb, m_frame);
}

// WM_CREATE: gets a mode-1 (run now, reply with text) macro holder from the game and sets the font.
// 0x0040c450
int CFitnessPage::OnCreate(LPCREATESTRUCT lpCreateStruct)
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
    return 0;
}

// WM_DESTROY: kills both timers and frees the sprite pixel blocks and the background copy.
// 0x0040c4d0
void CFitnessPage::OnDestroy()
{
    if (m_timer != 0) {
        ::KillTimer(m_hWnd, m_timer);
        m_timer = 0;
    }
    if (m_timer2 != 0) {
        ::KillTimer(m_hWnd, m_timer2);
        m_timer2 = 0;
    }
    if (m_heartBits != NULL) {
        delete[] m_heartBits;
        m_heartBits = NULL;
    }
    if (m_blinkBits != NULL) {
        delete[] m_blinkBits;
        m_blinkBits = NULL;
    }
    if (m_bgBits != NULL) {
        delete[] m_bgBits;
        m_bgBits = NULL;
    }
    SaveSettings();
    m_title.Empty();
    Default();
}

// Font hook: always uses the sheet's font.
// 0x0040c580
void CFitnessPage::OnSetFont(CFont* pFont)
{
    CPropertyPage::OnSetFont(m_pFont);
}

// First display of the tab: creates the body picture, the thermometer and trace areas, loads the
// sprites, saves a clean copy of the picture, fills the three lookup tables, starts the timers and
// loads the chemical script.
// 0x0040c590
BOOL CFitnessPage::OnInitDialog()
{
    CPropertyPage::OnInitDialog();
    m_beatPhase = 500;
    m_firstBeat = 1;
    m_paused = m_pSheet->IsSheetPaused();
    m_heartFrame = 0;
    m_blinkCount = 0;

    RECT rect;
    ::GetClientRect(m_frame.m_hWnd, &rect);
    if (!m_picture.Create(&m_frame, rect, "Skeleton.bmp", 0x474, 1, NULL))
        return TRUE;

    // show the heart's corner of the picture once straight away
    RECT heart = { 0xc8, 0x84, 0xe8, 0x9e };
    m_picture.Draw(&heart, 0, 0);

    if (!InitThermRect())
        return TRUE;
    if (!InitPalette())
        return TRUE;

    if (LoadSprites()) {
        m_thermPos.x = 0x1b;
        m_thermPos.y = 0x59;
        m_thermPos2.x = 0x1b;
        m_thermPos2.y = 0x59;
        m_therm.Draw(m_picture.m_pDIB, TRUE, &m_thermPos, &m_levelRect);
    }

    SaveBackground();

    // Lookup tables indexed by a chemical level 0..255:
    //   period: 34 steps (1.7 s per beat at 50 ms a step) for level 0 down to 8 steps (0.4 s) at 255;
    //   amplitude: spike height 0..25 pixels;
    //   temperature: 0..60 pixels (half the thermometer strip) in proportion to the level.
    for (int i = 0; i < 256; i++) {
        m_periodTable[i] = 26 * (256 - i) / 256 + 8;
        m_ampTable[i] = 26 * i / 256;
        m_tempTable[i] = ((m_levelRect.right - m_levelRect.left) >> 1) * i / 256;
    }

    m_thermLevel = 0x37;
    InitTrace();
    LoadSettings();

    // 1000 ms: read the chemicals and move the thermometer; 50 ms: animate the heart and the trace
    m_timer2 = SetTimer(m_nextTimerId++, 1000, NULL);
    m_interval = 50;
    m_timer = SetTimer(m_nextTimerId++, 50, NULL);

    // FIXED (R-HLT-08): query Coldness/Hotness as drives (driv 3 / driv 4) instead of chem 4 / chem 5.
    // chem 62 (heart rate) and chem 59 (health/life) remain chemicals.
    LoadHeartScript("inst,dde: putv chem 62,dde: putv chem 59,dde: putv driv 3,dde: putv driv 4,endm");
    m_timerRunning = TRUE;
    return TRUE;
}

// Stops both timers (window closing).
// 0x0040c7d0
void CFitnessPage::StopTimer()
{
    if (m_timerRunning) {
        KillTimer(m_timer);
        KillTimer(m_timer2);
        m_timerRunning = FALSE;
    }
}

// Flips this page's pause flag (the timers do nothing while paused).
// 0x0040c810
void CFitnessPage::TogglePause()
{
    m_paused = (m_paused == 0);
    m_running = (m_paused == 0);
}

// Puts the pen at the left of the trace area on the base line (y 0xa5), with no spikes and a 20-step
// beat until the first reading arrives, and clears the trace area.
// 0x0040c830
void CFitnessPage::InitTrace()
{
    m_traceX = m_traceLeft;
    m_amplitude = 0;
    m_period = 20;
    m_traceY = 0xa5;
    ClearTraceArea();
    ResetBeat();
}

// WM_PAINT: default painting, then the picture is restored and the trace area blanked (the trace
// restarts from wherever the pen is).
// 0x0040c870
void CFitnessPage::OnPaint()
{
    Default();
    RedrawTrace();
}

// Another window changed the system palette: re-apply ours (unless we caused it).
// 0x0040c890
void CFitnessPage::OnPaletteChanged(CWnd* pFocusWnd)
{
    if (pFocusWnd != this) OnQueryNewPalette();
}

// Realises the picture's palette.
// 0x0040c8a0
BOOL CFitnessPage::OnQueryNewPalette()
{
    return m_picture.OnQueryNewPalette();
}

// Called by the sheet before the page is added: remembers the sheet, the tab title and the font.
// 0x0040c8b0
BOOL CFitnessPage::Setup(CHealthSheet* sheet, LPCSTR title, CFont* font)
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
// 0x0040c910
BOOL CFitnessPage::LoadSettings()
{
    return &m_pSheet->m_registry != NULL;
}

// Placeholder for saving settings: the same do-nothing test.
// 0x0040c930
BOOL CFitnessPage::SaveSettings()
{
    return &m_pSheet->m_registry != NULL;
}

// Sets the trace area's left and right columns, then loads the game palette into a temporary block
// and throws it away again (left over from a version that used it).
// 0x0040c950
BOOL CFitnessPage::InitPalette()
{
    m_traceLeft = 0x1d;
    m_traceRight = 0xb7;
    RGBQUAD* colors = (RGBQUAD*)new BYTE[0x400];
    if (colors == NULL)
        return FALSE;
    if (!LoadPalette(colors)) {
        delete[] (BYTE*)colors;
        return FALSE;
    }
    delete[] (BYTE*)colors;  // ORIGINAL QUIRK: the palette is never used
    return TRUE;
}

// Reads the game's 256-colour palette from <Palette Directory>\palette.dta (3 bytes per colour on a
// 0..63 scale, times 4). Same code as CStatePage::LoadPalette, including R-HLT-15 (96-byte path).
// 0x0040c9b0
BOOL CFitnessPage::LoadPalette(RGBQUAD* pColors)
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
    if (!file.Open(path, CFile::modeRead, &e))
    {
        if (!e.ReportError(MB_OK, 0))
            AfxMessageBox("Can not open data file.", MB_OK, 0);
        return FALSE;
    }

    CArchive ar(&file, CArchive::load, 0x1000, NULL);
    for (int i = 0; i < 256; i++)
    {
        BYTE c;
        ar >> c;
        pColors[i].rgbRed = c << 2;
        ar >> c;
        pColors[i].rgbGreen = c << 2;
        ar >> c;
        pColors[i].rgbBlue = c << 2;
        pColors[i].rgbReserved = 0;
    }
    return TRUE;
}

// The thermometer strip: columns 0x37..0xb1, rows 0x60..0x6a of the picture.
// 0x0040cc60
BOOL CFitnessPage::InitThermRect()
{
    m_thermLeft = 0x37;
    m_thermRight = 0xb1;
    m_thermTop = 0x60;
    m_thermBottom = 0x6a;
    ::SetRect(&m_levelRect, 0x37, 0x60, 0xb1, 0x6a);
    m_pLevelRect = &m_levelRect;
    return TRUE;
}

// Keeps a copy of the clean picture so the drawing can be wiped later (RestoreBackground).
// 0x0040ccc0
BOOL CFitnessPage::SaveBackground()
{
    CDIB* pDIB = m_picture.m_pDIB;
    if (pDIB == NULL || pDIB->m_pBMI == NULL || pDIB->m_pBits == NULL)
        return FALSE;
    DWORD size = pDIB->m_pBMI->bmiHeader.biSizeImage;
    if (size == 0)
        return FALSE;
    BYTE* pBits = new BYTE[size];
    if (pBits == NULL)
        return FALSE;
    if (m_bgBits != NULL)
        delete[] m_bgBits;
    m_bgSize = size;
    m_bgBits = pBits;
    memcpy(m_bgBits, pDIB->m_pBits, m_bgSize);
    return TRUE;
}

// Copies the clean picture back, then redraws the thermometer at its current level (colour 0x7e is
// the "mercury"; the strip from the level column to the right end is filled).
// 0x0040cd20
BOOL CFitnessPage::RestoreBackground()
{
    if (m_bgBits == NULL || m_picture.m_pDIB == NULL || m_picture.m_pDIB->m_pBits == NULL)
        return FALSE;

    CDIB* pDIB = m_picture.m_pDIB;
    memcpy(pDIB->m_pBits, m_bgBits, m_bgSize);

    ::SetRect(&m_levelRect, m_thermLevel, m_thermTop, m_thermRight, m_thermBottom);
    m_pLevelRect = &m_levelRect;
    pDIB->FillRect(0x7e, &m_levelRect);
    m_therm.Draw(m_picture.m_pDIB, TRUE, &m_thermPos, &m_levelRect);
    return TRUE;
}

// Clears the trace area (see RedrawTrace).
// 0x0040cdc0
BOOL CFitnessPage::ClearTraceArea()
{
    RedrawTrace();
    return TRUE;
}

// Restores the clean picture and fills the trace area (rows 0x87..0xc2) with colour 0 (black).
// 0x0040cdd0
BOOL CFitnessPage::RedrawTrace()
{
    RestoreBackground();
    RECT rect;
    rect.left = m_traceLeft;
    rect.top = 0x87;
    rect.right = 0xb9;
    rect.bottom = 0xc3;
    m_picture.m_pDIB->FillRect(0, &rect);
    return TRUE;
}

// Starts a new beat: m_beatCount counts the steps down; the spike is drawn on steps 5..1.
// 0x0040ce20
BOOL CFitnessPage::ResetBeat()
{
    m_beatCount = m_period;
    return TRUE;
}

// One 50 ms step of the trace.
// 0x0040ce40
BOOL CFitnessPage::Tick()
{
    return DrawBeat();
}

// Moves the thermometer towards the new reading. A higher m_temperature puts the level further left,
// i.e. a longer column of mercury. Rising: fill the gap with mercury (0x7e); falling: with the
// background colour (0x22). Then the thermometer sprite is drawn over it and that part copied to screen.
// 0x0040ce50
void CFitnessPage::UpdateThermometer()
{
    if (m_temperature < 0)
        m_thermTarget = 0xb1;
    else if (m_temperature < 0x80)
        m_thermTarget = 0xb1 - m_temperature;
    else
        m_thermTarget = 0x32;

    BYTE color;
    if (m_thermTarget < m_thermLevel) {
        ::SetRect(&m_thermRect, m_thermTarget, m_thermTop, m_thermLevel, m_thermBottom);
        m_pThermRect = &m_thermRect;
        color = 0x7e;
    } else if (m_thermLevel < m_thermTarget) {
        ::SetRect(&m_thermRect, m_thermLevel, m_thermTop, m_thermTarget, m_thermBottom);
        m_pThermRect = &m_thermRect;
        color = 0x22;
    } else {
        ::SetRect(&m_thermRect, m_thermTarget, m_thermTop, m_thermRight, m_thermBottom);
        m_pThermRect = &m_thermRect;
        color = 0x7e;
    }

    m_picture.m_pDIB->FillRect(color, &m_thermRect);
    m_therm.Draw(m_picture.m_pDIB, TRUE, &m_thermPos, &m_thermRect);
    m_picture.Draw(m_pThermRect, 0, 0);
    m_thermLevel = m_thermTarget;
}

// Loads the thermometer picture and the heart / eye sprites.
// 0x0040cf60
BOOL CFitnessPage::LoadSprites()
{
    LoadTherm();
    return LoadHeartSprites();
}

// Loads the thermometer picture.
// 0x0040cf80
BOOL CFitnessPage::LoadTherm()
{
    // m_therm is the CSprite at this+0x10c; s_ThermBmp (0x00416678) is "Therm.bmp"
    return m_therm.Load("Therm.bmp");
}

// Empty placeholder. Dead code.
// 0x0040cfa0
void CFitnessPage::InitPage()
{
}

// Loads "Hearts.spr" (the heart's frames) and "Blink.spr" (the eye's frames). Each file holds a
// frame count, the total pixel size and the frames; the pixels go into one block per file.
// 0x0040cfb0
BOOL CFitnessPage::LoadHeartSprites()
{
    CFile file;
    CFileException e;
    char name[0x40] = "Hearts.spr";

    if (!file.Open(name, CFile::modeRead, &e)) {
        if (!e.ReportError(MB_OK, 0))
            AfxMessageBox("Can not create data file.", MB_OK, 0);
        return FALSE;
    }

    CArchive ar(&file, CArchive::load, 0x1000, NULL);

    WORD count;
    DWORD size = 0;
    ar >> count;
    ar >> size;
    if (size == 0)
        return FALSE;
    BYTE* heartBits = new BYTE[size];
    if (heartBits == NULL)
        return FALSE;
    if (m_heartBits != NULL)
        delete[] m_heartBits;
    m_bitsSize = size;
    m_heartBits = heartBits;

    m_hearts.SerializeFrames(ar, m_heartBits);
    ar.Flush();
    file.Close();

    // The same CFile object is reopened on the second file and the same CArchive keeps reading from it.
    // This works only because Flush (above) emptied the archive's read buffer, so its next read goes to
    // the newly opened file.
    char blinkName[0x40] = "Blink.spr";
    if (!file.Open(blinkName, CFile::modeRead, &e)) {
        if (!e.ReportError(MB_OK, 0))
            AfxMessageBox("Can not create data file.", MB_OK, 0);
        return FALSE;
    }

    size = 0;
    ar >> count;
    ar >> size;
    if (size == 0)
        return FALSE;
    BYTE* blinkBits = new BYTE[size];
    if (blinkBits == NULL)
        return FALSE;
    if (m_blinkBits != NULL)
        delete[] m_blinkBits;
    m_bitsSize = size;
    m_blinkBits = blinkBits;

    m_blink.SerializeFrames(ar, m_blinkBits);
    ar.Flush();
    file.Close();
    return TRUE;
}

// Draws one 4-pixel step of the heart trace and updates the eye and the heart. Steps 5..1 of each
// beat draw the spike: up by the amplitude, down to amplitude below the base line, up to half the
// amplitude, down to half below, and back to the base line (smaller y is higher on the screen).
// Every other step draws a flat line.
// 0x0040d2c0
BOOL CFitnessPage::DrawBeat()
{
    POINT blinkPos = { 0xaf, 0x1f };
    RECT blinkRect = { 0xaf, 0x1f, 0xce, 0x57 };

    m_blink.Draw(m_picture.m_pDIB, TRUE, &blinkPos, NULL, 0);
    m_picture.Draw(&blinkRect, 0, 0);
    CheckTraceWrap();
    int x = m_traceX;
    // (two random numbers drawn and thrown away: see the header)
    rand();
    rand();
    switch (m_beatCount) {
    case 1:
        TraceDown(0xa5);
        ResetBeat();
        break;
    case 2:
        TraceUp((m_amplitude >> 1) + 0xa5);
        break;
    case 3:
        if (m_firstBeat == 1) {
            m_beatPhase = 0;
            m_firstBeat = 0;
        }
        // m_blinkCount counts beats: the eye is drawn closed (frame 1) around beats 8, 9 and 15 of every 15
        if (m_blinkCount == 8) {
            m_blink.Draw(m_picture.m_pDIB, TRUE, &blinkPos, NULL, 1);
        }
        if (m_blinkCount == 15) {
            m_blink.Draw(m_picture.m_pDIB, TRUE, &blinkPos, NULL, 1);
            m_blinkCount = 0;
        }
        m_blinkCount = m_blinkCount + 1;
        m_picture.Draw(&blinkRect, 0, 0);
        TraceDown(0xa5 - (m_amplitude >> 1));
        break;
    case 4:
        TraceUp(m_amplitude + 0xa5);
        break;
    case 5:
        TraceDown(0xa5 - m_amplitude);
        break;
    default:
        TraceFlat();
    }
    m_beatCount = m_beatCount - 1;
    m_traceX = m_traceX + 4;
    RECT step = { x, 0x87, m_traceX, 0xc3 };
    RedrawRect(&step, 0);

    POINT heartPos = { 199, 0x84 };
    RECT heartRect = { 199, 0x84, 0xe7, 0x9e };
    if (m_blinkCount == 9) {
        m_blink.Draw(m_picture.m_pDIB, TRUE, &blinkPos, NULL, 1);
    }
    m_hearts.Draw(m_picture.m_pDIB, TRUE, &heartPos, NULL, m_heartFrame);
    m_picture.Draw(&heartRect, 0, 0);
    return TRUE;
}

// When the pen passes the right edge of the trace area, wipe the area and start again on the left.
// 0x0040d530
BOOL CFitnessPage::CheckTraceWrap()
{
    if (m_traceRight < m_traceX) {
        RedrawTrace();
        m_traceX = m_traceLeft;
    }
    return TRUE;
}

// A flat step: four pixels wide, bright in the middle row with dim rows above and below.
// 0x0040d560
BOOL CFitnessPage::TraceFlat()
{
    CDIB* pDIB = m_picture.m_pDIB;
    if (pDIB == NULL || pDIB->m_pBMI == NULL || pDIB->m_pBits == NULL)
        return FALSE;
    FadeTrace(m_traceX, pDIB);
    int w = pDIB->m_pBMI->bmiHeader.biWidth;
    int h = pDIB->m_pBMI->bmiHeader.biHeight;
    if (m_traceX < 0 || m_traceX + 3 >= w || m_traceY <= 0 || m_traceY + 1 >= h)
        return FALSE;
    // Note: this "stride" is a quarter of the row length; "stride * 4" below is therefore exactly one
    // pixel row (rows are padded to a multiple of 4 bytes). up / down are the rows next to the pen.
    int stride = (w + 3) >> 2;
    BYTE* p = pDIB->GetPixelAddress(m_traceX, m_traceY);
    if (p == NULL)
        return FALSE;
    BYTE* up = p + stride * -4;
    p[0] = 0x56;
    p[1] = 0x56;
    p[2] = 0x56;
    p[3] = 0x56;
    up[0] = 0x1e;
    up[1] = 0x1e;
    up[2] = 0x1e;
    up[3] = 0x1e;
    BYTE* down = p + stride * 4;
    down[0] = 0x1e;
    down[1] = 0x1e;
    down[2] = 0x1e;
    down[3] = 0x1e;
    return TRUE;
}

// Draws the trace from the pen's row to row y, where y is above the pen on the screen (smaller y):
// one row per loop, stepping one pixel right when the error term says so, so the stroke slants.
// (The invented name "down" refers to the direction in memory: bitmaps are stored bottom-up.)
// 0x0040d5d0
BOOL CFitnessPage::TraceDown(int y)
{
    CDIB* pDIB = m_picture.m_pDIB;
    if (pDIB == NULL || pDIB->m_pBMI == NULL || pDIB->m_pBits == NULL)
        return FALSE;
    FadeTrace(m_traceX, pDIB);
    int w = pDIB->m_pBMI->bmiHeader.biWidth;
    int h = pDIB->m_pBMI->bmiHeader.biHeight;
    if (y < 2)
        y = 2;
    if (m_traceY >= h - 2 || m_traceX < 0 || m_traceX >= w)
        return FALSE;
    int stride = (w + 3) & ~3;
    BYTE* p = pDIB->GetPixelAddress(m_traceX, m_traceY);
    if (p == NULL)
        return FALSE;
    int startY = m_traceY;
    int curX = m_traceX;
    int err = -((startY - y) >> 1);
    PlotPoint(p, stride);
    while (y < m_traceY) {
        p += stride;
        m_traceY--;
        err += 4;
        if (err >= 0) {
            if (curX + 1 >= w)
                break;
            curX++;
            p++;
            err -= (startY - y);
            PlotPoint(p, stride);
        }
        if (m_traceY >= 2)
            PlotDown(p, stride);
    }
    return TRUE;
}

// The same towards a row below the pen on the screen (larger y).
// 0x0040d680
BOOL CFitnessPage::TraceUp(int y)
{
    CDIB* pDIB = m_picture.m_pDIB;
    if (pDIB == NULL || pDIB->m_pBMI == NULL || pDIB->m_pBits == NULL)
        return FALSE;
    FadeTrace(m_traceX, pDIB);
    int w = pDIB->m_pBMI->bmiHeader.biWidth;
    int h = pDIB->m_pBMI->bmiHeader.biHeight;
    if (y > h - 3)
        y = h - 3;
    if (m_traceY < 2 || m_traceX < 0 || m_traceX >= w)
        return FALSE;
    int stride = (w + 3) & ~3;
    BYTE* p = pDIB->GetPixelAddress(m_traceX, m_traceY);
    if (p == NULL)
        return FALSE;
    int startY = m_traceY;
    int curX = m_traceX;
    int err = -((y - startY) >> 1);
    PlotPoint(p, stride);
    while (m_traceY < y) {
        p -= stride;
        m_traceY++;
        err += 4;
        if (err >= 0) {
            if (curX + 1 >= w)
                break;
            curX++;
            p++;
            err -= (y - startY);
            PlotPoint(p, stride);
        }
        if (m_traceY <= h - 3)
            PlotUp(p, stride);
    }
    return TRUE;
}

// Draws one point of the trace as a vertical glow: bright (0xbc) in the middle, medium (0x56) next to
// it and dim (0x1e) two rows away. These three palette colours are the trace's brightness levels.
// 0x0040d730
void CFitnessPage::PlotPoint(BYTE* p, int stride)
{
    *p = 0xbc;
    p[-stride] = 0x56;
    p[stride] = 0x56;
    p[stride * -2] = 0x1e;
    p[stride * 2] = 0x1e;
}

// Adds the glow on one side while the stroke moves up the screen.
// 0x0040d760
void CFitnessPage::PlotDown(BYTE* p, int stride)
{
    *p = 0xbc;
    p[stride] = 0x56;
    p[stride * 2] = 0x1e;
}

// Adds the glow on the other side while the stroke moves down the screen.
// 0x0040d780
void CFitnessPage::PlotUp(BYTE* p, int stride)
{
    p[0] = 0xbc;
    p[-stride] = 0x56;
    p[-2 * stride] = 0x1e;
}

// The "phosphor fade" behind the pen: three 4-pixel stripes 96, 104 and 112 pixels behind it (wrapping
// round to the right end of the trace area) are dimmed one brightness level, two levels, and wiped
// completely. Then the changed part is copied to the screen.
// 0x0040d7a0
void CFitnessPage::FadeTrace(int x, CDIB* pDIB)
{
    if (pDIB == NULL || pDIB->m_pBMI == NULL || pDIB->m_pBits == NULL)
        return;
    int dibWidth = pDIB->m_pBMI->bmiHeader.biWidth;
    int dibHeight = pDIB->m_pBMI->bmiHeader.biHeight;
    if (dibHeight <= 0xc2)
        return;
    UINT stride = (dibWidth + 3) & ~3;
    int wrapped = m_traceRight + 1 + x;
    int x1 = x;
    if (x < 0x61)
        x1 = wrapped;
    int x2 = x;
    if (x < 0x69)
        x2 = wrapped;
    if (0x70 < x)
        wrapped = x;
    int x3 = wrapped - 0x70;

    int col1 = x1 - 0x60;
    int col2 = x2 - 0x68;
    int col3 = x3;
    int end = x1 - 0x5c;

    BYTE* p1 = pDIB->GetPixelAddress(col1, 0xc2);
    BYTE* p2 = pDIB->GetPixelAddress(col2, 0xc2);
    BYTE* p3 = pDIB->GetPixelAddress(col3, 0xc2);

    // FIXED (R-HLT-09): only fade the 60-row trace band (rows 0x87..0xc2), not all 195 rows to the top.
    const int traceRows = 0xc2 - 0x87;  // 0x3b -> 60 iterations (rows 0xc2 down to 0x87)
    for (int k = 3; k >= 0; k--) {
        BYTE* a = (p1 != NULL && col1 + k >= 0 && col1 + k < dibWidth) ? (p1 + k) : NULL;
        BYTE* b = (p2 != NULL && col2 + k >= 0 && col2 + k < dibWidth) ? (p2 + k) : NULL;
        BYTE* c = (p3 != NULL && col3 + k >= 0 && col3 + k < dibWidth) ? (p3 + k) : NULL;
        int row = traceRows;
        do {
            if (a != NULL) {
                BYTE v = *a;
                if (v == 0x1e)
                    *a = 0;
                else if (v == 0x56)
                    *a = 0x1e;
                else if (v == 0xbc)
                    *a = 0x56;
                a += stride;
            }
            if (b != NULL) {
                if (*b == 0x1e)
                    *b = 0;
                else if (*b == 0x56)
                    *b = 0x1e;
                b += stride;
            }
            if (c != NULL) {
                if (*c != 0)
                    *c = 0;
                c += stride;
            }
        } while (row-- != 0);
    }

    if (x3 < end) {
        RECT rect;
        rect.left = m_traceLeft;
        rect.top = 0x87;
        rect.right = (end <= dibWidth) ? end : dibWidth;
        rect.bottom = 0xc3;
        RedrawRect(&rect, 0);
        return;
    }

    RECT rect;
    rect.right = (m_traceRight + 1 <= dibWidth) ? (m_traceRight + 1) : dibWidth;
    rect.left = m_traceLeft + x3;
    rect.top = 0x87;
    rect.bottom = 0xc3;
    if (rect.left < rect.right)
        RedrawRect(&rect, 0);

    RECT rest;
    rest.left = m_traceLeft;
    rest.top = 0x87;
    int restRight = m_traceRight + end;
    rest.right = (restRight <= dibWidth) ? restRight : dibWidth;
    rest.bottom = 0xc3;
    if (rest.left < rest.right)
        RedrawRect(&rest, 0);
}

// Copies a rectangle of the picture's bitmap to the screen.
// 0x0040d990
void CFitnessPage::RedrawRect(RECT* pRect, int unused)
{
    m_picture.Draw(pRect, 0, 0);
}

// Runs the chemical script in the game and turns the reply "c62|c59|c4|c5|" into the heart period,
// the spike height and the thermometer reading.
// 0x0040d9b0
BOOL CFitnessPage::ReadReply()
{
    if (m_scriptLoaded != 0 && m_pSheet != NULL) {
        if (m_pSheet->RequestReply(m_macro) && m_pSheet->m_reply != NULL) {
            const char* p = (const char*)m_pSheet->m_reply;
            for (int i = 0; i < 4; i++) {
                if (*p == '\0') {
                    m_reply[i] = 0;
                    continue;
                }
                int length = 0;
                int val = ParseNumber(p, &length);
                if (val < 0)
                    val = 0;
                else if (val > 255)
                    val = 255;
                m_reply[i] = val;
                p += length;
                if (*p != '\0')
                    p++;
            }
            m_amplitude = m_ampTable[m_reply[1]];
            m_period = m_periodTable[m_reply[0]];
            // m_reply[2] = driv 3 (Coldness), m_reply[3] = driv 4 (Hotness) (R-HLT-08).
            m_temperature = ((m_levelRect.right - m_levelRect.left) >> 1) - m_tempTable[m_reply[2]] + m_tempTable[m_reply[3]];
            return TRUE;
        }
    }
    return FALSE;
}

// Loads the CAOS script into this page's macro holder (it is run later by ReadReply).
// 0x0040da90
BOOL CFitnessPage::LoadHeartScript(LPCSTR script)
{
    if (m_macro == 0) {
        m_scriptLoaded = FALSE;
        return FALSE;
    }
    if (script == NULL) {
        m_scriptLoaded = FALSE;
        return FALSE;
    }
    m_scriptLoaded = m_pSheet->LoadScript(m_macro, script);
    return m_scriptLoaded;
}

// Tab is being left: default behaviour.
// 0x0040dae0
BOOL CFitnessPage::OnKillActive()
{
    return CPropertyPage::OnKillActive();
}

// Tab is being shown: default behaviour.
// 0x0040daf0
BOOL CFitnessPage::OnSetActive()
{
    return CPropertyPage::OnSetActive();
}

// Empty function with five unused arguments. Dead code.
// 0x0040db00
void CFitnessPage::Unused5(UINT a, UINT b, UINT c, UINT d, UINT e)
{
}

// WM_TIMER. 50 ms timer: animate the heart sprite and draw one trace step (only while the spike height
// is non-zero, so a level of 0 for chemical 59 freezes the whole display). 1000 ms timer: read the
// chemicals and move the thermometer.
// 0x0040db10
void CFitnessPage::OnTimer(UINT nIDEvent)
{
    if (GetSafeHwnd() == NULL) {
        StopTimer();
        return;
    }
    if (m_timer == nIDEvent) {
        if (!m_paused && m_amplitude != 0) {
            POINT heartPos = {0xc7, 0x84};
            RECT heartRect = {0xc7, 0x84, 0xe7, 0x9e};
            RECT beatRect = {0xc7, 0x84, 0xe6, 0x9e};
            POINT beatPos = {0xc7, 0x84};

            // REVIEW-QUIRK R-HLT-19: the heart sprite's pulse follows its own fixed 29-step cycle (about 1.45 s:
            // normal at step 2, beating at 6, normal again at 11). Only the very first beat of the trace resets the
            // cycle (DrawBeat, m_firstBeat), so afterwards the pulsing heart does not follow the heart rate shown
            // by the trace.
            if (m_beatPhase == 2) {
                m_hearts.Draw(m_picture.m_pDIB, TRUE, &heartPos, NULL, 0);
                m_picture.Draw(&heartRect, 0, 0);
            }
            if (m_beatPhase == 6) {
                m_heartFrame = 1;
                m_hearts.Draw(m_picture.m_pDIB, TRUE, &beatPos, &beatRect, 1);
                m_picture.Draw(&beatRect, 0, 0);
            }
            if (m_beatPhase == 11) {
                m_heartFrame = 0;
                m_hearts.Draw(m_picture.m_pDIB, TRUE, &heartPos, NULL, 0);
                m_picture.Draw(&heartRect, 0, 0);
            }
            if (m_beatPhase == 29)
                m_beatPhase = 0;
            m_beatPhase++;
            Tick();
        }
    } else if (m_timer2 == nIDEvent) {
        if (!m_paused) {
            ReadReply();
            UpdateThermometer();
        }
    } else {
        Default();
    }
}

// The dialog's Close button: closes the whole kit.
// 0x0040dcd0
void CFitnessPage::OnCmdClose()
{
    m_pSheet->OnClose();
}
