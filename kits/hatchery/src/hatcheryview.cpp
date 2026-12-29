// ---- Overview (plain English) ----
// The Hatchery window's contents, and in practice the whole applet. It shows a small 320 x 240 animated
// scene (the hatchery machine with a spinning fan, a flickering light, and up to six eggs) and lets the
// player pick an egg: moving the mouse over an egg makes it wobble, plays a sound and shows a spinning
// male / female symbol above it; double-clicking it "hatches" it, i.e. sends Creatures a CAOS script
// that creates the egg object in the world (the egg then hatches into a new norn on its own timer),
// and then closes the Hatchery.
// Which eggs exist is kept in the registry value "Eggstra" (six characters, '0' male, '1' female,
// anything else = no egg); when the set is used up a new set of six (three of each sex) is dealt the
// next time the Hatchery opens. A hidden "Privileges" value ("doctor" or "skirty") gives six random
// eggs that are never used up. There is also code for eggs on a floppy disk (drive A:), which cannot
// be reached (see HatchEgg).
// All drawing is done by Blitmap into an off-screen 8-bit buffer (DibSurface), then copied to the window.
// Hatchery.exe (Creatures 1 applet) view (reconstruction). Class declaration: src/hatcheryview.h.
// IMPLEMENT_DYNCREATE(CHatcheryView, CView) and its message map written out (MFC 4.0, _AFXDLL). Compiler-generated or
// inline MFC code, not reconstructed as source: 0x00402d30 _GetBaseClass and 0x00402d70 _GetBaseMessageMap (the static
// functions below), 0x00402d40 / 0x00402d50 the AFX_CLASSINIT initializer (static object 0x005d93e8), 0x004033e0 scalar
// deleting destructor, the vtable copies 0x00401800 / 0x00401820 / 0x00401830 (CObject Serialize / AssertValid / Dump),
// 0x00401f50 (CWnd::DoDataExchange), 0x00401840 / 0x00401850 (CWnd::BeginModalState / EndModalState: ::EnableWindow(m_hWnd,
// FALSE / TRUE)), 0x00404ec0 (the empty CPoint constructor the m_eggPos array calls), the inline CPalette / CGdiObject
// destructors of m_palette (0x00404fb0 / 0x00404ed0 scalar deleting, 0x00404f50 ~CGdiObject), the CRT's eh vector
// constructor / destructor iterators the member arrays use (0x00407900 / 0x004077d0), and the EH funclets / unwind helpers:
// 0x00402d25 (CreateObject: operator delete 0x00401810), 0x00403321 and 0x0040332c..0x004033cb (constructor), 0x0040349d..
// 0x0040353c (destructor: the member destructors, called directly at its end), 0x004039b2 (DrawScene: ~CClientDC),
// 0x00403b54 / 0x00403b5c / 0x00403bc1 / 0x00403bd5 (LoadPalette: new CPalette, ~CFile), 0x004041ed / 0x0040421b
// (RemoveFile: the CATCH block, ~AFX_EXCEPTION_LINK), 0x00404561 / 0x00404591 / 0x004045a3 (CopyGenetics), 0x0040476d /
// 0x00404845 / 0x004048cc (the registry handlers' destructors), 0x00404b2b (HatchEgg: ~CDialog).
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "hatcheryview.h"

static void EnsureSeeded()
{
    static BOOL s_seeded = FALSE;
    if (!s_seeded) {
        srand(GetTickCount());
        s_seeded = TRUE;
    }
}

// RE_CLASS(CHatcheryView)
// RE_HOOK(CreateObject, 0x00402cc0)
// RE_HOOK(GetRuntimeClass, 0x00402d60)
// RE_HOOK(GetMessageMap, 0x00402d80)
// RE_HOOK(CHatcheryView, 0x00402d90)
// RE_HOOK(~CHatcheryView, 0x00403400)
// RE_HOOK(PreCreateWindow, 0x00403550)
// RE_HOOK(OnDraw, 0x00403560)
// RE_HOOK(DrawScene, 0x004035e0)
// RE_HOOK(LoadPalette, 0x004039c0)
// RE_HOOK(OnSize, 0x00403be0)
// RE_HOOK(OnLButtonDblClk, 0x00403c30)
// RE_HOOK(FileExists, 0x00404170)
// RE_HOOK(RemoveFile, 0x00404190)
// RE_HOOK(InitEggs, 0x00404240)
// RE_HOOK(CopyGenetics, 0x004042d0)
// RE_HOOK(LoadEggstra, 0x004045b0)
// RE_HOOK(SaveEggstra, 0x00404780)
// RE_HOOK(ClearEggstra, 0x00404850)
// RE_HOOK(HatchEgg, 0x004048e0)
// RE_HOOK(SetWobble, 0x00404b60)
// RE_HOOK(OnMouseMove, 0x00404b90)
// RE_HOOK(OnTimer, 0x00404d10)
// RE_HOOK(OnCreate, 0x00404db0)
// RE_HOOK(DoRealizePalette, 0x00404df0)
// RE_HOOK(OnPaletteChanged, 0x00404e80)
// RE_HOOK(OnQueryNewPalette, 0x00404ea0)

// MFC run-time type info: the base class of CHatcheryView is CView.
static CRuntimeClass* __stdcall CHatcheryView_GetBaseClass()  // 0x00402d30
{
    return RUNTIME_CLASS(CView);
}

