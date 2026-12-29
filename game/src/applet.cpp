// ---- Overview (plain English) ----
// The "applets" are the separate kit programs (Breeder's Kit, Health Kit, ...) that
// plug into the game. Each one is registered in the registry as "Tool0".."Tool19"
// with the text "OLE name|menu text|status prompt|toolbar image digit". At start-up
// LoadApplets adds each one to the kit menu and the toolbar. Choosing it connects
// to the kit through OLE automation (ConnectApplet); from then on the game sends it
// short event notifications (NotifyApplets, CScore::Notify, ...) such as "a creature
// was born" or "the selected creature changed". An event is a 32-bit number made
// of four bytes (GetAppletEvent). The CAOS command TOOL registers a new kit
// (InstallApplet) and APP: QUIT closes one (CloseApplet).
// Creatures.exe (Creatures 1) OLE applets (reconstruction): loading the applet slots from the registry, connecting one, the applet event code, the notification of every open
// applet and closing one. Declarations: src/display.h (GetAppletEvent, NotifyApplets) and src/mainframe.h (CloseApplet,
// the applet slots of CMainFrame). Free functions only.
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "mainframe.h"
#include "display.h"
#include "registry.h"
#include "sfcapp.h"

// RE_HOOK(AppletDispatch::Notify, 0x00409ae0)
// RE_HOOK(LoadApplets, 0x00414510)
// RE_HOOK(ParseAppletEntry, 0x00414780)
// RE_HOOK(ConnectApplet, 0x00414810)
// RE_HOOK(GetAppletEvent, 0x00414a50)
// RE_HOOK(NotifyApplets, 0x00414a80)
// RE_HOOK(CloseApplet, 0x00414b00)
// RE_HOOK(InstallApplet, 0x004142b0)

// Registry value name template for InstallApplet; the '#' becomes the slot digit.
char g_toolKey[] = "Tool#";  // 0x004393fc

// Sends one notification to a connected kit: calls method number 1 of its OLE
// automation interface with two VARIANT arguments (the event code and a value) and
// returns the kit's TRUE/FALSE answer.
// 0x00409ae0
long AppletDispatch::Notify(AppletArg* event, AppletArg* argument)
{
    long result;
    InvokeHelper(1, DISPATCH_METHOD, VT_BOOL, &result, (const BYTE*)(VTS_PVARIANT VTS_PVARIANT), event, argument);
    return result;
}

