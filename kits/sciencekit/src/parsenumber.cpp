// ---- Overview (plain English) ----
// ParseNumber: reads an unsigned decimal number at the start of a string (see
// parsenumber.h).
//
// ScienceKit.exe (Creatures 1 applet "Science Kit") ParseNumber (reconstruction; queue 6 Sprite, queue groups 4-6 prep 2026-12-13).
// Declaration: src/parsenumber.h. Generated with refs/parsenumber/ref.cpp from one table by archive/match/port_g5_6.py: Health Kit's
// ParseNumber (applets/healthkit refs/strhelpers/ref.cpp, read-only; there Breeder's Kit's verbatim) alone, verbatim; identical
// (masked) to this program's bytes (archive/logs/verify-ported-g4-6.log). A free __cdecl function (hooks.csv's Class column is empty),
// alone in its file 0x004030d0..0x0040310f right after the sound file; Health Kit's eight 16-bit string helpers are not in this
// program.
#include <windows.h>
#include "parsenumber.h"

// RE_HOOK(ParseNumber, 0x004030d0)

// Reads the leading digits of psz as a decimal number and returns it; *length
// receives the number of digits read (0 if psz does not start with a digit,
// in which case the value is 0). No sign, no overflow check.
// 0x004030d0
int __cdecl ParseNumber(LPCSTR psz, int* length)
{
    if (psz == NULL) {
        if (length != NULL)
            *length = 0;
        return 0;
    }
    unsigned int value = 0;
    LPCSTR p = psz;
    while (true) {
        char c = *p;
        if (c < '0' || c > '9')
            break;
        unsigned int digit = (unsigned int)(c - '0');
        if (value <= (0x7fffffffU - digit) / 10U)
            value = value * 10U + digit;
        else
            value = 0x7fffffffU;
        p = p + 1;
    }
    if (length != NULL)
        *length = (int)(p - psz);
    return (int)value;
}