const CRuntimeClass CHatcheryView::classCHatcheryView = {
    "CHatcheryView", sizeof(CHatcheryView), 0xFFFF, &CHatcheryView::CreateObject, &CHatcheryView_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_CHatcheryView(RUNTIME_CLASS(CHatcheryView));

// MFC message routing: unhandled messages go to CView's table.
static const AFX_MSGMAP* __stdcall CHatcheryView_GetBaseMessageMap()  // 0x00402d70
{
    return &CView::messageMap;
}

// 0x004084f0: ON_WM_SIZE, ON_WM_LBUTTONDBLCLK, ON_WM_MOUSEMOVE, ON_WM_TIMER, ON_WM_CREATE, ON_WM_PALETTECHANGED,
// ON_WM_QUERYNEWPALETTE
// Window messages handled by the view.
static const AFX_MSGMAP_ENTRY CHatcheryView_messageEntries[] = {
    {WM_SIZE, 0, 0, 0, AfxSig_vwii, (AFX_PMSG)(void (CCmdTarget::*)(UINT, int, int))&CHatcheryView::OnSize},
    {WM_LBUTTONDBLCLK, 0, 0, 0, AfxSig_vwp, (AFX_PMSG)(void (CCmdTarget::*)(UINT, CPoint))&CHatcheryView::OnLButtonDblClk},
    {WM_MOUSEMOVE, 0, 0, 0, AfxSig_vwp, (AFX_PMSG)(void (CCmdTarget::*)(UINT, CPoint))&CHatcheryView::OnMouseMove},
    {WM_TIMER, 0, 0, 0, AfxSig_vw, (AFX_PMSG)(void (CCmdTarget::*)(UINT))&CHatcheryView::OnTimer},
    {WM_CREATE, 0, 0, 0, AfxSig_is, (AFX_PMSG)(int (CCmdTarget::*)(LPCREATESTRUCT))&CHatcheryView::OnCreate},
    {WM_PALETTECHANGED, 0, 0, 0, AfxSig_vW, (AFX_PMSG)(void (CCmdTarget::*)(CWnd*))&CHatcheryView::OnPaletteChanged},
    {WM_QUERYNEWPALETTE, 0, 0, 0, AfxSig_bv, (AFX_PMSG)(BOOL (CCmdTarget::*)())&CHatcheryView::OnQueryNewPalette},
    {0, 0, 0, 0, AfxSig_end, (AFX_PMSG)0}};
const AFX_MSGMAP CHatcheryView::messageMap = {&CHatcheryView_GetBaseMessageMap, CHatcheryView_messageEntries};

// MFC factory: the document template creates the view through this.
// 0x00402cc0
CObject* __stdcall CHatcheryView::CreateObject()
{
    return new CHatcheryView;
}

// Returns the class descriptor above.
// 0x00402d60
CRuntimeClass* CHatcheryView::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CHatcheryView::classCHatcheryView;
}

// Returns the message table above.
// 0x00402d80
const AFX_MSGMAP* CHatcheryView::GetMessageMap() const
{
    return &CHatcheryView::messageMap;
}

// Constructor: loads every picture of the scene from the Hatchery folder (the current directory is the
// Creatures folder), places the six eggs, computes each egg's stereo position for its sounds, and
// checks the registry for the hidden "Privileges" cheat value.
// 0x00402d90
CHatcheryView::CHatcheryView()
{
    m_background.Load("Hatchery\\hatchery.bmp", TRUE);
    m_mask.Load("Hatchery\\htchmask.bmp", FALSE);

    for (int i = 0; i < 6; i++) {
        m_wobble[i] = 0;
        m_eggDirty[i] = TRUE;
        m_eggPresent[i] = FALSE;
        // Until the registry says otherwise, eggs alternate male / female.
        m_eggGender[i] = i % 2;
    }
    m_hoverEgg = -1;

    m_eggs[0].Load("Hatchery\\egg0.bmp", FALSE);
    m_eggPos[0].x = 60;
    m_eggPos[0].y = 158;
    m_eggs[1].Load("Hatchery\\egg1.bmp", FALSE);
    m_eggPos[1].x = 90;
    m_eggPos[1].y = 149;
    m_eggs[2].Load("Hatchery\\egg2.bmp", FALSE);
    m_eggPos[2].x = 122;
    m_eggPos[2].y = 162;
    m_eggs[3].Load("Hatchery\\egg3.bmp", FALSE);
    m_eggPos[3].x = 150;
    m_eggPos[3].y = 159;
    m_eggs[4].Load("Hatchery\\egg4.bmp", FALSE);
    m_eggPos[4].x = 186;
    m_eggPos[4].y = 152;
    m_eggs[5].Load("Hatchery\\egg5.bmp", FALSE);
    m_eggPos[5].x = 205;
    m_eggPos[5].y = 155;

    // Stereo pan per egg, from its x position: x 60 gives -3125 (left), x 205 gives +1406 (right of
    // centre); DirectSound pan runs from -10000 (left) to 10000 (right).
    for (int i = 0; i < 6; i++)
        m_eggPan[i] = ((m_eggPos[i].x * 5 - 800) * 1000) / 160;

    m_spin[0].Load("Hatchery\\genspin.bmp", FALSE);
    m_spin[1].Load("Hatchery\\female.bmp", FALSE);
    m_fan[0].Load("Hatchery\\fan0.bmp", FALSE);
    m_fan[1].Load("Hatchery\\fan1.bmp", FALSE);
    m_fan[2].Load("Hatchery\\fan2.bmp", FALSE);
    m_fan[3].Load("Hatchery\\fan3.bmp", FALSE);
    m_scan[0].Load("Hatchery\\scan0.bmp", FALSE);
    m_scan[1].Load("Hatchery\\scan1.bmp", FALSE);
    m_scan[2].Load("Hatchery\\scan2.bmp", FALSE);
    m_scan[3].Load("Hatchery\\scan3.bmp", FALSE);
    m_scan[4].Load("Hatchery\\scan4.bmp", FALSE);
    m_scan[5].Load("Hatchery\\scan5.bmp", FALSE);
    m_lightOff.Load("Hatchery\\lightoff.bmp", FALSE);

    m_palette = NULL;
    m_frame = 0;
    m_redrawAll = TRUE;
    m_ready = FALSE;
    m_nextTimerId = 1;
    m_connectTimer = 0;
    m_animTimer = 0;
    m_privileged = FALSE;
    m_originX = 0;
    m_originY = 0;
    m_clientWidth = 0;
    m_clientHeight = 0;
    m_firstDraw = TRUE;
    m_lastForce = TRUE;
    memset(m_mumFile, 0, sizeof(m_mumFile));
    memset(m_dadFile, 0, sizeof(m_dadFile));
    EnsureSeeded();

    // The cheat: the user's "Privileges" value (HKCU; "User" is written there if missing) is compared,
    // ignoring case, with two hidden words. They are stored scrambled: taking every second letter of
    // "rxovtbcdotdo" from position 10 down to 0 gives "doctor", and of "yitkrjigkcsf" gives "skirty".
    // Fixed R-HAT-01: m_privileged is initialised to FALSE above before opening the registry.
    CRegistryHandler registry;
    if (registry.Open("Gameware Development", "Creatures 1", "1.0")) {
        char value[29];
        memset(value, 0, sizeof(value));
        registry.GetString(FALSE, "Privileges", value, sizeof(value), "User");
        value[sizeof(value) - 1] = '\0';

        const char code[2][13] = { "rxovtbcdotdo", "yitkrjigkcsf" };
        char key[2][7];
        for (int k = 0; k < 2; k++) {
            for (int n = 0; n < 6; n++)
                key[k][n] = code[k][10 - 2 * n];
            key[k][6] = '\0';
        }

        if (_stricmp(value, key[0]) == 0 || _stricmp(value, key[1]) == 0)
            m_privileged = TRUE;
        else
            m_privileged = FALSE;
    }

    m_fanSound = -1;
    m_scanSound = -1;
    m_eggSound = -1;
    m_eggstra = FALSE;
}

