#include "xCommon.h"
#include "zCombo.h"

#include "containers.h"
#include "xEnt.h"
#include "xHudText.h"
#include "xIni.h"
#include "xPad.h"
#include "xPtankPool.h"
#include "xString.h"
#include "xTextAsset.h"
#include "xstransvc.h"
#include "zScene.h"
#include "zUIIncredibles.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

zComboReward* comboReward;
static S32 comboNumRewards;
static F32 comboMaxTime = 1.5f;
static F32 comboInputMult = 0.8f;
static F32 comboDisplayTime = 2.0f;
static xhud::widget::move_direction comboFadeDir = xhud::widget::BOTTOM;
static xhud::text_widget::widget_chunk* comboHUD = NULL;
static F32 comboLastCounter;
static F32 comboCounter;
static F32 comboMult;
static zComboType comboLastType;
static S32 comboHitsNextLevel;
static S32 comboLevel;
static F32 comboTimer;
static bool sComboIsPaused = false;

void zCombo_ParseINI(xIniFile* ini)
{
    comboNumRewards = xIniGetInt(ini, "NumCombos", 0);
    comboMaxTime = xIniGetFloat(ini, "ComboTimer", comboMaxTime);
    comboDisplayTime = xIniGetFloat(ini, "ComboDisplayTime", comboDisplayTime);

    const char* fadeDir = xIniGetString(ini, "ComboFadeDir", NULL);
    if (fadeDir) {
        if (stricmp(fadeDir, "leftright") == 0) {
            comboFadeDir = xhud::widget::RIGHT;
        } else if (stricmp(fadeDir, "updown") == 0) {
            comboFadeDir = xhud::widget::BOTTOM;
        }
    }

    if (comboNumRewards) {
        comboReward = (zComboReward*)xMEMALLOC(comboNumRewards * sizeof(zComboReward), 0);

        for (S32 i = 0; i < comboNumRewards; i++) {
            char buffer[128];
            sprintf(buffer, "Combo%02d", i + 1);

            const char* str = xIniGetString(ini, buffer, NULL);
            if (str) {
                while (*str && isspace(*str)) {
                    str++;
                }
                const char* end = str;
                while (*end && *end != ',' && !isspace(*end)) {
                    end++;
                }
                memcpy(buffer, str, end - str);
                buffer[end - str] = '\0';
                comboReward[i].numHits = atoi(buffer);

                str = end;
                while (*str && (*str == ',' || isspace(*str))) {
                    str++;
                }
                end = str;
                while (*end && *end != ',' && !isspace(*end)) {
                    end++;
                }
                memcpy(buffer, str, end - str);
                buffer[end - str] = '\0';
                comboReward[i].powerMult = atoi(buffer);

#if !IN_JUL19
                str = end;
                while (*str && (*str == ',' || isspace(*str))) {
                    str++;
                }
                end = str;
                while (*end && *end != ',' && !isspace(*end)) {
                    end++;
                }
                memcpy(buffer, str, end - str);
                buffer[end - str] = '\0';
                comboReward[i].minScale = atof(buffer);

                str = end;
                while (*str && (*str == ',' || isspace(*str))) {
                    str++;
                }
                end = str;
                while (*end && *end != ',' && !isspace(*end)) {
                    end++;
                }
                memcpy(buffer, str, end - str);
                buffer[end - str] = '\0';
                comboReward[i].maxScale = atof(buffer);
#endif

                str = end;
                while (*str && (*str == ',' || isspace(*str))) {
                    str++;
                }
                end = str;
                while (*end) {
                    end++;
                }
                if (end > str) {
                    while (isspace(end[-1])) {
                        end--;
                    }
                }
                memcpy(buffer, str, end - str);
                buffer[end - str] = '\0';
                comboReward[i].textAssetID = xStrHash(buffer);
            }
        }
    } else {
        comboReward = NULL;
    }
}

void zCombo_Setup()
{
    comboCounter = 0.0f;
    comboMult = 1.0f;
    comboLastType = eComboType_NonDecreasing;
    comboLastCounter = 0.0f;
    comboLevel = -1;
    comboTimer = -1.0f;

    if (comboReward) {
        comboHitsNextLevel = comboReward[0].numHits;
    } else {
        comboHitsNextLevel = 0x7FFF;
    }

    U32 id = xStrHash("HUD_TEXT_COMBOMESSAGE");
    comboHUD = (xhud::text_widget::widget_chunk*)zSceneFindObject(id);
    if (comboHUD) {
        comboHUD->w.setup();
        comboHUD->w.set_text("");
        comboHUD->w.enable();
    }

    if (comboReward) {
        for (S32 i = 0; i < comboNumRewards; i++) {
            comboReward[i].textAsset = (xTextAsset*)xSTFindAsset(comboReward[i].textAssetID);
        }
    }
}

