#include "xCommon.h"
#include "zGameExtras.h"

#include "iSystem.h"
#include "containers.h"
#include "xPad.h"
#include "xserializer.h"
#include "xTRC.h"
#include "xutil.h"
#include "zGame.h"
#include "zGameState.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zMain.h"
#include "zScene.h"

// GUESSED NAMES
#define CHEAT_COUNT 16
#define CHEAT_TIME 0.3f
#if PS2
// GUESSED NAMES
#define CHEAT_L k_XPAD_D
#define CHEAT_R k_XPAD_B
#define CHEAT_HOLD (k_XPAD_L1 | k_XPAD_L2 | k_XPAD_R1 | k_XPAD_R2)
#else
// GUESSED NAMES
#define CHEAT_L k_XPAD_C
#define CHEAT_R k_XPAD_B
#define CHEAT_HOLD (k_XPAD_L1 | k_XPAD_R1)
#endif

struct EGGMisc
{
    S32 other;
};

struct EGGData
{
    union
    {
        S32 placeholder;
        EGGMisc misc;
    };
};

struct EGGItem
{
    S32 (*fun_check)(EGGItem*);
    struct EGGItemFuncs* funcs;
    S32 enabled;
    EGGData eggdata;
};

struct EGGItemFuncs
{
    void (*fun_update)(F32, EGGItem*);
    void (*fun_init)(EGGItem*);
    void (*fun_reset)(EGGItem*);
    void (*fun_done)(EGGItem*);
};

static S32 g_enableGameExtras;
static S32 g_currDay;
static S32 g_currMonth;
static S32 g_gameExtraFlags;

static S32 EGG_check_ExtrasFlags(EGGItem*);

static EGGItemFuncs EGGEmpty = { NULL, NULL, NULL, NULL };
static EGGItem g_eggBasket[] = {
    { EGG_check_ExtrasFlags, &EGGEmpty, 0, 0 },
    { NULL, NULL, 0, 0 }
};

void zGameExtras_SceneInit()
{
    g_enableGameExtras = FALSE;

    g_currDay = iGetDay();
    g_currMonth = iGetMonth();

    S32 somethingIsEnabled = 0;
    EGGItem* egg_next = g_eggBasket;
    while (egg_next->fun_check) {
        EGGItem* egg = egg_next;
        egg_next++;
        egg->enabled = egg->fun_check(egg);
        if (!egg->enabled) continue;
        somethingIsEnabled++;
        if (egg->funcs->fun_init)
            egg->funcs->fun_init(egg);
    }

    if (somethingIsEnabled) g_enableGameExtras = TRUE;

    return;
}

void zGameExtras_SceneReset()
{
    if (!g_enableGameExtras) return;
    EGGItem* egg_next = g_eggBasket;
    while (egg_next->fun_check) {
        EGGItem* egg = egg_next;
        egg_next++;
        if (!egg->enabled) continue;
        if (egg->funcs->fun_reset)
            egg->funcs->fun_reset(egg);
    }
}

void zGameExtras_SceneExit()
{
    if (!g_enableGameExtras) return;
    if (globals.cmgr) return;
    if (zGameIsPaused()) return;

    EGGItem* egg_next = g_eggBasket;
    while (egg_next->fun_check) {
        EGGItem* egg = egg_next;
        egg_next++;
        if (!egg->enabled) continue;
        egg->enabled = FALSE;
        if (egg->funcs->fun_done)
            egg->funcs->fun_done(egg);
    }

    g_enableGameExtras = FALSE;
    g_currDay = 0;
    g_currMonth = 0;
    return;
}

void zGameExtras_SceneUpdate(F32 dt)
{
    zGameCheatsUpdate(dt);

    if (!g_enableGameExtras) return;
    if (globals.cmgr) return;
    if (zGameIsPaused()) return;

    EGGItem* egg_next = g_eggBasket;
    while (egg_next->fun_check) {
        EGGItem* egg = egg_next;
        egg_next++;
        if (!egg->enabled) continue;
        if (egg->funcs->fun_update)
            egg->funcs->fun_update(dt, egg);
    }
}