// Destructor: frees the palette (the Blitmaps free their own pixels).
// 0x00403400
CHatcheryView::~CHatcheryView()
{
    if (m_palette != NULL) {
        delete m_palette;
        m_palette = NULL;
    }
}

// Standard MFC hook before the window is created; nothing changed.
// 0x00403550
BOOL CHatcheryView::PreCreateWindow(CREATESTRUCT& cs)
{
    return CView::PreCreateWindow(cs);
}

// WM_PAINT drawing. The first time: loads the scene's palette from hatchery.bmp, starts the 75 ms
// animation timer and draws the scene. Every time: redraws the whole scene.
// 0x00403560
void CHatcheryView::OnDraw(CDC* pDC)
{
    if (m_firstDraw) {
        LoadPalette("Hatchery\\hatchery.bmp");
        // REVIEW-QUIRK R-HAT-02: m_animTimer is first set here, but OnTimer compares incoming timer ids with it
        // from the start. If the connect timer (OnCreate) fired before the first paint, OnTimer would read the
        // still uninitialised m_animTimer. Windows normally delivers WM_PAINT before WM_TIMER, so this is benign.
        m_animTimer = SetTimer(m_nextTimerId++, 75, NULL);
        m_redrawAll = TRUE;
        DrawScene();
        m_firstDraw = FALSE;
    }
    m_redrawAll = TRUE;
    for (int i = 0; i < 6; i++)
        m_eggDirty[i] = TRUE;
    DrawScene();
}

