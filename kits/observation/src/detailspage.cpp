// ---- Overview (plain English) ----
// CDetailsPage is the creature list, the heart of the Observation Kit. Every 3 seconds (timer 5) it
// asks the game for the status of every creature with the CAOS script "inst,dde: getb ovvd,endm",
// sent through a mode-1 macro holder (run at once, reply written into the sheet's text buffer). The
// game's reply (Creature::GetStatusText for each creature) is records separated by '&', each with ten
// '|'-separated fields: name | moniker | sex (1 = male) | age h:mm | pregnancy ("N/A" for males,
// "No", or the stage 1..8) | life force ("57%", or the "dead" text) | medical text | room | x | y.
// ReadCreatures keeps the first eight fields of at most 13 creatures; RefreshList matches them to the
// list rows by moniker (the hidden column 1), updates or inserts rows, deletes rows of creatures that
// are gone, sets each row's icon and shows the optional alert boxes (pregnancy, birth, life force
// below the warn level). The alerts are remembered per list row (13 slots).
// observation.exe (Creatures 1 applet "Observation Kit") creature list page CDetailsPage (reconstruction; ticks 11-12 scaffold (queue 11 /
// 12): every hooked member starts as the placeholder body, the reference bodies are in refs/detailspage/ref.cpp). Class declaration:
// src/detailspage.h (with the record struct CCreatureInfo and its inline constructor); the sheet it asks: src/overviewsheet.h; the options
// it reads: src/optionspage.h; the alert box: src/alertdlg.h (CAlertDlg). IMPLEMENT_DYNCREATE(CDetailsPage, CPropertyPage) and its message
// map written out (MFC 4.0, _AFXDLL). Compiler-generated or inline code, not reconstructed as source: 0x004050e0 _GetBaseClass and
// 0x00405570 _GetBaseMessageMap (the static functions below), 0x004050f0 / 0x00405100 the AFX_CLASSINIT initializer (static object
// 0x0040a504), 0x004053a0 the scalar deleting destructor, CCreatureInfo's inline constructor 0x00405270 and implicit destructor 0x004053c0
// (with their ~CString funclets), the EH funclets of CreateObject (0x004050d5), the constructor (0x00405213 .. 0x0040525f), the destructor
// (0x00405503 .. 0x00405541), ReadCreatures (0x004057c0 / 0x004057d2), NextToken (0x00405903), OnInitDialog (0x00405ae0, the titles'
// eh vector destructor) and RefreshList (0x00406495 .. 0x00406550: its CString locals, the by-value CAlertDlg texts and the three
// CAlertDlg locals), and the inline CListCtrl scalar deleting destructor 0x004065c0. The inline MFC used: the CListCtrl() constructor,
// CListCtrl::GetItemCount / SetImageList / InsertColumn / InsertItem / SetItem(LV_ITEM*) / DeleteItem (SendMessageA), CWnd::SetTimer /
// KillTimer, CWnd::OnTimer / CPropertyPage::OnDestroy (= CWnd::Default()), CString == / != (_mbscmp), CString::operator[] / GetLength.
#include <windows.h>
#include <mbstring.h>
#include <stdlib.h>
#include <string.h>
#include "detailspage.h"
#include "overviewsheet.h"
#include "optionspage.h"
#include "alertdlg.h"

// Re-entrancy guard for RefreshList / poll timer when an alert DoModal() runs a message loop (R-OBS-12).
static BOOL s_inRefresh = FALSE;

// Returns positive stage number if s is an all-ASCII-digit positive integer (e.g. "1".."8"), else 0 (R-OBS-10).
static int ParsePregnancyStage(const CString& s)
{
    int len = s.GetLength();
    if (len <= 0)
        return 0;
    for (int i = 0; i < len; i++) {
        char c = s[i];
        if (c < '0' || c > '9')
            return 0;
    }
    int stage = atoi(s);
    return stage > 0 ? stage : 0;
}

