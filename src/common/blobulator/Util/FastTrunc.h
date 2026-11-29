//==== Blobulator. Copyright 2005-2006, Rosware LLC, All rights reserved. ====//
//
// Purpose:
//
//============================================================================//

#ifndef FASTTRUNC_H
#define FASTTRUNC_H

#include <float.h>

#if defined(_M_X64) || defined(__x86_64__) || defined(__GNUC__)

inline int fast_round(float a)
{
    return (int)(a + 0.5f);
}
inline int Trunc2(double a)
{
    return (int)a;
}
inline int Trunc3(float x)
{
    return (int)x;
}
inline int fast_trunc(float x)
{
    return (int)x;
}
#define round_down fast_trunc
inline int round_up(float x)
{
    int i = (int)x;
    return (x > (float)i) ? (i + 1) : i;
}


#elif defined(IS_WINDOWS_PC)

inline int fast_round(register float a)
{
    int i;
    __asm {
        fld   a
        fistp i
    }
    return i;
}

inline int Trunc2(double a) {
    short saved_mode, tmp;
    int x;
    __asm {
        fstcw   saved_mode
        mov     ax, saved_mode
        or ax, 0x0C00
        mov     tmp, ax
        fldcw   tmp
        fld     a
        fistp   x
        fldcw   saved_mode
    }
    return x;
}

inline int Trunc3(float x) {
    x = (x < 0.0) ? x + 0.5f - FLT_EPSILON : x - 0.5f + FLT_EPSILON;
    int i;
    _asm {
        fld x
        fistp i
    }
    return i;
}

inline int fast_trunc(float x) {
    x += -0.5f + FLT_EPSILON;
    int i;
    _asm {
        fld x
        fistp i
    }
    return i;
}
#define round_down fast_trunc
inline int round_up(float x) {
    x += 0.5f + FLT_EPSILON;
    int i;
    _asm {
        fld x
        fistp i
    }
    return i;
}

#elif defined( _PS3 )

#define round_down trunc
inline int round_up(float x)
{
    return (int)(x + 1.0f);
}

#endif

void turnOnTruncMode();
void restoreOldRoundMode();

#endif // FASTTRUNC_H