// Start-up (called from MyToolBar::Create, and after TOOL): finds the kit menu in
// the main menu by its title (string 0xef28), then for each registry value
// Tool0..Tool19 that can be read and parsed, fills applet slot i, sets toolbar
// button 15 + i to that kit's picture and adds a menu item with command 0x8086 + i.
// FIXED (R-GE-09, QUIRK-9): update g_mainFrame->m_appletCount, read up to 256 bytes,
// zero-initialize entry's non-dispatch fields, and copy only data fields so existing
// live OLE connections are preserved if LoadApplets runs again after InstallApplet.
// 0x00414510
void LoadApplets()
{
    AppletSlot entry;
    CMenu* menu = CMenu::FromHandle(GetMenu(g_mainFrame->m_hWnd));
    if (menu == NULL)
        return;
    CString appletMenu;
    appletMenu.LoadString(0xef28);
    // the main menu's applet submenu is the item named by string 0xef28
    CMenu* applets = NULL;
    int itemCount = GetMenuItemCount(menu->m_hMenu);
    for (int item = 0; item < itemCount; item++) {
        char text[64];
        GetMenuString(menu->m_hMenu, (UINT)item, text, sizeof(text) - 1, MF_BYPOSITION);
        text[sizeof(text) - 1] = '\0';
        if (strcmp(text, appletMenu) == 0) {
            applets = CMenu::FromHandle(GetSubMenu(menu->m_hMenu, item));
            break;
        }
    }
    if (applets == NULL)
        return;
// 20 applet slots (Tool0 .. Tool19).
    int loadedMax = g_mainFrame->m_appletCount;
    for (int i = 0; i < 20; i++) {
        char key[32];
        char value[256];
        int n = _snprintf(key, sizeof(key), "%s%d", "Tool", i);
        if (n < 0 || n >= (int)sizeof(key))
            key[sizeof(key) - 1] = '\0';
        memset(entry.m_name, 0, sizeof(entry.m_name));
        memset(entry.m_menuText, 0, sizeof(entry.m_menuText));
        memset(entry.m_prompt, 0, sizeof(entry.m_prompt));
        entry.m_image = '0';
        entry.m_state = 0;
        value[0] = '\0';
// Reads the value as text, up to 256 bytes, from the user key.
        if (g_registry.Query(FALSE, key, (BYTE*)value, sizeof(value))) {
            value[sizeof(value) - 1] = '\0';
            if (ParseAppletEntry(value, &entry)) {
                AppletSlot* dest = &g_mainFrame->m_applets[i];
                memcpy(dest->m_name, entry.m_name, sizeof(dest->m_name));
                memcpy(dest->m_menuText, entry.m_menuText, sizeof(dest->m_menuText));
                memcpy(dest->m_prompt, entry.m_prompt, sizeof(dest->m_prompt));
                dest->m_image = entry.m_image;
                if (i + 1 > loadedMax)
                    loadedMax = i + 1;
                g_toolBar->SetButtonInfo(i + 15, 0x8086 + i, TBBS_BUTTON, (char)entry.m_image - '0');
                AppendMenu(applets->m_hMenu, MF_STRING, 0x8086 + i, entry.m_menuText);
            }
        }
    }
    if (loadedMax > 20)
        loadedMax = 20;
    g_mainFrame->m_appletCount = loadedMax;
    InvalidateRect(g_toolBar->m_hWnd, NULL, TRUE);
}

// Splits "name|menu text|prompt|image" at the '|' characters into the slot's
// fields (cutting the input string in place). The image field is one digit; adding
// 6 turns '0'..'9' into the character whose code minus '0' is toolbar image 6..15
// (images 0..5 are the game's own buttons).
// FIXED (R-GE-08): limit to 4 fields, bound copies to each field's exact size,
// zero-init non-dispatch fields, and default m_image to '0' if fewer than 4 fields.
// 0x00414780
BOOL ParseAppletEntry(char* text, AppletSlot* entry)
{
    if (text == NULL || entry == NULL)
        return FALSE;

    memset(entry->m_name, 0, sizeof(entry->m_name));
    memset(entry->m_menuText, 0, sizeof(entry->m_menuText));
    memset(entry->m_prompt, 0, sizeof(entry->m_prompt));
    entry->m_image = '0';
    entry->m_state = 0;

    char* fields[3];
    int sizes[3];
    fields[0] = entry->m_name;
    sizes[0] = sizeof(entry->m_name);
    fields[1] = entry->m_menuText;
    sizes[1] = sizeof(entry->m_menuText);
    fields[2] = entry->m_prompt;
    sizes[2] = sizeof(entry->m_prompt);

    int idx = 0;
    while (text != NULL && idx < 4) {
        char* bar = strchr(text, '|');
        if (bar != NULL)
            *bar = '\0';
        if (idx < 3) {
            lstrcpynA(fields[idx], text, sizes[idx]);
        } else if (text[0] != '\0') {
            entry->m_image = (BYTE)text[0];
        }
        idx++;
        if (bar == NULL)
            break;
        text = bar + 1;
    }

    entry->m_image = (BYTE)(entry->m_image + 6);
    return TRUE;
}