// Parses "<digits>%" life-force text; returns FALSE for dead / non-numeric text (R-OBS-09).
static BOOL ParseLifeForce(const CString& s, int* outLife)
{
    int len = s.GetLength();
    if (len < 2 || s[len - 1] != '%')
        return FALSE;
    for (int i = 0; i < len - 1; i++) {
        char c = s[i];
        if (c < '0' || c > '9')
            return FALSE;
    }
    *outLife = atoi(s.Left(len - 1));
    return TRUE;
}

// RE_CLASS(CDetailsPage)
// RE_HOOK(CreateObject, 0x00405070)
// RE_HOOK(GetRuntimeClass, 0x00405110)
// RE_HOOK(CDetailsPage, 0x00405120)
// RE_HOOK(~CDetailsPage, 0x004054a0)
// RE_HOOK(DoDataExchange, 0x00405550)
// RE_HOOK(GetMessageMap, 0x00405580)
// RE_HOOK(OnTimer, 0x00405590)
// RE_HOOK(ReadCreatures, 0x004055f0)
// RE_HOOK(Setup, 0x004057e0)
// RE_HOOK(LoadRequest, 0x00405810)
// RE_HOOK(NextToken, 0x00405860)
// RE_HOOK(OnInitDialog, 0x00405920)
// RE_HOOK(RefreshList, 0x00405b00)
// RE_HOOK(OnDestroy, 0x00406560)
// RE_HOOK(TogglePause, 0x004065a0)

// MFC plumbing: run-time class record (IMPLEMENT_DYNCREATE) and the message map (timer, destroy).
static CRuntimeClass* __stdcall CDetailsPage_GetBaseClass()  // 0x004050e0
{
    return RUNTIME_CLASS(CPropertyPage);  // MFC40 data ordinal 1662 (inferred)
}

const CRuntimeClass CDetailsPage::classCDetailsPage = {
    "CDetailsPage", sizeof(CDetailsPage), 0xFFFF, &CDetailsPage::CreateObject, &CDetailsPage_GetBaseClass, NULL};
static const AFX_CLASSINIT _init_CDetailsPage(RUNTIME_CLASS(CDetailsPage));  // 0x0040a504

static const AFX_MSGMAP* __stdcall CDetailsPage_GetBaseMessageMap()  // 0x00405570
{
    return &CPropertyPage::messageMap;  // MFC40 data ordinal 3745 (inferred)
}

// 0x00408b48: ON_WM_TIMER, ON_WM_DESTROY
static const AFX_MSGMAP_ENTRY CDetailsPage_messageEntries[] = {
    {WM_TIMER, 0, 0, 0, AfxSig_vw, (AFX_PMSG)(void (CCmdTarget::*)(UINT))&CDetailsPage::OnTimer},
    {WM_DESTROY, 0, 0, 0, AfxSig_vv, (AFX_PMSG)(void (CCmdTarget::*)())&CDetailsPage::OnDestroy},
    {0, 0, 0, 0, AfxSig_end, (AFX_PMSG)0}};
const AFX_MSGMAP CDetailsPage::messageMap = {&CDetailsPage_GetBaseMessageMap, CDetailsPage_messageEntries};

// Factory function used by MFC (DYNCREATE).
// 0x00405070
CObject* __stdcall CDetailsPage::CreateObject()
{
    return new CDetailsPage;
}

// MFC run-time type information: says "I am a CDetailsPage".
// 0x00405110
CRuntimeClass* CDetailsPage::GetRuntimeClass() const
{
    return (CRuntimeClass*)&CDetailsPage::classCDetailsPage;
}

// Constructor: no holder yet, no creatures, every row's near-death warning armed, no pregnancy / birth
// alert given yet, 30 s re-arm delay, row timers numbered from 10.
// 0x00405120
CDetailsPage::CDetailsPage() : CPropertyPage(CDetailsPage::IDD)
{
    m_macro = 0;
    m_scriptLoaded = FALSE;
    memset(&m_column, 0, sizeof(m_column));
    memset(&m_item, 0, sizeof(m_item));
    m_count = 0;
    m_nearDeathResult = 0;
    for (int i = 0; i < 13; i++) {
        m_rowTimer[i] = 0;
        m_nearDeathArmed[i] = TRUE;
        m_birthAlerted[i] = FALSE;
        m_pregnancyAlerted[i] = FALSE;
    }
    m_rearmDelay = 30000;
    m_nextTimerId = 10;
    m_sheet = NULL;
    m_options = NULL;
    m_paused = FALSE;
}

