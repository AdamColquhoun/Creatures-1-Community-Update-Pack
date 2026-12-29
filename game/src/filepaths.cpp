// ---- Overview (plain English) ----
// Builds the file names of the game's data files. Most data files are named after
// a 4-character "moniker" plus an extension, e.g. sprite "A0A0.SPR" or genome
// files in the Genetics folder. A file can live in two places: the main ("machine")
// folder from the registry, or the player's own ("user") copy of the folder;
// IsFileLocal checks the user folder first and MakeFilePath builds the final path.
// LocateFile checks that a file exists and, if allowed, asks for the CD.
// All three return pointers into static buffers, so each call overwrites the last.
// Creatures.exe (Creatures 1) moniker file paths and file lookup (reconstruction).
// Declarations: src/skeleton.h. Free functions only.
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <io.h>
#include "skeleton.h"
#include "sfcapp.h"
#include "registry.h"

// RE_HOOK(IsFileLocal, 0x00411a10)
// RE_HOOK(MakeFilePath, 0x00411b30)
// RE_HOOK(LocateFile, 0x00411bc0)

// The template file names: the 4 '#' are replaced by the moniker's bytes, and the
// 3 letters after the '.' by the extension.
char g_localFileName[] = "####.SPR";  // 0x00439180 IsFileLocal's file name: moniker bytes, '.', extension
char g_fileName[] = "####.SPR";       // 0x00439190 MakeFilePath's
// FIXED (QUIRK-4): widened static path buffers from 128 to 260 bytes (MAX_PATH)
// and replaced unbounded strcpy/strcat with bounded lstrcpynA / _snprintf.
char g_filePath[260];                 // 0x0043bf10 MakeFilePath's result
char g_localFilePath[260];            // 0x0043bf90 IsFileLocal's path
char g_localTestPath[260];            // 0x0043c010 IsFileLocal's probe of the local directory
char g_locatedPath[260];              // 0x0043c130 LocateFile's result

// Returns TRUE if the file for this moniker and extension exists in the user's copy
// of folder number dir (see SFCApp::m_paths: 0 main, 1 sound, ... 4 images,
// 5 genetics, 6 body data, 7 programs). dir = -1 means "no folder". The caller
// passes the result on to MakeFilePath to pick the folder. Only probes when flag is TRUE.
// 0x00411a10
BOOL IsFileLocal(DWORD moniker, const char* ext, int dir, BOOL flag)
{
    int i;

// The moniker is a DWORD holding 4 characters; copy them in memory order.
    for (i = 0; i < 4; i++) {
        g_localFileName[i] = ((char*)&moniker)[i];
    }
// Overwrite "SPR" with the 3-letter extension (position 5 = after "####.").
    for (i = 0; i < 3; i++) {
        g_localFileName[5 + i] = (ext != NULL) ? ext[i] : '\0';
        if (ext == NULL || ext[i] == '\0')
            break;
    }

    if (dir == -1) {
        g_localFilePath[0] = 0;
    } else {
        g_app->CopyPath(dir, g_localFilePath, flag);
        g_localFilePath[sizeof(g_localFilePath) - 1] = '\0';
// flag TRUE: CopyPath gave the user folder; try opening the file there.
        if (flag) {
            int n = _snprintf(g_localTestPath, sizeof(g_localTestPath), "%s%s", g_localFilePath, g_localFileName);
            if (n < 0 || n >= (int)sizeof(g_localTestPath))
                g_localTestPath[sizeof(g_localTestPath) - 1] = '\0';
            int handle = _open(g_localTestPath, 0);  // 0 = _O_RDONLY
            if (handle != -1) {
                _close(handle);
                return TRUE;
            }
        }
    }

// REVIEW-QUIRK R-GE-02: g_localFilePath is completed here but nothing ever reads
// it; only the TRUE/FALSE result is used. (On the TRUE path it is left without
// the file name.) Dead work, harmless.
    size_t len = strlen(g_localFilePath);
    if (len < sizeof(g_localFilePath) - 1)
        lstrcpynA(g_localFilePath + len, g_localFileName, (int)(sizeof(g_localFilePath) - len));
    return FALSE;
}

// Returns "<folder>\<moniker>.<ext>" for folder number dir; flag TRUE picks the
// user's copy of the folder, FALSE the main one; dir = -1 gives just the file name.
// Result is the static g_filePath (260 bytes).
// 0x00411b30
char* MakeFilePath(DWORD moniker, const char* ext, int dir, BOOL flag)
{
    int i;
    for (i = 0; i < 4; i++)
        g_fileName[i] = ((char*)&moniker)[i];
    for (i = 0; i < 3; i++) {
        g_fileName[5 + i] = (ext != NULL) ? ext[i] : '\0';
        if (ext == NULL || ext[i] == '\0')
            break;
    }
    if (dir == -1) {
        g_filePath[0] = 0;
    } else {
        g_app->CopyPath(dir, g_filePath, flag);
        g_filePath[sizeof(g_filePath) - 1] = '\0';
    }
    size_t len = strlen(g_filePath);
    if (len < sizeof(g_filePath) - 1)
        lstrcpynA(g_filePath + len, g_fileName, (int)(sizeof(g_filePath) - len));
    return g_filePath;
}

// Returns path if the file exists. Otherwise, unless quiet, it asks the player to
// insert the CD: it waits (Retry/Cancel box 0xef14) until "<CD drive>\Genetics"
// exists, then tries the same path with the drive letter replaced by the CD's.
// Returns NULL if the file can't be found.
// REVIEW-QUIRK R-GE-03: the only callers (skeleton.cpp) pass quiet = TRUE, so the
// whole "insert the CD" part below is dead code in this build.
// 0x00411bc0
char* LocateFile(const char* path, BOOL quiet)
{
    char drive[64];
    CFileStatus status;

    if (path == NULL)
        return NULL;

    lstrcpynA(g_locatedPath, path, sizeof(g_locatedPath));
    if (CFile::GetStatus(g_locatedPath, status))
        return g_locatedPath;

    if (quiet)
        return NULL;

// The CD drive letter from the registry, "D:" if not set.
    drive[0] = '\0';
    g_registry.GetString(TRUE, "CD Drive", drive, 32, "D:");
    drive[31] = '\0';
    size_t driveLen = strlen(drive);
    if (driveLen < sizeof(drive) - 1 && (driveLen == 0 || drive[driveLen - 1] != '\\')) {
        drive[driveLen] = '\\';
        drive[driveLen + 1] = '\0';
    }
    int n = _snprintf(g_locatedPath, sizeof(g_locatedPath), "%sGenetics", drive);
    if (n < 0 || n >= (int)sizeof(g_locatedPath))
        g_locatedPath[sizeof(g_locatedPath) - 1] = '\0';

    while (!CFile::GetStatus(g_locatedPath, status)) {
        if (AfxMessageBox(0xef14, MB_RETRYCANCEL | MB_ICONEXCLAMATION, (UINT)-1) == IDCANCEL)
            return NULL;
    }

// Assumes an absolute path "X:\..." and drops its first 3 characters, so the rest
// of the path is looked up from the root of the CD.
    if (path[0] != '\0' && path[1] == ':' && path[2] == '\\')
        path += 3;
    n = _snprintf(g_locatedPath, sizeof(g_locatedPath), "%s%s", drive, path);
    if (n < 0 || n >= (int)sizeof(g_locatedPath))
        g_locatedPath[sizeof(g_locatedPath) - 1] = '\0';

    if (!CFile::GetStatus(g_locatedPath, status))
        return NULL;

    return g_locatedPath;
}
