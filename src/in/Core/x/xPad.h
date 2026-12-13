#ifndef XPAD_H
#define XPAD_H

#include "iPad.h"
#include "xMath2.h"

#define k_XPAD_MAX 4
// GUESSED NAMES
#define k_XPAD_BUTTON_MAX 22
#define k_XPAD_ANALOG_MAX 2

// xPad::on
#define k_XPAD_A 0x10000
#define k_XPAD_B 0x20000
#define k_XPAD_C 0x40000
#define k_XPAD_D 0x80000
#define k_XPAD_E 0x100000
#define k_XPAD_F 0x200000
#define k_XPAD_L1 0x100
#define k_XPAD_L2 0x200
#define k_XPAD_L3 0x400
#define k_XPAD_R1 0x1000
#define k_XPAD_R2 0x2000
#define k_XPAD_R3 0x4000
#define k_XPAD_SELECT 0x2
#define k_XPAD_START 0x1
#define k_XPAD_UP 0x10
#define k_XPAD_DOWN 0x40
#define k_XPAD_RIGHT 0x20
#define k_XPAD_LEFT 0x80
#if IN_JUL19
#define k_XPAD_ANY 0x3f3303 // GUESSED NAME
#else
#define k_XPAD_ANY 0x3f77f3 // GUESSED NAME
#endif

typedef struct _tagPadAnalog
{
    S8 x;
    S8 y;
} PadAnalog; // GUESSED NAME

typedef enum _tagPadState
{
    ePad_Disabled,
    ePad_DisabledError,
    ePad_Enabled,
    ePad_Missing,
    ePad_Total
} PadState; // GUESSED NAME

typedef struct _tagxPad
{
    struct analog_data
    {
        xVec2 offset;
        xVec2 dir;
        F32 mag;
        F32 ang;
    };

    U8 value[k_XPAD_BUTTON_MAX];
    U8 last_value[k_XPAD_BUTTON_MAX];
    U32 on;
    U32 pressed;
    U32 released;
    PadAnalog analog1;
    PadAnalog analog2;
    PadState state;
    U32 flags;
    S16 port;
    S16 slot;
    iPad context;
    F32 al2d_timer;
    F32 ar2d_timer;
    F32 d_timer;
    F32 up_tmr[k_XPAD_BUTTON_MAX];
    F32 down_tmr[k_XPAD_BUTTON_MAX];
    analog_data analog[k_XPAD_ANALOG_MAX];
} xPad; // GUESSED NAME

extern xPad mPad[k_XPAD_MAX];
extern xPad* gDebugPad;

S32 xPadInit();
xPad* xPadEnable(S32 idx);
void xPadRumbleEnable(S32 idx, S32 enable);
S32 xPadUpdate(S32 idx, F32 time_passed);
void xPadNormalizeAnalog(xPad& pad, S32 inner_zone, S32 outer_zone);
void xPadKill();
void xPadAnalogIsDigital(S32 idx, S32 enable);

inline F32 normalize_analog(S32 v, S32 v_min, S32 v_max, S32 dead_center, S32 dead_min, S32 dead_max)
{
    if (v <= dead_center) {
        if (v >= dead_min) return 0.0f;
        else if (v <= v_min) return -1.0f;
        else return (F32)(v - dead_min) / (dead_min - v_min);
    } else {
        if (v <= dead_max) return 0.0f;
        else if (v >= v_max) return 1.0f;
        else return (F32)(v - dead_max) / (v_max - dead_max);
    }
}

#endif