// MFC40 CreateDispatch probes IOleObject before asking for IDispatch.
// Releasing the probe makes the bundled kits post WM_CLOSE in OnFinalRelease.
// Ask their local servers for IDispatch directly. Preserve the original
// activation path for third-party applets, including in-process servers.
static BOOL OpenKit(AppletSlot* applet)
{
    static const char* const kits[] = {
        "Hatchery.OLE", "Owner.OLE", "Health.OLE", "Science.OLE", "Sex.OLE",
        "Overview.OLE", "ObjectInjector.OLE", "Score.OLE", "Funeral.OLE"
    };
    for (unsigned i = 0; i < sizeof(kits) / sizeof(kits[0]); ++i) {
        if (lstrcmpiA(applet->m_name, kits[i]) != 0)
            continue;
        static const IID dispatchIID = {0x20400, 0, 0, {0xc0, 0, 0, 0, 0, 0, 0, 0x46}};
        WCHAR progID[sizeof(applet->m_name)];
        CLSID clsid;
        void* dispatch = NULL;
        HRESULT hr = E_INVALIDARG;
        if (MultiByteToWideChar(CP_ACP, 0, kits[i], -1, progID, sizeof(progID) / sizeof(progID[0])))
            hr = CLSIDFromProgID(progID, &clsid);
        if (SUCCEEDED(hr))
            hr = CoCreateInstance(clsid, NULL, CLSCTX_LOCAL_SERVER, dispatchIID, &dispatch);
        if (FAILED(hr)) {
            char message[256];
            _snprintf(message, sizeof(message),
                      "Could not open %s (%s, error 0x%08lX). Check the kit installation.",
                      applet->m_menuText, applet->m_name, (unsigned long)hr);
            message[sizeof(message) - 1] = 0;
            AfxMessageBox(message, MB_ICONEXCLAMATION, 0);
            return FALSE;
        }
        applet->m_dispatch.m_lpDispatch = dispatch;
        applet->m_dispatch.m_bAutoRelease = TRUE;
        return TRUE;
    }

    COleException error;
    if (applet->m_dispatch.CreateDispatch(applet->m_name, &error))
        return TRUE;
    if (!error.ReportError())
        AfxMessageBox("Can not communicate with application", MB_OK, 0);
    return FALSE;
}

// Opens a kit. With program == NULL (the only way the game calls it): connects to
// the kit named in slot `slot` through OLE using its registered name, then
// sends it event 1/3/slot ("you have been opened as slot n"). If that works, counts
// it as open and redraws the toolbar so its button shows as pressed. Returns TRUE
// on success.
// With a program file name instead, it starts that program from the Programs folder
// (folder 7) with ShellExecute and counts it as open without any OLE link.
// FIXED (R-GE-11): release dispatch if Notify returns FALSE so m_lpDispatch and
// m_openApplets stay consistent. Also bounds-check slot and path buffer.
// 0x00414810
int ConnectApplet(const char* program, int unused, int slot)
{
    if (slot < 0 || slot >= 20)
        return FALSE;

    if (program == NULL) {
        AppletSlot* applet = &g_mainFrame->m_applets[slot];
        if (!OpenKit(applet))
            return FALSE;
        AppletArg event = {};
        AppletArg argument = {};
        event.m_value = GetAppletEvent(1, 3, slot, 0);
        argument.m_value = 0;
        event.m_type = VT_I4;
        argument.m_type = VT_I4;
        if (!applet->m_dispatch.Notify(&event, &argument)) {
            applet->m_dispatch.ReleaseDispatch();
            return FALSE;
        }
        g_mainFrame->m_openApplets++;
        InvalidateRect(g_toolBar->m_hWnd, NULL, FALSE);
        return TRUE;
    }
    char directory[128];
    char path[260];
    CFileStatus status;
    g_app->CopyPath(7, directory, FALSE);
    directory[sizeof(directory) - 1] = '\0';
    int n = _snprintf(path, sizeof(path), "%s%s", directory, program);
    if (n < 0 || n >= (int)sizeof(path))
        return FALSE;
    if (!CFile::GetStatus(path, status))
        return FALSE;
    if ((INT_PTR)ShellExecute(g_mainFrame->m_hWnd, NULL, path, "", directory, SW_SHOW) <= 32)
        return FALSE;
    g_mainFrame->m_openApplets++;
    InvalidateRect(g_toolBar->m_hWnd, NULL, FALSE);
    return TRUE;
}

