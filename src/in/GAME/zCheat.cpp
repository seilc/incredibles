#include "xCommon.h"
#include "zCheat.h"

#include "xFXHighDynamicRange.h"
#include "xRand.h"
#include "xScrFx.h"
#include "xutil.h"
#include "zBomb.h"
#include "zCombatLaser.h"
#include "zCommonPlayer.h"
#include "zGlobals.h"
#include "zMain.h"
#include "zNPCTypes.h"
#include "zScene.h"
#include "zUICustomBattleModeSelectScene.h"
#include "zUIIncredibles.h"

#include <string.h>

zCheats gCheats;
bool gCheatBouncyHenchmen;
bool gCheatExtraShrapnel;

namespace {

F32 cheatTimer;
F32 headScale = 1.0f;
F32 targetHead = 1.0f;
F32 discoTimer;
xFXHighDynamicRangeConfiguration defaultConfig;

bool MrsI();
bool MrI();
bool IncrediBall();
bool Dash();
bool Violet();
void newDiscoColor();

void zCheatRemoveTimed()
{
    gCheats.halfDamage = false;
    gCheats.incredipower = false;
    gCheats.chronos = false;
    gCheats.noDashDamage = false;
    gCheats.gazerbeam = false;
    gCheats.noFriction = false;
    cheatTimer = 0.0f;
}

zCheatStatus Cheat_DanielTheFlash()
{
    if (MrI() || MrsI()) {
        if (globals.sceneCur->sceneID != IDTAG('N','J','0','3') &&
            globals.sceneCur->sceneID != IDTAG('N','I','0','3')) {
            zCheatRemoveTimed();
            gCheats.chronos = true;
            gCheats.halfDamage = true;
            cheatTimer = 30.0f;
            gCheats.incredipower = true;
            return zCheatStatus_Ok;
        }
    }
    return zCheatStatus_Bad;
}

bool MrsI()
{
    return ZPLAYER->brain_id == PLAYER_TYPE_ELASTI_GIRL_YOUNG || ZPLAYER->brain_id == PLAYER_TYPE_ELASTI_GIRL_OLD;
}

bool MrI()
{
    return ZPLAYER->brain_id == PLAYER_TYPE_MR_INCREDIBLE_DISGUISED ||
           ZPLAYER->brain_id == PLAYER_TYPE_MR_INCREDIBLE_OLD_FAT_BLUE ||
           ZPLAYER->brain_id == PLAYER_TYPE_MR_INCREDIBLE_YOUNG ||
           ZPLAYER->brain_id == PLAYER_TYPE_MR_INCREDIBLE_OLD_FAT_RED ||
           ZPLAYER->brain_id == PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT;
}

zCheatStatus Cheat_HalfDamage()
{
    if (MrI() || MrsI() || IncrediBall()) {
        zCheatRemoveTimed();
        gCheats.halfDamage = true;
        cheatTimer = 30.0f;
        return zCheatStatus_Ok;
    }
    return zCheatStatus_Bad;
}

bool IncrediBall()
{
    return ZPLAYER->brain_id == PLAYER_TYPE_INCREDI_BALL;
}

zCheatStatus Cheat_JustinBailey();

zCheatStatus Cheat_Kronos()
{
    if (MrI() || MrsI()) {
        zCheatRemoveTimed();
        gCheats.chronos = true;
        cheatTimer = 180.0f;
        return zCheatStatus_Ok;
    }
    return zCheatStatus_Bad;
}

zCheatStatus Cheat_Smartbomb()
{
    if (MrI() || MrsI()) {
        if (globals.sceneCur->sceneID != IDTAG('O','M','0','4') &&
            globals.sceneCur->sceneID != IDTAG('N','J','0','3') &&
            globals.sceneCur->sceneID != IDTAG('N','I','0','3') &&
            globals.sceneCur->sceneID != IDTAG('H','S','0','1')) {
            sphere_damage(ZPLAYER, ZPLAYER->frame->mat.pos, 25.0f, 0, 1000, 5.0f, 1.0f);
        } else {
            sphere_damage(ZPLAYER, ZPLAYER->frame->mat.pos, 25.0f, 0, 1, 5.0f, 1.0f);
        }
        return zCheatStatus_Ok;
    }
    return zCheatStatus_Bad;
}

zCheatStatus Cheat_Labombe()
{
    z::bomb::weak_bombs = true;
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_DashLikes()
{
    if (Dash()) {
        zCheatRemoveTimed();
        gCheats.noFriction = true;
        cheatTimer = 30.0f;
        return zCheatStatus_Ok;
    }
    return zCheatStatus_Bad;
}

bool Dash()
{
    return ZPLAYER->brain_id == PLAYER_TYPE_DASH_REGULAR || ZPLAYER->brain_id == PLAYER_TYPE_DASH_COSTUMED;
}

zCheatStatus Cheat_UnlockMarketting()
{
    zUIIncrediblesUnlock(Unlock_Scenes);
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_UnlockScenes()
{
    if (!globals.bAllowMasterCheats) {
        return zCheatStatus_Bad;
    }

    zUIIncrediblesUnlock(Unlock_Scenes);
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_Fly();

zCheatStatus Cheat_HUD()
{
    zPlayerGlobals::ENABLE_HUD = !zPlayerGlobals::ENABLE_HUD;
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_NoFly();

zCheatStatus Cheat_IncrediPower()
{
    if (!Dash() && !IncrediBall()) {
        zCheatRemoveTimed();
        gCheats.incredipower = true;
        cheatTimer = 30.0f;
        return zCheatStatus_Ok;
    }
    return zCheatStatus_Bad;
}

zCheatStatus Cheat_Showtime()
{
    if (MrI()) {
        return Cheat_IncrediPower();
    }
    return zCheatStatus_Bad;
}

zCheatStatus Cheat_Flexible()
{
    if (MrsI()) {
        return Cheat_IncrediPower();
    }
    return zCheatStatus_Bad;
}

zCheatStatus Cheat_TonyLoaf()
{
    if (Violet()) {
        return Cheat_IncrediPower();
    }
    return zCheatStatus_Bad;
}

bool Violet()
{
    return ZPLAYER->brain_id == PLAYER_TYPE_VIOLET;
}

zCheatStatus Cheat_CarsTrailer(); // UNUSED

zCheatStatus Cheat_BoaPlace()
{
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_InvertTurret()
{
    globals.invertJoystick = !globals.invertJoystick;
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_InvertCameraY()
{
    globals.invertCameraY = !globals.invertCameraY;
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_InvertCameraX()
{
    globals.invertCameraX = !globals.invertCameraX;
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_KonamiCode()
{
    if (!Violet() && !Dash()) {
        if (ZPLAYER->GetCombat()->currentHitPoints > 0) {
            ZPLAYER->GetCombat()->currentHitPoints = MIN(
                ZPLAYER->GetCombat()->currentHitPoints + 30,
                ZPLAYER->GetCombat()->maximumHitPoints);
        }
        return zCheatStatus_Ok;
    }
    return zCheatStatus_Bad;
}

zCheatStatus Cheat_NoDashDamage(); // UNUSED

zCheatStatus Cheat_BouncyHenchmen()
{
    gCheatBouncyHenchmen = !gCheatBouncyHenchmen;
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_ExtraShrapnel()
{
    gCheatExtraShrapnel = !gCheatExtraShrapnel;
    return zCheatStatus_Ok;
}

#if !IN_JUL19
zCheatStatus Cheat_FastMo()
{
    if (globals.timeMultiplier == 2.0f) {
        globals.timeMultiplier = 1.0f;
    } else {
        globals.timeMultiplier = 2.0f;
    }
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_SlowMo()
{
    if (globals.timeMultiplier == 0.5f) {
        globals.timeMultiplier = 1.0f;
    } else {
        globals.timeMultiplier = 0.5f;
    }
    return zCheatStatus_Ok;
}
#endif

zCheatStatus Cheat_Gazerbeam()
{
    if (MrI()) {
        zCheatRemoveTimed();
        gCheats.gazerbeam = true;
        cheatTimer = 30.0f;
        return zCheatStatus_Ok;
    }
    return zCheatStatus_Bad;
}

zCheatStatus Cheat_HeadRescale(F32 scale)
{
    if (!IncrediBall()) {
        gCheats.scaleHead = true;
        if (targetHead != scale) {
            targetHead = scale;
        } else {
            targetHead = 1.0f;
        }
        return zCheatStatus_Ok;
    }
    return zCheatStatus_Bad;
}

zCheatStatus Cheat_BigHeadMode()
{
    return Cheat_HeadRescale(3.0f);
}

zCheatStatus Cheat_SmallHeadMode()
{
    return Cheat_HeadRescale(0.5f);
}

zCheatStatus Cheat_FlamingPlants()
{
    gCheats.firePlants = !gCheats.firePlants;
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_DiscoMode()
{
    gCheats.discoMode = !gCheats.discoMode;
    if (gCheats.discoMode) {
        newDiscoColor();
    } else {
        xFXHighDynamicRangeSetColorize(1.0f, 1.0f, 1.0f);
    }
    return zCheatStatus_Ok;
}

void newDiscoColor()
{
    F32 val = xrand_RandomFloatRange(1.0f, 2.0f);

    switch (xrand_RandomChoice(4)) {
    case 0:
        xFXHighDynamicRangeSetColorize(val, 0.0f, 0.0f);
        break;
    case 1:
        xFXHighDynamicRangeSetColorize(0.0f, 0.0f, val);
        break;
    case 2:
        xFXHighDynamicRangeSetColorize(0.0f, val, 0.0f);
        break;
    case 3:
        xFXHighDynamicRangeSetColorize(val, val, 0.0f);
        break;
    }
    discoTimer = xrand_RandomFloatRange(0.5f, 3.0f);
}

zCheatStatus Cheat_FlamingFeet()
{
    if (globals.sceneCur->sceneID == IDTAG('C','I','0','3') ||
        globals.sceneCur->sceneID == IDTAG('F','T','0','1') ||
        globals.sceneCur->sceneID == IDTAG('L','D','0','4')) {
        return zCheatStatus_Bad;
    }

    gCheats.flamingFeet = !gCheats.flamingFeet;
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_Blurry(); // UNUSED

zCheatStatus Cheat_Ethereal()
{
    if (gCheats.ethereal) {
        xFXHighDynamicRangeSetConfiguration(defaultConfig);
#if !IN_SEP12 && !IN_SEP13
        xFXHighDynamicRangeSetBackgroundDefault(defaultConfig.glow, defaultConfig.darken, true);
#endif
        gCheats.ethereal = false;
    } else {
        if (!gCheats.blurry) {
            xFXHighDynamicRangeGetConfiguration(defaultConfig);
        }
        gCheats.ethereal = true;

        xFXHighDynamicRangeConfiguration config = defaultConfig;
        config.darken = 85;
        config.glow = 60;
        xFXHighDynamicRangeSetConfiguration(config);
#if !IN_SEP12 && !IN_SEP13
        xFXHighDynamicRangeSetBackgroundDefault(config.glow, config.darken, true);
#endif
    }
    gCheats.blurry = false;
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_GlowingSwimmer(); // UNUSED

zCheatStatus Cheat_HILogo()
{
    return zCheatStatus_HILogo;
}

zCheatStatus Cheat_UnlockBattle()
{
    gBattleCheat = true;
    return zCheatStatus_Ok;
}

zCheatStatus Cheat_CreditCode()
{
    return zCheatStatus_CreditCode;
}

struct Cheat
{
    const char* name;
    zCheatStatus (*callback)();
};

Cheat cheats[] = {
    { "AthletesFoot", Cheat_FlamingFeet },
    { "bHUD", Cheat_HUD },
    { "BoaPlace", Cheat_BoaPlace },
#if !IN_JUL19
    { "BWTheMovie", Cheat_SlowMo },
#endif
    { "Dandruff", Cheat_ExtraShrapnel },
    { "DanielTheFlash", Cheat_DanielTheFlash },
    { "DashLikes", Cheat_DashLikes },
    { "DeEvolve", Cheat_SmallHeadMode },
    { "DiscoRules", Cheat_DiscoMode },
    { "Einsteinium", Cheat_BigHeadMode },
    { "EMode", Cheat_Ethereal },
    { "Flexible", Cheat_Flexible },
    { "GazerBeam", Cheat_Gazerbeam },
    { "HI", Cheat_HILogo },
    { "", Cheat_UnlockMarketting },
    { "InvertCameraX", Cheat_InvertCameraX },
    { "InvertCameraY", Cheat_InvertCameraY },
    { "InvertTurret", Cheat_InvertTurret },
    { "Kronos", Cheat_Kronos },
    { "Labombe", Cheat_Labombe },
    { "McTravis", Cheat_IncrediPower },
    { "PinkSlip", Cheat_FlamingPlants },
    { "RotAIDalg", Cheat_UnlockBattle },
#if !IN_JUL19
    { "SassMode", Cheat_FastMo },
#endif
    { "Showtime", Cheat_Showtime },
    { "SmartBomb", Cheat_Smartbomb },
    { "SpringBreak", Cheat_BouncyHenchmen },
    { "TheDudeAbides", Cheat_HalfDamage },
    { "TonyLoaf", Cheat_TonyLoaf },
    { "Unlock", Cheat_UnlockScenes },
    { "UUDDLRLRBAS", Cheat_KonamiCode },
    { "YourNameInLights", Cheat_CreditCode },
};

#define NUM_CHEATS (sizeof(cheats) / sizeof(cheats[0]))

} // namespace

void zCheatInit()
{
    U32 UNLOCK_INDEX = 0;
    while (UNLOCK_INDEX < NUM_CHEATS) {
        if (cheats[UNLOCK_INDEX].callback == Cheat_UnlockMarketting) {
            break;
        }
        UNLOCK_INDEX++;
    }

    if (UNLOCK_INDEX < NUM_CHEATS) {
        static char unlock_clear[32] = "";
        char* uncrypt = unlock_clear;
        const char* crypt = "x\024\024\035\031\025\031\037\tf";

        char last = 0;
        do {
            *uncrypt = *crypt ^ (last ^ 0x11);
            last = *uncrypt;
            crypt++;
            uncrypt++;
            *uncrypt = '\0';
        } while (last);

        cheats[UNLOCK_INDEX].name = unlock_clear;
    }

    zCheatRemoveAll();
}

void zCheatRemoveAll()
{
    cheatTimer = 0.0f;
    memset(&gCheats, 0, sizeof(gCheats));
    headScale = 1.0f;
    targetHead = 1.0f;
    z::bomb::weak_bombs = false;
    gCheatExtraShrapnel = false;
    gCheatBouncyHenchmen = false;
    zPlayerGlobals::ENABLE_HUD = true;
    globals.invertCameraX = false;
    globals.invertCameraY = false;
}

void zCheatReset()
{
    if (globals.sceneCur->sceneID == IDTAG('M','N','U','S')) {
        zCheatRemoveAll();
    } else {
        zCheatRemoveTimed();
        if (globals.sceneCur->sceneID == IDTAG('C','I','0','3') ||
            globals.sceneCur->sceneID == IDTAG('F','T','0','1') ||
            globals.sceneCur->sceneID == IDTAG('L','D','0','4')) {
            gCheats.flamingFeet = false;
        }
    }
}

void zCheatUpdate(F32 dt)
{
    if (cheatTimer > 0.5f && cheatTimer - dt <= 0.5f) {
        xColor color = { 0xFF, 0xFF, 0xFF, 0x80 };
        xScrFxFade(&color, &color, 0.5f, 0);
    }

    if (gCheats.gazerbeam && (S32)(cheatTimer / 0.2f) != (S32)((cheatTimer - dt) / 0.2f)) {
        xVec3 pos;
        zCommonPlayer* player = (zCommonPlayer*)ZPLAYER;
        player->GetBonePos(&pos, 13, &xVec3::m_Null, (xMat4x3*)player->model->Mat);

        z::laser gazerLaser(
            ZPLAYER, pos, ZPLAYER->frame->mat.at, 20.0f, 2.0f, 0.1f, 10, 1.0f, 50.0f, 7.0f, 0, true, g_WHITE);
        z::laser::add(gazerLaser);
    }

    if (gCheats.scaleHead && targetHead != headScale) {
        if (headScale > targetHead) {
            headScale -= dt;
            if (headScale <= targetHead) {
                headScale = targetHead;
            }
        } else {
            headScale += dt;
            if (headScale >= targetHead) {
                headScale = targetHead;
            }
        }

        if (headScale == 1.0f && targetHead == 1.0f) {
            gCheats.scaleHead = false;
        }
    }

    if (gCheats.discoMode) {
        discoTimer -= dt;
        if (discoTimer <= 0.0f) {
            newDiscoColor();
        }
    }

    cheatTimer -= dt;
    if (cheatTimer < 0.0f) {
        zCheatRemoveTimed();
    }
}

F32 zCheatGetHeadScale()
{
    return headScale;
}

#if IN_JUL19
bool zCheatProcess(const char* name)
#else
zCheatStatus zCheatProcess(const char* name)
#endif
{
    S32 low = 0, high = NUM_CHEATS;
    while (low < high) {
        S32 mid = (low + high) / 2;
        S32 compare = stricmp(name, cheats[mid].name);
        if (compare == 0)
            return cheats[mid].callback();
        else if (compare < 0)
            high = mid;
        else
            low = mid + 1;
    }

    return zCheatStatus_Bad;
}