// Destructor: nothing to free (the game frees the macro holder when the link goes).
// 0x004054a0
CDetailsPage::~CDetailsPage()
{
}

// Connects the list control (0x3e9) to m_list.
// 0x00405550
void CDetailsPage::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX, 0x3e9, m_list);
}

// Returns the message table.
// 0x00405580
const AFX_MSGMAP* CDetailsPage::GetMessageMap() const
{
    return &CDetailsPage::messageMap;
}

// WM_TIMER: unless the list is frozen (paused), re-reads the creatures and refreshes the list, then,
// if this was one of the per-row re-arm timers, stops it and re-arms that row's near-death warning.
// 0x00405590
void CDetailsPage::OnTimer(UINT nIDEvent)
{
    // Always process per-row re-arm timers, even while paused (R-OBS-17).
    if (nIDEvent != 0 && nIDEvent != 5) {
        for (int i = 0; i < 13; i++) {
            if (m_rowTimer[i] != 0 && nIDEvent == m_rowTimer[i]) {
                if (m_hWnd != NULL)
                    ::KillTimer(m_hWnd, m_rowTimer[i]);
                m_rowTimer[i] = 0;
                m_nearDeathArmed[i] = TRUE;
            }
        }
        CPropertyPage::OnTimer(nIDEvent);
        return;
    }

    // Only timer 5 triggers a poll, and never re-enter while an alert DoModal() is open (R-OBS-12, R-OBS-17).
    if (nIDEvent == 5 && !m_paused && !s_inRefresh) {
        if (ReadCreatures()) {
            RefreshList();
        }
    }
    CPropertyPage::OnTimer(nIDEvent);
}

// Asks the game for every creature's status and splits the reply into m_creatures (at most 13).
// Reuses the mode-1 macro holder across polls and leaves the existing list intact on transient
// link/script failures (R-OBS-18).
// 0x004055f0
BOOL CDetailsPage::ReadCreatures()
{
    if (m_sheet == NULL || m_sheet->m_closing || m_sheet->m_buffer == NULL)
        return FALSE;

    // Reuse the macro holder when possible; recreate once if loading fails (e.g. stale handle).
    if (m_macro == 0) {
        m_macro = m_sheet->InitMacro(1, 0);
        if (!m_macro)
            return FALSE;
    }

    if (!LoadRequest("inst,dde: getb ovvd,endm")) {
        m_macro = m_sheet->InitMacro(1, m_macro);
        if (!m_macro || !LoadRequest("inst,dde: getb ovvd,endm"))
            return FALSE;
    }

    if (!m_sheet->RequestReply(m_macro) || m_sheet->m_buffer == NULL)
        return FALSE;

    LPCSTR reply = m_sheet->m_buffer;
    CString data(reply);
    CString token;
    BOOL done = (data == "");
    int count = 0;
    // R-OBS-13: fixed layout holds at most 13 creature records (m_creatures[13]).
    while (!done && count < 13) {
        NextToken(data, token, '&');
        if (token != "") {
            NextToken(token, m_creatures[count].m_name, '|');
            NextToken(token, m_creatures[count].m_moniker, '|');
            NextToken(token, m_creatures[count].m_sex, '|');
            NextToken(token, m_creatures[count].m_age, '|');
            NextToken(token, m_creatures[count].m_pregnancy, '|');
            NextToken(token, m_creatures[count].m_lifeForce, '|');
            NextToken(token, m_creatures[count].m_medical, '|');
            // m_extra gets the room number. NextToken stops at the next '|', so the x and y fields that follow
            // are dropped.
            NextToken(token, m_creatures[count].m_extra, '|');
            count++;
        }
        if (data == "")
            done = TRUE;
    }
    m_count = count;
    return TRUE;
}

// Called by OpenLink: remembers the sheet and the options page, and starts frozen if the game is
// paused.
// 0x004057e0
void CDetailsPage::Setup(COverviewSheet* sheet, COptionsPage* options)
{
    m_options = options;
    m_sheet = sheet;
    m_paused = (sheet != NULL) ? sheet->IsPaused() : FALSE;
}