// Packs four small numbers into one event code, one byte each: a in the lowest
// byte, then b, c, d. a is the event class (1 = applet / score events, 2 = world
// events), b the event type.
// 0x00414a50
long GetAppletEvent(int a, int b, int c, int d)
{
    // one byte each, low to high
    return (BYTE)a | ((BYTE)b << 8) | ((BYTE)c << 16) | ((DWORD)(BYTE)d << 24);
}

// Sends the same event code (value argument 0) to every kit that is currently open.
// 0x00414a80
void NotifyApplets(int a, int b, int c, int d)
{
    AppletArg event;
    AppletArg argument;
    event.m_value = GetAppletEvent(a, b, c, d);
    argument.m_value = 0;
    event.m_type = VT_I4;
    argument.m_type = VT_I4;
    for (int i = 0; i < 20; i++) {
        if (g_mainFrame->m_applets[i].m_dispatch.m_lpDispatch != NULL)
            g_mainFrame->m_applets[i].m_dispatch.Notify(&event, &argument);
    }
}

// Closes the kit in slot `slot`: drops the OLE link (releases the kit's automation
// object), counts one fewer open kit and redraws the toolbar.
// FIXED (R-GE-12): range-check slot (0..19) and only decrement m_openApplets when
// the slot is actually open (and m_openApplets > 0).
// 0x00414b00
BOOL CloseApplet(int slot)
{
    if (slot < 0 || slot >= 20)
        return FALSE;
    if (g_mainFrame->m_applets[slot].m_dispatch.m_lpDispatch != NULL) {
        g_mainFrame->m_applets[slot].m_dispatch.ReleaseDispatch();
        if (g_mainFrame->m_openApplets > 0)
            g_mainFrame->m_openApplets--;
        InvalidateRect(g_toolBar->m_hWnd, NULL, FALSE);
    }
    return TRUE;
}

// The CAOS command TOOL: registers a kit permanently. Gives up if 20 kits are
// already registered (registry value NumTools) or one with this name already sits
// in the slots. Otherwise writes the slot record as value "Tool<n>", increases
// NumTools and reloads the kit menu.
// FIXED (R-GE-07, QUIRK-9): format value name as "Tool%d" (works for 10..19 too)
// and write the pipe-delimited "name|menu|prompt|digit" text that LoadApplets reads.
// 0x004142b0
void InstallApplet(char* name, char* a, char* b, int flag)
{
    int count;

    if (name == NULL)
        return;

    g_registry.GetInt(FALSE, "NumTools", &count, 0);
    if (count < 0)
        count = 0;
    if (count >= 20)
        return;

// Duplicate check against the names already loaded into slots 0..count-1.
    for (int i = 0; i < count; i++)
    {
        if (strcmp(g_mainFrame->m_applets[i].m_name, name) == 0)
            return;
    }

    char key[16];
    int n = _snprintf(key, sizeof(key), "Tool%d", count);
    if (n < 0 || n >= (int)sizeof(key))
        key[sizeof(key) - 1] = '\0';

    int digit = flag;
    if (digit < 0)
        digit = 0;
    else if (digit > 9)
        digit = 9;

    char value[256];
    n = _snprintf(value, sizeof(value), "%s|%s|%s|%d",
                  name,
                  (a != NULL) ? a : "",
                  (b != NULL) ? b : "",
                  digit);
    if (n < 0 || n >= (int)sizeof(value))
        value[sizeof(value) - 1] = '\0';

    g_registry.SetString(FALSE, key, value);
    g_registry.SetInt(FALSE, "NumTools", count + 1);
    LoadApplets();
}