void zCombo_Add(F32 points, zComboType type)
{
    if (comboHUD) {
        if (type != eComboType_CrouchRoll || comboLastType != eComboType_CrouchRoll) {
            comboTimer = comboMaxTime;
#if IN_JUL19
            comboHUD->w.clear_motives(xhud::fade_text_motive_update, NULL);
#else
            comboHUD->w.clear_motives();
#endif
            comboHUD->w.rc.a = 1.0f;
#if IN_JUL19
            comboHUD->w.add_motive(xhud::motive(
                &comboHUD->w.rc.a, -comboHUD->w.rc.a / comboTimer, -comboHUD->w.rc.a, 0.0f,
                xhud::fade_text_motive_update, NULL, 0.0f, false, false));
#else
            comboHUD->w.enable();

            S32 rewardLevel = comboLevel;
            if (rewardLevel < 0) {
                rewardLevel = 0;
            }

            comboHUD->w.add_motive(xhud::motive(
                NULL, comboTimer, comboReward[rewardLevel].minScale, comboReward[rewardLevel].maxScale,
                255.0f * comboHUD->w.rc.a, 0.0f, xhud::scale_text_motive_update, xhud::scale_text_motive_reset));
            comboHUD->w.tb.font.color.a = 0;
            comboHUD->w.tb.font.shadowColor.a = 0;
#endif
        }

        if (type != comboLastType || type == eComboType_NonDecreasing) {
            comboMult = 1.0f;
        } else {
            comboMult *= comboInputMult;
        }

        comboLastType = type;
        comboCounter += comboMult * points;
    }
}

S32 zCombo_GetPowerMult()
{
    if (comboLevel >= 0) {
        return comboReward[comboLevel].powerMult;
    }

    return 1;
}

void zCombo_Paused()
{
    if (sComboIsPaused) {
        return;
    }

    sComboIsPaused = true;

    if (comboHUD) {
        comboHUD->w.set_text("");
#if IN_JUL19
        comboHUD->w.clear_motives(xhud::fade_text_motive_update, NULL);
#else
        comboHUD->w.clear_motives();
#endif
    }
}

void zCombo_Update(F32 dt)
{
    if (sComboIsPaused) {
        sComboIsPaused = false;

        if (comboHUD && comboLevel >= 0) {
            char* string = (char*)(comboReward[comboLevel].textAsset + 1);
            comboHUD->w.set_text(string);

#if IN_JUL19
            comboHUD->w.add_motive(xhud::motive(
                &comboHUD->w.rc.a, -comboHUD->w.rc.a / comboTimer, -comboHUD->w.rc.a, 0.0f,
                xhud::fade_text_motive_update, NULL, 0.0f, false, false));
#else
            S32 rewardLevel = comboLevel;
            if (rewardLevel < 0) {
                rewardLevel = 0;
            }

            comboHUD->w.add_motive(xhud::motive(
                NULL, comboTimer, comboReward[rewardLevel].minScale, comboReward[rewardLevel].maxScale,
                255.0f * comboHUD->w.rc.a, 0.0f, xhud::scale_text_motive_update, xhud::scale_text_motive_reset));
            comboHUD->w.tb.font.color.a = 0;
            comboHUD->w.tb.font.shadowColor.a = 0;
#endif
        }
    }

    if (comboReward) {
        if (comboLastCounter != comboCounter) {
            S32 comboLastLevel = comboLevel;

            if (comboCounter >= comboHitsNextLevel) {
                while (comboLevel + 1 < comboNumRewards && comboReward[comboLevel + 1].numHits <= comboCounter) {
                    comboLevel++;
                }

                if (comboLevel + 1 < comboNumRewards) {
                    comboHitsNextLevel = comboReward[comboLevel + 1].numHits;
                } else {
                    comboHitsNextLevel = 0x7FFF;
                }
            } else if (comboLevel >= comboNumRewards - 1) {
                comboCounter = comboReward[comboNumRewards - 1].numHits;
            }

            if (comboLastLevel != comboLevel && comboHUD && comboReward[comboLevel].textAsset) {
                char* string = (char*)(comboReward[comboLevel].textAsset + 1);
                comboHUD->w.set_text(string);
            }

            comboLastCounter = comboCounter;
        }

        if (comboTimer >= 0.0f) {
            comboTimer -= dt;
            if (comboTimer < 0.0f) {
                if (stats::get("Combo Level") <= comboLevel) {
                    stats::set("Combo Level", comboLevel);
                }

                comboTimer = -1.0f;
                comboCounter = 0.0f;
                comboLastCounter = 0.0f;
                comboMult = 1.0f;
                comboLastType = eComboType_NonDecreasing;
                comboLevel = -1;
                comboHitsNextLevel = comboReward[0].numHits;

                if (comboHUD) {
                    comboHUD->w.set_text("");
                }
            }
        }
    }
}