// Loads the script into the current holder (through the sheet). FALSE if there is no holder or no
// script.
// 0x00405810
BOOL CDetailsPage::LoadRequest(LPCSTR script)
{
    if (!m_sheet || !m_macro || !script) {
        m_scriptLoaded = FALSE;
        return FALSE;
    }
    m_scriptLoaded = m_sheet->LoadScript(m_macro, script);
    return m_scriptLoaded;
}

// Cuts the text up to the first 'separator' off the front of 'source' into 'token' (the separator is
// dropped). Without a separator the whole rest becomes the token and source is emptied.
// 0x00405860
void CDetailsPage::NextToken(CString& source, CString& token, char separator)
{
    token.Empty();
    int pos = source.Find(separator);
    if (pos == -1) {
        token = source;
        source.Empty();
        return;
    }
    token = source.Left(pos);
    source = source.Right(source.GetLength() - pos - 1);
}

// Page start-up: the row icons (bitmap 0x8e: normal, birth, near death, pregnant), the seven column
// titles and widths (column 1, the moniker, has width 0: a hidden key), a first read and the 3 s
// poll timer.
// 0x00405920
BOOL CDetailsPage::OnInitDialog()
{
    CPropertyPage::OnInitDialog();
    m_paused = (m_sheet != NULL) ? m_sheet->IsPaused() : FALSE;
    m_imageList.Create(0x8e, 16, 1, RGB(255, 255, 255));

    if (m_imageList.m_hImageList != NULL && m_list.m_hWnd != NULL) {
        LPARAM hImageList = (LPARAM)m_imageList.m_hImageList;
        CImageList::FromHandle((HIMAGELIST)::SendMessage(m_list.m_hWnd, LVM_SETIMAGELIST, LVSIL_SMALL, hImageList));
    }

    m_column.fmt = LVCFMT_LEFT;
    m_column.mask = LVCF_FMT | LVCF_WIDTH | LVCF_TEXT | LVCF_SUBITEM;

    CString titles[7];
    titles[0].LoadString(0x68);
    titles[1].LoadString(0x6d);
    titles[2].LoadString(0x6e);
    titles[3].LoadString(0x69);
    titles[4].LoadString(0x6a);
    titles[5].LoadString(0x6b);
    titles[6].LoadString(0x6c);

    int widths[7] = { 85, 0, 30, 40, 55, 60, 55 };
    for (int i = 0; i < 7; i++) {
        m_column.cx = widths[i];
        m_column.iSubItem = i;
        char titleBuf[128];
        lstrcpynA(titleBuf, (LPCSTR)titles[i], sizeof(titleBuf));
        m_column.pszText = titleBuf;
        ::SendMessage(m_list.m_hWnd, LVM_INSERTCOLUMN, i, (LPARAM)&m_column);
    }

    m_item.mask = LVIF_TEXT | LVIF_IMAGE;
    m_item.iSubItem = 0;
    if (ReadCreatures()) {
        RefreshList();
    }
    SetTimer(5, 3000, NULL);
    return TRUE;
}