// Draws the scene into the off-screen buffer and copies the changed part to the window. Order: background,
// fan (frame m_frame % 4), the light (mostly off), the eggs (offset while wobbling), the mask that covers
// the eggs' lower edge, the gender spinner over the egg under the mouse, and the disk scanner while the
// eggs are not known yet. It also starts / stops the looping sounds: fan "hfan", light buzz "hlgt",
// scanner "hdsk", and the egg sound when the mouse leaves the eggs.
// 0x004035e0
void CHatcheryView::DrawScene()
{
    CRect dirty;
    dirty.left = 0;
    dirty.top = 0;
    dirty.right = 0;
    dirty.bottom = 0;
    // REVIEW-QUIRK R-HAT-03: every caller sets m_redrawAll first (OnDraw, the animation timer, a double click),
    // so the "only the dirty eggs" branch below never runs; the whole 320 x 240 scene is redrawn and copied
    // 13 times a second.
    if (m_redrawAll) {
        SetRect(&dirty, 0, 0, 320, 240);
    } else {
        for (int i = 0; i < 6; i++) {
            if (!m_eggDirty[i])
                continue;
            CRect egg;
            // An egg's rectangle grown by 4 pixels on every side (room for the wobble).
            egg.left = m_eggPos[i].x - 4;
            egg.top = m_eggPos[i].y - 4;
            egg.right = m_eggs[i].m_width + m_eggPos[i].x + 4;
            egg.bottom = m_eggs[i].m_height + m_eggPos[i].y + 4;
            if (dirty.right == dirty.left)
                dirty = egg;
            else
                UnionRect(&dirty, &dirty, &egg);
        }
    }
    if (dirty.right == dirty.left)
        return;

    Blitmap::SetClipRect(dirty);
    m_background.Draw(0, 0);
    // The fan's whirr: looping, full volume, panned right (3000) where the fan is. Started on the first
    // drawing and never stopped until the program ends.
    if (m_fanSound == -1 && g_soundManager != NULL)
        g_soundManager->Play(0x6e616668, &m_fanSound, 0, 3000, TRUE);  // "hfan"
    m_fan[m_frame % 4].Draw(229, 54);
    // In nine frames out of ten the "light off" picture covers the lamp; in the tenth the lamp shows lit and
    // a short buzz "hlgt" plays: a flickering light.
    if (rand() % 10 < 9)
        m_lightOff.Draw(109, 0);
    else if (g_soundManager != NULL)
        g_soundManager->PlayOrQueue(0x74676c68, 0, 0, 0);  // "hlgt"
    for (int i = 0; i < 6; i++) {
        if (!m_eggPresent[i])
            continue;
        // A wobbling egg is drawn shifted by -2..0 pixels sideways and 0 or 2 pixels down, changing every tick.
        if (m_wobble[i] == 0)
            m_eggs[i].DrawAt(&m_eggPos[i]);
        else
            m_eggs[i].Draw(m_eggPos[i].x + m_wobble[i] % 3 - 2, m_eggPos[i].y + (m_wobble[i] % 2) * 2);
    }
    m_mask.Draw(0, 169);
    // Fixed R-HAT-04: clear hover state if the cursor has left the view window so the spinner and
    // egg sound stop cleanly (Win95 RTM compatible; does not rely on TrackMouseEvent).
    if (m_hoverEgg >= 0 && m_hWnd != NULL) {
        POINT cursor;
        if (GetCursorPos(&cursor)) {
            HWND hwndAt = WindowFromPoint(cursor);
            POINT clientPt = cursor;
            ::ScreenToClient(m_hWnd, &clientPt);
            RECT clientRect;
            ::GetClientRect(m_hWnd, &clientRect);
            if (hwndAt != m_hWnd || !PtInRect(&clientRect, clientPt)) {
                m_hoverEgg = -1;
            }
        }
    }
    // The spinner: a 28 x 24 cell of genspin.bmp centred above the egg. Frames are 29 pixels apart (6 frames,
    // one step every 2 ticks); row 0 (y 0) is the female symbol, row 1 (y 25) the male one.
    if (m_hoverEgg >= 0 && m_hoverEgg < 6) {
        int egg = m_hoverEgg;
        m_spin[0].DrawMasked((int)((UINT)(m_eggs[egg].m_width - 28) >> 1) + m_eggPos[egg].x, m_eggPos[egg].y - 32, 28, 24,
                             (m_frame / 2) % 6 * 29, (1 - m_eggGender[egg]) * 25);
    } else if (m_eggSound != -1) {
        if (g_soundManager != NULL)
            g_soundManager->Stop(m_eggSound, TRUE);
        m_eggSound = -1;
    }
    if (!m_ready) {
        if (m_scanSound == -1 && g_soundManager != NULL)
            g_soundManager->Play(0x6b736468, &m_scanSound, -1000, 0, TRUE);  // "hdsk"
        m_scan[m_frame % 6].Draw(120, 80);
    } else if (m_scanSound != -1) {
        if (g_soundManager != NULL)
            g_soundManager->Stop(m_scanSound, TRUE);
        m_scanSound = -1;
    }
    // Restore the full clip rectangle (inclusive coordinates, 320 x 240).
    Blitmap::SetClip(0, 0, 319, 239);

    // Copy the changed rectangle to the window with the scene's palette selected, at the scene's centred
    // position in the window.
    CClientDC dc(this);
    CPalette* oldPalette = NULL;
    if (m_palette != NULL) {
        oldPalette = dc.SelectPalette(m_palette, FALSE);
        dc.RealizePalette();
    }
    m_dib.Blit(&dc, m_originX + dirty.left, m_originY + dirty.top, dirty.left, dirty.top, dirty.Width(), dirty.Height());
    if (oldPalette != NULL) {
        dc.SelectPalette(oldPalette, FALSE);
    }
    m_redrawAll = FALSE;
    for (int i = 0; i < 6; i++)
        m_eggDirty[i] = FALSE;
}

// Builds the scene's palette from the colour table of a .bmp file (Hatchery\hatchery.bmp). On an 8-bit
// (256-colour) display, entries 0..9 and 246..255 keep the system's own colours and only entries 10..245
// come from the file; on deeper displays all 256 come from the file. The off-screen buffer is then
// rebuilt as a DIB section with these colours.
// 0x004039c0
void CHatcheryView::LoadPalette(LPCSTR path)
{
    // Fixed R-HAT-05: clear m_palette after delete so a failed open never leaves a dangling pointer.
    if (m_palette != NULL) {
        delete m_palette;
        m_palette = NULL;
    }

    CFile file;
    if (file.Open(path, CFile::modeRead)) {
        struct {
            WORD palVersion;
            WORD palNumEntries;
            PALETTEENTRY palPalEntry[256];
        } pal;
        memset(&pal, 0, sizeof(pal));

        int last = 256;
        // Skip the 14-byte file header and the 40-byte info header: the colour table follows.
        file.Seek(54, CFile::current);
        pal.palNumEntries = 256;
        pal.palVersion = 0x300;

        int bits = 0;
        HDC hdc = ::GetDC(m_hWnd);
        if (hdc != NULL) {
            bits = ::GetDeviceCaps(hdc, BITSPIXEL);
            ::ReleaseDC(m_hWnd, hdc);
        }

        HDC hScreen = ::GetDC(NULL);
        int first = 0;
        if (bits == 8 && hScreen != NULL) {
            last = 246;
            ::GetSystemPaletteEntries(hScreen, 0, 256, pal.palPalEntry);
            // Skip the file's first 10 colours (4 bytes each), which are replaced by the system colours.
            file.Seek(40, CFile::current);
            first = 10;
        }
        if (hScreen != NULL) {
            ::ReleaseDC(NULL, hScreen);
        }

        if (first < last) {
            int remaining = last - first;
            PALETTEENTRY* entry = pal.palPalEntry + first;
            do {
                RGBQUAD q;
                if (file.Read(&q, 4) != 4) {
                    break;
                }
                entry->peRed = q.rgbRed;
                entry->peGreen = q.rgbGreen;
                entry->peBlue = q.rgbBlue;
                entry->peFlags = PC_NOCOLLAPSE;
                entry++;
                remaining--;
            } while (remaining != 0);
        }

        file.Close();

        HPALETTE hPal = ::CreatePalette((LPLOGPALETTE)&pal);
        if (hPal != NULL) {
            m_palette = new CPalette;
            if (m_palette != NULL) {
                m_palette->Attach(hPal);
                hdc = ::GetDC(m_hWnd);
                if (hdc != NULL) {
                    CDC* pDC = CDC::FromHandle(hdc);
                    m_dib.SetPalette(pDC, m_palette, pal.palPalEntry);
                    ::ReleaseDC(m_hWnd, hdc);
                }
            } else {
                ::DeleteObject(hPal);
            }
        }
    }
}