static S32 EGG_check_ExtrasFlags(EGGItem*)
{
    switch (g_currMonth) {
    case 1:
        if (g_currDay == 1) g_gameExtraFlags |= 0x1;
        break;
    case 2:
        if (g_currDay == 2) g_gameExtraFlags |= 0x100;
        break;
    case 3:
        if (g_currDay == 15) g_gameExtraFlags |= 0x8;
        if (g_currDay == 17) g_gameExtraFlags |= 0x4;
        if (g_currDay == 18) g_gameExtraFlags |= 0x100;
        if (g_currDay == 21) g_gameExtraFlags |= 0x100;
        if (g_currDay == 22) g_gameExtraFlags |= 0x100;
        break;
    case 4:
        if (g_currDay == 1) g_gameExtraFlags |= 0x80;
        break;
    case 5:
        break;
    case 6:
        if (g_currDay == 6) g_gameExtraFlags |= 0x40;
        break;
    case 7:
        if (g_currDay == 4) g_gameExtraFlags |= 0x2;
        break;
    case 8:
        if (g_currDay == 8) g_gameExtraFlags |= 0x100;
        break;
    case 9:
        if (g_currDay == 8) g_gameExtraFlags |= 0x2;
        break;
    case 10:
        if (g_currDay == 5) g_gameExtraFlags |= 0x100;
        if (g_currDay == 14) g_gameExtraFlags |= 0x100;
        if (g_currDay == 22) g_gameExtraFlags |= 0x100;
        if (g_currDay == 31) g_gameExtraFlags |= 0x20;
        break;
    case 11:
        if (g_currDay == 5) g_gameExtraFlags |= 0x100;
        break;
    case 12:
        break;
    }

    return FALSE;
}

static S32 g_flg_chEnabled;

inline void GEC_CheatFlagAdd(S32 flg) { g_flg_chEnabled |= flg; }
inline void GEC_CheatFlagToggle(S32 flg) { g_flg_chEnabled ^= flg; }

void zGameExtras_NewGameReset()
{
    g_flg_chEnabled = 0;
}

void zGameExtras_Save(xSerial* xser)
{
    S32 keepers;

    keepers = g_flg_chEnabled & 0xFFFF;
    xser->Write(keepers);
}

void zGameExtras_Load(xSerial* xser)
{
    S32 keepers;

    keepers = 0;
    xser->Read(&keepers);
    g_flg_chEnabled |= keepers;
}

static F32 sCheatTimer;
static S32 sCheatInputCount;

U32 sCheatAddShiny[CHEAT_COUNT] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    CHEAT_L, CHEAT_R, CHEAT_R, CHEAT_L, CHEAT_L, CHEAT_R, CHEAT_R, CHEAT_L
};
U32 sCheatAddSpatulas[CHEAT_COUNT] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    CHEAT_R, CHEAT_L, CHEAT_L, CHEAT_R, CHEAT_R, CHEAT_L, CHEAT_L, CHEAT_R
};
U32 sCheatBubbleBowl[CHEAT_COUNT] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    CHEAT_R, CHEAT_L, CHEAT_R, CHEAT_L, CHEAT_R, CHEAT_R, CHEAT_L, CHEAT_L
};
U32 sCheatCruiseBubble[CHEAT_COUNT] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    CHEAT_L, CHEAT_R, CHEAT_L, CHEAT_R, CHEAT_L, CHEAT_L, CHEAT_R, CHEAT_R
};
U32 sCheatMonsterGallery[CHEAT_COUNT] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    CHEAT_R, CHEAT_L, CHEAT_R, CHEAT_L, CHEAT_L, CHEAT_R, CHEAT_L, CHEAT_R
};
U32 sCheatArtTheatre[CHEAT_COUNT] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    CHEAT_L, CHEAT_R, CHEAT_L, CHEAT_R, CHEAT_R, CHEAT_L, CHEAT_R, CHEAT_L
};
U32 sCheatTestCheats[CHEAT_COUNT] = {
    CHEAT_L, CHEAT_R, CHEAT_L, CHEAT_R, CHEAT_R, CHEAT_L, CHEAT_R, CHEAT_R,
    CHEAT_R, CHEAT_L, CHEAT_L, CHEAT_L, CHEAT_L, CHEAT_R, CHEAT_R, CHEAT_L
};
U32 sCheatSwapCCLR[CHEAT_COUNT] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    CHEAT_L, CHEAT_L, CHEAT_R, CHEAT_R, CHEAT_R, CHEAT_R, CHEAT_L, CHEAT_L
};
U32 sCheatSwapCCUD[CHEAT_COUNT] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    CHEAT_L, CHEAT_R, CHEAT_R, CHEAT_R, CHEAT_R, CHEAT_R, CHEAT_R, CHEAT_L
};