// Brings the list in line with m_creatures: deletes vanished rows (backwards, shifting per-row
// alert state), updates rows whose moniker matches m_creatures[r], inserts new rows from
// m_creatures[r] (never past 13 rows), picks each row's icon, and shows queued alert boxes after
// the list update completes (with re-entrancy guarded).
// 0x00405b00
void CDetailsPage::RefreshList()
{
    if (s_inRefresh || m_options == NULL || m_list.m_hWnd == NULL)
        return;

    s_inRefresh = TRUE;

    // Step 1: Delete rows for creatures no longer in m_creatures, iterating backwards and shifting
    // per-row alert state / timers so they stay aligned with the remaining creatures (R-OBS-11).
    for (int item = m_list.GetItemCount() - 1; item >= 0; item--) {
        BOOL known = FALSE;
        CString rowMoniker = m_list.GetItemText(item, 1);
        for (int r = 0; r < m_count && r < 13; r++) {
            if (m_creatures[r].m_moniker == rowMoniker) {
                known = TRUE;
                break;
            }
        }
        if (!known) {
            if (item >= 0 && item < 13) {
                if (m_rowTimer[item] != 0 && m_hWnd != NULL)
                    ::KillTimer(m_hWnd, m_rowTimer[item]);
                for (int j = item; j < 12; j++) {
                    m_rowTimer[j] = m_rowTimer[j + 1];
                    m_nearDeathArmed[j] = m_nearDeathArmed[j + 1];
                    m_pregnancyAlerted[j] = m_pregnancyAlerted[j + 1];
                    m_birthAlerted[j] = m_birthAlerted[j + 1];
                }
                m_rowTimer[12] = 0;
                m_nearDeathArmed[12] = TRUE;
                m_pregnancyAlerted[12] = FALSE;
                m_birthAlerted[12] = FALSE;
            }
            m_list.DeleteItem(item);
        }
    }

    // Queue alerts to display after list mutations finish (R-OBS-12).
    int alertKind[39];
    int alertRecord[39];
    int alertCount = 0;

    // Step 2: Update matching rows and insert new rows using m_creatures[r] (R-OBS-01).
    int limit = (m_count < 13) ? m_count : 13;
    for (int r = 0; r < limit; r++) {
        CCreatureInfo& info = m_creatures[r];
        int row = -1;
        int curCount = m_list.GetItemCount();
        for (int item = 0; item < curCount; item++) {
            if (info.m_moniker == m_list.GetItemText(item, 1)) {
                row = item;
                break;
            }
        }

        if (row < 0) {
            row = curCount;
            if (row >= 13)
                continue;

            if (m_rowTimer[row] != 0 && m_hWnd != NULL)
                ::KillTimer(m_hWnd, m_rowTimer[row]);
            m_rowTimer[row] = 0;
            m_nearDeathArmed[row] = TRUE;
            m_pregnancyAlerted[row] = FALSE;
            m_birthAlerted[row] = FALSE;

            m_item.mask = LVIF_TEXT | LVIF_IMAGE;
            m_item.iSubItem = 0;
            m_item.iItem = row;
            m_item.iImage = 0;
            char nameBuf[128];
            lstrcpynA(nameBuf, (LPCSTR)info.m_name, sizeof(nameBuf));
            m_item.pszText = nameBuf;
            m_list.InsertItem(&m_item);
            m_list.SetItem(row, 1, LVIF_TEXT, info.m_moniker, 0, 0, 0, 0);
        } else {
            m_list.SetItem(row, 0, LVIF_TEXT, info.m_name, 0, 0, 0, 0);
        }

        CString sex;
        if (info.m_sex == "1")
            sex.LoadString(0x77);
        else
            sex.LoadString(0x78);
        m_list.SetItem(row, 2, LVIF_TEXT, sex, 0, 0, 0, 0);
        m_list.SetItem(row, 3, LVIF_TEXT, info.m_age, 0, 0, 0, 0);
        m_list.SetItem(row, 4, LVIF_TEXT, info.m_pregnancy, 0, 0, 0, 0);
        m_list.SetItem(row, 5, LVIF_TEXT, info.m_lifeForce, 0, 0, 0, 0);
        m_list.SetItem(row, 6, LVIF_TEXT, info.m_medical, 0, 0, 0, 0);

        m_item.iItem = row;
        m_item.iSubItem = 0;
        m_item.iImage = 0;

        int life = 0;
        BOOL isNumericLife = ParseLifeForce(info.m_lifeForce, &life);
        int pregStage = ParsePregnancyStage(info.m_pregnancy);

        // Reset pregnancy / birth flags outside the AlertOnPregnancy check so birth alerts reset
        // even when pregnancy alerts are off or stage "2" was skipped (R-OBS-14).
        if (row >= 0 && row < 13 && (pregStage == 0 || (pregStage >= 2 && pregStage <= 6))) {
            m_pregnancyAlerted[row] = FALSE;
            m_birthAlerted[row] = FALSE;
        }

        if (m_options->GetAlertOnPregnancy() && pregStage > 0) {
            if (m_options->GetMessageBox() && pregStage == 1 && row >= 0 && row < 13 && !m_pregnancyAlerted[row]) {
                m_pregnancyAlerted[row] = TRUE;
                if (alertCount < 39) {
                    alertKind[alertCount] = 0;
                    alertRecord[alertCount] = r;
                    alertCount++;
                }
            }
            m_item.iImage = 3;
        }

        if (m_options->GetAlertOnBirth() && (pregStage == 7 || pregStage == 8)) {
            if (m_options->GetMessageBox() && row >= 0 && row < 13 && !m_birthAlerted[row]) {
                m_birthAlerted[row] = TRUE;
                if (alertCount < 39) {
                    alertKind[alertCount] = 1;
                    alertRecord[alertCount] = r;
                    alertCount++;
                }
            }
            m_item.iImage = 1;
        }

        // Near death: only for numeric "<n>%" life force (never dead text, R-OBS-09).
        if (isNumericLife && m_options->GetAlertNearDeath() && m_options->GetWarnLevel() > life) {
            if (m_options->GetMessageBox() && row >= 0 && row < 13 && m_nearDeathArmed[row] && m_nearDeathResult != -1) {
                UINT timerId = m_nextTimerId++;
                if (m_nextTimerId < 10 || m_nextTimerId > 0x7FFFFFFFU)
                    m_nextTimerId = 10;
                while (timerId == 0 || timerId == 5) {
                    timerId = m_nextTimerId++;
                    if (m_nextTimerId < 10 || m_nextTimerId > 0x7FFFFFFFU)
                        m_nextTimerId = 10;
                }
                for (int t = 0; t < 13; t++) {
                    if (m_rowTimer[t] == timerId) {
                        timerId = m_nextTimerId++;
                        if (m_nextTimerId < 10 || m_nextTimerId > 0x7FFFFFFFU)
                            m_nextTimerId = 10;
                        t = -1;
                    }
                }
                m_rowTimer[row] = timerId;
                if (m_hWnd != NULL)
                    SetTimer(m_rowTimer[row], m_rearmDelay, NULL);
                m_nearDeathArmed[row] = FALSE;
                if (alertCount < 39) {
                    alertKind[alertCount] = 2;
                    alertRecord[alertCount] = r;
                    alertCount++;
                }
            }
            m_item.iImage = 2;
        }

        // Apply the chosen icon (0 normal, 1 birth, 2 near death, 3 pregnant; the later tests win).
        m_item.mask = LVIF_IMAGE;
        m_list.SetItem(&m_item);
    }

    // Step 3: Show any queued alert dialogs with the list already consistent.
    for (int a = 0; a < alertCount; a++) {
        if (m_sheet == NULL || m_sheet->m_closing)
            break;
        CString text;
        int kind = alertKind[a];
        if (kind == 0)
            text.LoadString(0x6f);
        else if (kind == 1)
            text.LoadString(0x70);
        else
            text.LoadString(0x71);
        CString message = m_creatures[alertRecord[a]].m_name + text;
        CAlertDlg dlg(message, kind);
        if (kind == 2) {
            m_nearDeathResult = -1;
            m_nearDeathResult = dlg.DoModal();
        } else {
            dlg.DoModal();
        }
    }

    s_inRefresh = FALSE;
}

// WM_DESTROY: stops the poll timer, any running re-arm timers, and frees the macro holder if the
// link is still live.
// 0x00406560
void CDetailsPage::OnDestroy()
{
    if (m_hWnd != NULL) {
        KillTimer(5);
        for (int i = 0; i < 13; i++) {
            if (m_rowTimer[i] != 0) {
                KillTimer(m_rowTimer[i]);
                m_rowTimer[i] = 0;
            }
        }
    }
    if (m_macro != 0 && m_sheet != NULL && !m_sheet->m_closing && m_sheet->m_sfc.m_lpDispatch != NULL) {
        m_sheet->FreeMacro(m_macro);
    }
    m_macro = 0;
    CPropertyPage::OnDestroy();
}

// Flips the frozen state (called by COverviewSheet::OnPauseChange).
// 0x004065a0
void CDetailsPage::TogglePause()
{
    m_paused = !m_paused;
}