// WM_SIZE: keeps the 320 x 240 scene centred in the window (m_clientWidth / m_clientHeight are stored but
// never used).
// 0x00403be0
void CHatcheryView::OnSize(UINT nType, int cx, int cy)
{
    Default();
    m_clientWidth = cx;
    m_originX = (cx - 320) / 2;
    m_clientHeight = cy;
    m_originY = (cy - 240) / 2;
}

// WM_LBUTTONDBLCLK: finds the egg under the mouse (front eggs first, highest number first), plays the
// "hslt" sound and hatches it: HatchEgg updates the egg records, the scene is redrawn, and Creatures is
// sent a CAOS script that creates the egg in the world. Then the Hatchery asks the game to close it.
// 0x00403c30
void CHatcheryView::OnLButtonDblClk(UINT nFlags, CPoint point)
{
    POINT pt;
    pt.x = point.x - m_originX;
    pt.y = point.y - m_originY;

    int egg = 5;
    BOOL found = FALSE;
    for (; egg >= 0; egg--) {
        RECT r;
        r.left = m_eggPos[egg].x;
        r.top = m_eggPos[egg].y;
        r.right = m_eggs[egg].m_width + r.left;
        r.bottom = m_eggs[egg].m_height + r.top;
        if (m_eggPresent[egg] != 0 && PtInRect(&r, pt)) {
            found = TRUE;
            break;
        }
    }

    if (found) {
        // "hslt" (0x746c7368), panned to the egg's position.
        if (g_soundManager != NULL)
            g_soundManager->PlayOrQueue(0x746c7368, 0, 0, m_eggPan[egg]);

        // The script sent to the game (run at once, "inst"):
        //   sys: wtop                      bring the game's window to the front
        //   sys: cmra 2223 724             move the camera to the hatchery area of the world
        //   new: simp eggs 8 <egg*8> 2000 0
        //                                  create a simple object using sprite file "eggs": 8 images starting at
        //                                  image egg*8 (each egg has its own set of 8), on plane 2000, not locked
        //   pose 3                         show its 4th image
        //   setv clas 33882624             classifier 0x02050000: family 2 (simple object), genus 5, species 0;
        //                                  the world's scripts for this classifier (its timer
        //                                  script) do the actual hatching
        //   setv attr 67                   attributes 64 + 2 + 1: creatures can carry it, the hand can pick
        //                                  it up, and it stays inside the room it is in
        //   new: gene tokn mumN tokn dadN obv0
        //                                  make a new genome by crossing over the genome files mumN.gen and
        //                                  dadN.gen (N = egg + 1), storing the child's moniker in OBV0
        //   setv obv1 2 (female) / 1 (male) the sex, read by the egg's hatching script
        //   tick 2400                      start the egg's timer: its timer script runs every 2400 ticks
        //   dde: hatc                      add one to the game's "eggs hatched" score counter
        //   mvto <2408 + egg*40> 870       put the egg on the hatchery floor
        // No "endm" is added here: the game's Macro::SetScript appends ",endm" itself.
        // REVIEW-QUIRK R-HAT-06: the "eggs hatched" score is counted when the egg is put into the world, not when
        // it actually hatches (an egg that is later removed still counts).
        char macro[1024];
        int n = _snprintf(
            macro, sizeof(macro),
            "inst,sys: wtop,sys: cmra 2223 724,new: simp eggs 8 %d 2000 0,"
            "pose 3,setv clas 33882624,setv attr 67,"
            "new: gene tokn mum%d tokn dad%d obv0,setv obv1 %d,"
            "tick 2400,dde: hatc,mvto %d 870",
            egg * 8, 1 + egg, 1 + egg, m_eggGender[egg] != 0 ? 2 : 1, egg * 40 + 2408);
        if (n < 0 || n >= (int)sizeof(macro)) {
            CView::OnLButtonDblClk(nFlags, point);
            return;
        }
        macro[sizeof(macro) - 1] = '\0';

        // Fixed R-HAT-07: for registry / cheat eggs, send the script to the game FIRST and only
        // remove the egg from the registry if the send succeeded, so a failed link cannot lose the egg.
        CHatcheryDoc* pDoc = (CHatcheryDoc*)m_pDocument;
        BOOL hatched = FALSE;
        if (m_privileged || m_eggstra) {
            if (pDoc != NULL && pDoc->SendMacro(macro)) {
                hatched = HatchEgg(egg);
            }
        } else {
            hatched = HatchEgg(egg);
            if (hatched && pDoc != NULL) {
                pDoc->SendMacro(macro);
            }
        }

        m_redrawAll = TRUE;
        if (hatched) {
            if (m_hoverEgg == egg) {
                m_hoverEgg = -1;
            }
            DrawScene();
            if (pDoc != NULL) {
                pDoc->SendQuit();
            }
        } else {
            DrawScene();
        }
    }

    CView::OnLButtonDblClk(nFlags, point);
}