struct GECheat
{
    U32* key_code;
    void (*fun_cheat)();
    S32 flg_keep;
    S32 flg_mode;
};

static void GEC_cb_TestCheats();
static void GEC_cb_SwapCCLR();
static void GEC_cb_SwapCCUD();

static GECheat cheatList[] = {
    { sCheatTestCheats, GEC_cb_TestCheats, 0, 1 },
    { sCheatSwapCCLR, GEC_cb_SwapCCLR, 0x200, 1 },
    { sCheatSwapCCUD, GEC_cb_SwapCCUD, 0x400, 1 },
    { NULL, NULL, 0, 0 }
};

U32 sCheatPressed[CHEAT_COUNT] = { 0 };
static xEnt* sGalleryTitle;

static S32 TestCheat(U32* cheat_info)
{
    S32 i = CHEAT_COUNT - 1;
    S32 enable_cheat = TRUE;
    if (cheat_info[i] == 0) return FALSE;
    while (i >= 0) {
        if (cheat_info[i] != sCheatPressed[i]) return FALSE;
        i--;
    }
    return enable_cheat;
}

static void AddToCheatPressed(U32 button)
{
    for (S32 i = 1; i < CHEAT_COUNT; i++) {
        sCheatPressed[i - 1] = sCheatPressed[i];
    }
    sCheatPressed[CHEAT_COUNT - 1] = button;
}

void zGameCheatsUpdate(F32 dt)
{
#if GAMECUBE && !IN_JUL19
    if (GCN_DEMO_PARAM) return;
#endif

    if (zGameModeGet() != eGameMode_Pause) return;

    S32 startover = FALSE;
    if ((globals.pad0->pressed & ~(CHEAT_L | CHEAT_R | CHEAT_HOLD)) || (globals.pad0->on & ~(CHEAT_L | CHEAT_R | CHEAT_HOLD))) startover = TRUE;
    else if ((globals.pad0->on & CHEAT_HOLD) != CHEAT_HOLD) startover = TRUE;
    else if (!(globals.pad0->pressed & (CHEAT_L | CHEAT_R))) {
        sCheatTimer -= dt;
        if (sCheatTimer <= 0.0f) startover = TRUE;
        else return;
    }

    if (!startover) {
        if (sCheatInputCount > 32) startover = TRUE;
        sCheatInputCount++;
    }

    if (startover) {
        sCheatTimer = CHEAT_TIME;
        sCheatInputCount = 0;
        memset(sCheatPressed, 0, sizeof(sCheatPressed));
        return;
    }

    AddToCheatPressed(globals.pad0->pressed & (CHEAT_L | CHEAT_R));
    sCheatTimer = CHEAT_TIME;

    S32 match = 0;
    GECheat* rec_next = cheatList;
    while (rec_next->key_code) {
        GECheat* rec_curr = rec_next;
        rec_next++;
        S32 rc = TestCheat(rec_curr->key_code);
        if (!rc) continue;
        match++;
        if (rec_curr->flg_mode & 1)
            GEC_CheatFlagToggle(rec_curr->flg_keep);
        else
            GEC_CheatFlagAdd(rec_curr->flg_keep);
        if (rec_curr->fun_cheat) rec_curr->fun_cheat();
    }

    if (match) {
        sCheatTimer = -1.0f;
        memset(sCheatPressed, 0, sizeof(sCheatPressed));
    }

    return;
}

static void GEC_dfltSound()
{
    static U32 aid_sndList[] = {
        HASH_SBG01030,
        HASH_SBG01030,
        HASH_SBG01030,
        HASH_SBG01017_a,
        HASH_SBG01017_b,
        HASH_SBG01018,
        HASH_SBG01016
    };

    xUtil_choose(aid_sndList, ARRAY_LENGTH(aid_sndList), NULL);
}

static void GEC_cb_TestCheats()
{
    GEC_dfltSound();
    return;
}

static void GEC_cb_SwapCCLR()
{
    GEC_dfltSound();
    return;
}

static void GEC_cb_SwapCCUD()
{
    GEC_dfltSound();
    return;
}