// TRUE if a file exists (CFile::GetStatus succeeds).
// 0x00404170
BOOL CHatcheryView::FileExists(LPCSTR path)
{
    CFileStatus status;
    return CFile::GetStatus(path, status);
}

// Deletes a file; FALSE if MFC reports an error.
// 0x00404190
BOOL CHatcheryView::RemoveFile(LPCSTR path)
{
    TRY
    {
        CFile::Remove(path);
    }
    CATCH(CFileException, e)
    {
        return FALSE;
    }
    END_CATCH

    return TRUE;
}

// Called once the game is connected: decides which eggs are in the hatchery. With the cheat all six are
// present with random sexes. Otherwise they come from the registry; if there are none, the registry is
// reset to "xxxxxx" (so a fresh set is dealt next time) and message 0xef15 is shown.
// 0x00404240
BOOL CHatcheryView::InitEggs()
{
    m_ready = TRUE;
    EnsureSeeded();

    if (m_privileged) {
        for (int i = 0; i < 6; i++) {
            m_eggPresent[i] = TRUE;
            m_eggGender[i] = rand() % 2;
        }
        return TRUE;
    }

    if (!LoadEggstra()) {
        ClearEggstra();
        AfxMessageBox(0xef15, MB_OK, (UINT)-1);
        return FALSE;
    }
    return TRUE;
}

// Copies egg `egg`'s two genome files from the egg disk (a:\eggN\) into the game's Genetics Directory.
// Only reachable through the unreachable disk path of HatchEgg.
// Fixed R-HAT-08: m_mumFile / m_dadFile are zero-initialised in ctor, paths are bounded and checked,
// and CopyFile's boolean return value is checked directly instead of a dead TRY/CATCH.
// 0x004042d0
BOOL CHatcheryView::CopyGenetics(int egg)
{
    if (egg < 0 || egg >= 6) {
        return FALSE;
    }

    char mumName[sizeof(m_mumFile[0]) + 1];
    char dadName[sizeof(m_dadFile[0]) + 1];
    memcpy(mumName, m_mumFile[egg], sizeof(m_mumFile[0]));
    mumName[sizeof(m_mumFile[0])] = '\0';
    memcpy(dadName, m_dadFile[egg], sizeof(m_dadFile[0]));
    dadName[sizeof(m_dadFile[0])] = '\0';
    if (mumName[0] == '\0' || dadName[0] == '\0') {
        return FALSE;
    }

    CRegistryHandler registry;
    if (!registry.Open("Gameware Development", "Creatures 1", "1.0")) {
        return FALSE;
    }

    char directory[MAX_PATH];
    memset(directory, 0, sizeof(directory));
    registry.GetString(TRUE, "Genetics Directory", directory, sizeof(directory), "");
    directory[sizeof(directory) - 1] = '\0';
    if (directory[0] == '\0') {
        return FALSE;
    }

    char mumSource[MAX_PATH];
    char dadSource[MAX_PATH];
    char mumTarget[MAX_PATH];
    char dadTarget[MAX_PATH];
    size_t dirLen = strlen(directory);
    const char* sep = (dirLen > 0 && directory[dirLen - 1] == '\\') ? "" : "\\";

    int n1 = _snprintf(mumSource, sizeof(mumSource), "a:\\egg%d\\%s", 1 + egg, mumName);
    int n2 = _snprintf(dadSource, sizeof(dadSource), "a:\\egg%d\\%s", 1 + egg, dadName);
    int n3 = _snprintf(mumTarget, sizeof(mumTarget), "%s%s%s", directory, sep, mumName);
    int n4 = _snprintf(dadTarget, sizeof(dadTarget), "%s%s%s", directory, sep, dadName);
    if (n1 < 0 || n1 >= (int)sizeof(mumSource) ||
        n2 < 0 || n2 >= (int)sizeof(dadSource) ||
        n3 < 0 || n3 >= (int)sizeof(mumTarget) ||
        n4 < 0 || n4 >= (int)sizeof(dadTarget)) {
        return FALSE;
    }
    mumSource[sizeof(mumSource) - 1] = '\0';
    dadSource[sizeof(dadSource) - 1] = '\0';
    mumTarget[sizeof(mumTarget) - 1] = '\0';
    dadTarget[sizeof(dadTarget) - 1] = '\0';

    if (!CopyFile(mumSource, mumTarget, FALSE)) {
        return FALSE;
    }
    if (!CopyFile(dadSource, dadTarget, FALSE)) {
        return FALSE;
    }

    return TRUE;
}

// Reads the egg set from the registry value "Eggstra" (HKCU ...\Creatures 1\Hatchery\1.0). "xxxxxx" (all
// used) or "empty" (missing; the default) deals a new set: six eggs, exactly three of them female ('1').
// Each of the first six characters then gives one egg: '0' male, '1' female, other no egg. Returns TRUE
// if at least one egg is present.
// 0x004045b0
BOOL CHatcheryView::LoadEggstra()
{
    CRegistryHandler registry;

    if (!registry.OpenUser("Gameware Development", "Creatures 1\\Hatchery", "1.0")) {
        return FALSE;
    }

    char eggs[256];
    memset(eggs, 0, sizeof(eggs));
    registry.GetString(FALSE, "Eggstra", eggs, sizeof(eggs), "empty");
    eggs[sizeof(eggs) - 1] = '\0';

    // Fixed R-HAT-09: ensure rand() is seeded on all paths.
    EnsureSeeded();

    if (_stricmp(eggs, "xxxxxx") == 0 || _stricmp(eggs, "empty") == 0) {
        int count;
        do {
            count = 0;
            for (int i = 0; i < 6; i++) {
                int b = rand() % 2;
                count += b;
                eggs[i] = (char)(b + '0');
            }
        } while (count != 3);
        eggs[6] = '\0';
        registry.SetString(FALSE, "Eggstra", eggs);
    }

    // Fixed R-HAT-10: zero-initialised buffer + verify length >= 6 before reading eggs[0..5].
    BOOL any = FALSE;
    if (strlen(eggs) >= 6) {
        for (int i = 0; i < 6; i++) {
            int c = (unsigned char)eggs[i];
            if (c < '0' || c > '1') {
                m_eggPresent[i] = FALSE;
            } else {
                any = TRUE;
                m_eggGender[i] = c - '0';
                m_eggPresent[i] = TRUE;
            }
        }
    } else {
        for (int i = 0; i < 6; i++) {
            m_eggPresent[i] = FALSE;
        }
    }
    m_eggstra = any;
    return any;
}

// Marks egg `egg` as gone and writes the remaining set back to "Eggstra" ('x' for every empty place).
// 0x00404780
void CHatcheryView::SaveEggstra(int egg)
{
    m_eggPresent[egg] = FALSE;

    CRegistryHandler registry;

    if (registry.OpenUser("Gameware Development", "Creatures 1\\Hatchery", "1.0")) {
        char eggs[7] = "xxxxxx";

        for (int i = 0; i < 6; i++) {
            if (m_eggPresent[i]) {
                eggs[i] = (char)('0' + m_eggGender[i]);
            }
        }

        registry.SetString(FALSE, "Eggstra", eggs);
    }
}

// Marks every egg as used ("xxxxxx"), so that the next start deals a new set.
// 0x00404850
void CHatcheryView::ClearEggstra()
{
    CRegistryHandler registry;

    if (registry.OpenUser("Gameware Development", "Creatures 1\\Hatchery", "1.0")) {
        registry.SetString(FALSE, "Eggstra", "xxxxxx");
    }
}

// Takes egg `egg` out of the hatchery. Cheat: nothing is recorded. Registry eggs: the registry is
// updated. Otherwise the egg disk is used: wait for a:\header.dat (dialog 0x82 asks for the disk), copy
// the genome files to the game, delete them from the disk and remove the egg's folder.
// 0x004048e0
BOOL CHatcheryView::HatchEgg(int egg)
{
    if (egg < 0 || egg >= 6) {
        return FALSE;
    }

    if (m_privileged) {
        m_eggPresent[egg] = FALSE;
        return TRUE;
    }

    if (m_eggstra) {
        SaveEggstra(egg);
        return TRUE;
    }

    // REVIEW-QUIRK R-HAT-11: this disk path can never run. Eggs are only ever present through the cheat or
    // through the registry (which sets m_eggstra), so with m_eggstra FALSE there is no egg to double-click.
    // It is a leftover of a planned "egg disk" feature.
    while (!FileExists("a:\\header.dat")) {
        CDialog dialog(0x82);
        if (dialog.DoModal() == IDCANCEL) {
            return FALSE;
        }
    }

    if (CopyGenetics(egg)) {
        char mumName[sizeof(m_mumFile[0]) + 1];
        char dadName[sizeof(m_dadFile[0]) + 1];
        memcpy(mumName, m_mumFile[egg], sizeof(m_mumFile[0]));
        mumName[sizeof(m_mumFile[0])] = '\0';
        memcpy(dadName, m_dadFile[egg], sizeof(m_dadFile[0]));
        dadName[sizeof(m_dadFile[0])] = '\0';

        char mumFile[MAX_PATH];
        char dadFile[MAX_PATH];
        int n1 = _snprintf(mumFile, sizeof(mumFile), "a:\\egg%d\\%s", 1 + egg, mumName);
        int n2 = _snprintf(dadFile, sizeof(dadFile), "a:\\egg%d\\%s", 1 + egg, dadName);
        if (n1 >= 0 && n1 < (int)sizeof(mumFile) && n2 >= 0 && n2 < (int)sizeof(dadFile)) {
            mumFile[sizeof(mumFile) - 1] = '\0';
            dadFile[sizeof(dadFile) - 1] = '\0';

            if (RemoveFile(mumFile) && RemoveFile(dadFile)) {
                char directory[8] = "a:\\eggx";
                directory[6] = (char)('1' + egg);
                RemoveDirectory(directory);

                m_eggPresent[egg] = FALSE;

                BOOL anyPresent = FALSE;
                for (int i = 0; i < 6; i++) {
                    if (m_eggPresent[i] != FALSE) {
                        anyPresent = TRUE;
                    }
                }
                if (!anyPresent) {
                    ClearEggstra();
                }
                return TRUE;
            }
        }
    }

    // Message 0xef16: the egg could not be taken from the disk.
    AfxMessageBox(0xef16, MB_OK, (UINT)-1);
    return FALSE;
}

// Starts an egg wobbling for 5..9 animation ticks (taken from the clock's seconds).
// 0x00404b60
void CHatcheryView::SetWobble(int egg)
{
    m_wobble[egg] = (int)((DWORD)time(NULL) % 5) + 5;
}

// WM_MOUSEMOVE: finds the egg under the mouse (front eggs first). When the mouse reaches an egg that is not
// already wobbling: start the wobble, play "hegg", and replace the looping egg sound with the male "hmle"
// or female "hfml" loop, panned to the egg. m_hoverEgg tells DrawScene where to draw the gender spinner.
// 0x00404b90
void CHatcheryView::OnMouseMove(UINT nFlags, CPoint point)
{
    int originX = m_originX;
    int originY = m_originY;
    BOOL found = FALSE;
    int egg = 5;
    RECT rc;
    POINT pt;

    do {
        if (egg < 0) {
            break;
        }
        rc.left = m_eggPos[egg].x;
        rc.top = m_eggPos[egg].y;
        rc.right = m_eggs[egg].m_width + rc.left;
        rc.bottom = m_eggs[egg].m_height + rc.top;
        if (m_eggPresent[egg] == 0) {
            egg--;
        } else {
            pt.y = point.y - originY;
            pt.x = point.x - originX;
            if (PtInRect(&rc, pt) == 0) {
                egg--;
            } else {
                found = TRUE;
            }
        }
    } while (!found);

    if (found) {
        m_hoverEgg = egg;
        // The wobble lasts under a second, so keeping the mouse moving over the same egg restarts the wobble and
        // its sounds again and again.
        if (m_wobble[egg] == 0) {
            SetWobble(egg);
            if (g_soundManager != NULL) {
                g_soundManager->PlayOrQueue(0x67676568, 0, 0, m_eggPan[egg]);
                if (m_eggSound != -1) {
                    g_soundManager->Stop(m_eggSound, TRUE);
                }
                if (m_eggGender[egg] == 0) {
                    g_soundManager->Play(0x656c6d68, &m_eggSound, 0, m_eggPan[egg], TRUE);
                } else {
                    g_soundManager->Play(0x6c6d6668, &m_eggSound, 0, m_eggPan[egg], TRUE);
                }
            }
        }
    } else {
        m_hoverEgg = -1;
    }

    CView::OnMouseMove(nFlags, point);
}

// WM_TIMER. The 75 ms animation timer: count down the wobbles, advance the frame, redraw. The one-shot
// connect timer: connect to Creatures through the document ("SFC.OLE"), then load the eggs and repaint.
// Every timer except the connect timer also drives the sound manager (queued sounds, fades).
// 0x00404d10
void CHatcheryView::OnTimer(UINT nIDEvent)
{
    if (m_animTimer != 0 && m_animTimer == nIDEvent) {
        for (int i = 0; i < 6; i++) {
            if (m_wobble[i] != 0) {
                m_eggDirty[i] = TRUE;
                m_wobble[i]--;
            }
        }
        m_frame++;
        m_redrawAll = TRUE;
        DrawScene();
    }
    else if (m_connectTimer != 0 && m_connectTimer == nIDEvent) {
        KillTimer(nIDEvent);
        CHatcheryDoc* pDoc = (CHatcheryDoc*)m_pDocument;
        // If the connection fails (the document shows a message), the eggs are never loaded: the scanner keeps
        // spinning and nothing can be hatched.
        if (pDoc != NULL && !pDoc->Connect("SFC.OLE"))
            return;
        if (!InitEggs())
            return;
        Invalidate(FALSE);
        return;
    }
    if (g_soundManager != NULL)
        g_soundManager->Update();
    Default();
}

// WM_CREATE: starts a 1 ms one-shot timer so the connection to the game is made once the window exists.
// 0x00404db0
int CHatcheryView::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    // Ordinal_3944 (0x00407606) is the MFC40 import CView::OnCreate(LPCREATESTRUCT)
    if (CView::OnCreate(lpCreateStruct) == -1) {
        return -1;
    }
    // Win32 SetTimer (PTR_SetTimer_005daa38) with m_hWnd (CWnd +0x20), id read from +0x44
    // then incremented, 1 ms elapse, no TIMERPROC; result stored at +0x48
    m_connectTimer = ::SetTimer(m_hWnd, m_nextTimerId++, 1, NULL);
    return 0;
}

// Selects and realises the scene's palette in the view's DC (as a background palette if asked), restores
// the old one, and repaints if any colour changed. Returns the number of changed colours.
// 0x00404df0
UINT CHatcheryView::DoRealizePalette(BOOL bForceBackground)
{
    if (m_palette == NULL || m_hWnd == NULL) {
        return 0;
    }
    HDC hdc = ::GetDC(m_hWnd);
    if (hdc == NULL) {
        return 0;
    }
    CDC* pDC = CDC::FromHandle(hdc);
    CPalette* old = pDC->SelectPalette(m_palette, bForceBackground);
    UINT changed = ::RealizePalette(hdc);
    if (old != NULL) {
        pDC->SelectPalette(old, TRUE);
    }
    ::RealizePalette(hdc);
    ::ReleaseDC(m_hWnd, hdc);
    if (changed != 0 || bForceBackground != 0) {
        ::InvalidateRect(m_hWnd, NULL, FALSE);
    }
    m_lastForce = bForceBackground;
    return changed;
}

// WM_PALETTECHANGED: another window changed the system palette; re-realise ours unless it was us.
// 0x00404e80
void CHatcheryView::OnPaletteChanged(CWnd* pFocusWnd)
{
    Default();
    if (pFocusWnd != this) {
        DoRealizePalette(FALSE);
    }
}

// WM_QUERYNEWPALETTE: realise our palette when the window becomes active.
// Fixed R-HAT-12: return whether any colours were realised instead of Default()'s result.
// 0x00404ea0
BOOL CHatcheryView::OnQueryNewPalette()
{
    return DoRealizePalette(FALSE) != 0;
}
