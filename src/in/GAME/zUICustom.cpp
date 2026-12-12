#include "xCommon.h"
#include "zUICustom.h"

#include "xEvent.h"
#include "xFont.h"
#include "xGroup.h"
#include "xMath.h"
#include "xPad.h"
#include "xSndMgr.h"
#include "xString.h"
#include "xTextAsset.h"
#include "xTRC.h"
#include "xutil.h"
#include "zCombo.h"
#include "zConditional.h"
#include "zDispatcher.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zMain.h"
#include "zNPCTypes.h"
#include "zPlayer.h"
#include "zSaveLoad.h"
#include "zScene.h"
#include "zUI.h"
#include "zUICustomBattleModeSelectScene.h"
#include "zUICustomSysMessage.h"
#include "zUIImage.h"
#include "zUIIncredibles.h"
#include "zUIText.h"

#include <stdio.h>
#include <string.h>

class zUICustomStatImage : public zUICustom
{
public:
    zUICustomStatImage(zUI* ui);

    bool should_be_visible();

    virtual bool HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);

private:
    U32 brain_id;
};

class zUICustomImageSlideshow : public zUICustom
{
public:
    zUICustomImageSlideshow(zUI* ui);

    virtual void Reset();
    virtual bool HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);

    void SetTextureList(U32 groupID);
    void SetTextureList(xGroup* textureList);
    void UpdateTexture();

private:
    U32 m_CurrentImage;
    U32 m_NumImages;
    xGroup* m_TextureGroup;
};

class zUICustomConditionallyDisabled : public zUICustom
{
public:
    zUICustomConditionallyDisabled(zUI* ui);

    virtual void PreUpdate(F32);
    virtual bool PreAutoMenu();
    virtual bool PreRender();

private:
    zConditional* m_pCondition;
    bool m_bCondition;
};

void zUICustom::Init()
{
}

void zUICustom::Setup()
{
}

void zUICustom::Reset()
{
}

void zUICustom::ResetMotion()
{
}

bool zUICustom::HandleEvent(xBase*, U32, const F32*, xBase*, U32)
{
    return true;
}

void zUICustom::PreUpdate(F32)
{
}

void zUICustom::PostUpdate(F32)
{
}

bool zUICustom::PreRender()
{
    return true;
}

#if !IN_JUL19
bool zUICustom::PreAutoMenu()
{
    return true;
}
#endif

void zUICustom::PostRender()
{
}

void zUICustom::Exit()
{
}

void zUICustom::PreInitMotion()
{
}

void zUICustom::PostInitMotion()
{
}

void zUICustom::PreApplyMotionFrame(zUIMotionFrame*)
{
}

void zUICustom::PostApplyMotionFrame(zUIMotionFrame*)
{
}

void* zUICustom::operator new(size_t size)
{
    return zUIAllocStaticMemory(size);
}

zUICustomStatImage::zUICustomStatImage(zUI* ui) : zUICustom(ui)
{
}

bool zUICustomStatImage::should_be_visible()
{
    switch (zUICustomStatBox::brain_id) {
    case PLAYER_TYPE_MR_INCREDIBLE_DISGUISED:
        return xStrHash("UI STATS IMAGE MR I DISGUISED") == ui->asset->id;
    case PLAYER_TYPE_MR_INCREDIBLE_OLD_FAT_BLUE:
        return xStrHash("UI STATS IMAGE MR I BLUE") == ui->asset->id;
    case PLAYER_TYPE_MR_INCREDIBLE_YOUNG:
        return xStrHash("UI STATS IMAGE MR I YOUNG") == ui->asset->id;
    case PLAYER_TYPE_MR_INCREDIBLE_OLD_FAT_RED:
        return xStrHash("UI STATS IMAGE MR I") == ui->asset->id;
    case PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT:
        return xStrHash("UI STATS IMAGE MR I") == ui->asset->id;
    case PLAYER_TYPE_ELASTI_GIRL_YOUNG:
        return xStrHash("UI STATS IMAGE ELASTI GIRL") == ui->asset->id;
    case PLAYER_TYPE_ELASTI_GIRL_OLD:
        return xStrHash("UI STATS IMAGE MRS I") == ui->asset->id;
    case PLAYER_TYPE_DASH_REGULAR:
        return xStrHash("UI STATS IMAGE DASH NORMAL") == ui->asset->id;
    case PLAYER_TYPE_DASH_COSTUMED:
        return xStrHash("UI STATS IMAGE DASH") == ui->asset->id;
    case PLAYER_TYPE_INCREDI_BALL:
        return xStrHash("UI STATS IMAGE INCREDIBALL") == ui->asset->id;
    case PLAYER_TYPE_VIOLET:
        return xStrHash("UI STATS IMAGE VIOLET") == ui->asset->id;
    }

    return false;
}

bool zUICustomStatImage::HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                                     U32 toParamWidgetID)
{
    switch (toEvent) {
    case eEventVisible:
        if (should_be_visible()) {
            return zUICustom::HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
        }
        return false;
    default:
        return zUICustom::HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
    }
}

zUICustom* pBattleSceneManager;
S32 zUICustomStatBox::brain_id;
S32 zUICustomStatBox::stat_strings_count;
char zUICustomStatBox::stat_strings[100][128] = {};
S32 zUICustomStatBox::line_size[100];
S32 zUICustomStatBox::last_stat = -1;
bool zUICustomStatBox::saved;

iSndHandle stat_cycle_sound = XSNDMGR_INVALID_SND_HANDLE;

zUICustomStatBox::zUICustomStatBox(zUI* ui) : zUICustom(ui)
{
}

void zUICustomStatBox::Reset()
{
    zUICustom::Reset();
    time = 0.0f;
    cont = true;
    current = 0.0f;
}

void zUICustomStatBox::Setup()
{
    zUICustom::Setup();
    last_stat = -1;
    time = 0.0f;
    current = 0.0f;
    cont = true;
}

void zUICustomStatBox::PreUpdate(F32 dt)
{
    zUICustom::PreUpdate(dt);
    zUIText* ui_text = (zUIText*)ui;
    buffer[0] = '\0';
    if (!ui_text->asset->customWidget) {
        create_text_buffer(dt);
    } else if (create_stats_buffer(dt) && !saved) {
        end_autosave();
    }
    ui_text->SetText(buffer);
}

void zUICustomStatBox::collect_data()
{
    last_stat = -1;
    collect_stat_strings();
    brain_id = ZPLAYER->brain_id;
}

bool zUICustomStatBox::create_text_buffer(F32)
{
    U32 length = 0;
    for (S32 i = 0; i < stat_strings_count; i++) {
        if (i > last_stat) {
            break;
        }

        char temp[128];
        sprintf(temp, "%s{n}{n}", stat_strings[i]);

#if !IN_JUL19
        xtextbox tb;
        ((zUIText*)ui)->setup_textbox(tb, ((zUIText*)ui)->GetAsset());
        tb.set_text(temp);
        xtextbox::layout& temp_layout = tb.temp_layout(true);
        temp_layout.lines_size();
        line_size[i] = temp_layout.lines_size();
#endif
        length += strlen(temp);
        strcat(buffer, temp);
    }

    return last_stat == stat_strings_count;
}

void zUICustomStatBox::start_autosave()
{
    zEntEvent(GetUI(), eEventUIFocusOn_Select);
    zUIIncrediblesAdvanceStage();
    if (globals.autoSaveFeature) {
        saved = false;
        zSaveLoadPreAutoSave(true);
        zEntEvent(zSceneFindObject(xStrHash("UI STATS CONTINUE TEXT")), eEventDisable);
    } else {
        saved = true;
    }
}

void zUICustomStatBox::end_autosave()
{
    if (globals.autoSaveFeature) {
        saved = true;
        zSaveLoad_TriggerAutoSave();
        zUIText* acceptText = (zUIText*)zSceneFindObject(xStrHash("UI STATS CONTINUE TEXT"));
        zEntEvent(acceptText, eEventEnable);
        zEntEvent(acceptText, eEventVisible);
    }
}

void zUICustomStatBox::collect_stat_strings()
{
    stat_strings_count = 0;
    brain_id = ZPLAYER->brain_id;
    while (true) {
        char temp[128];
        sprintf(temp, "STAT STRING %d", stat_strings_count);
        const char* stat_string = xTextFindString(xStrHash(temp));
        if (!stat_string) {
            break;
        }
        strcpy(stat_strings[stat_strings_count], stat_string);
        stat_strings_count++;
    }
}

bool zUICustomStatBox::HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                                   U32 toParamWidgetID)
{
    zUIText* ui_text = (zUIText*)ui;
    switch (toEvent) {
    case eEventVisible:
        if (ui_text->asset->customWidget) {
            start_autosave();
        }
        iPadStopRumble(&mPad[globals.pad0->port]);
        last_stat = -1;
        time = 0.0f;
        cont = true;
        buffer = (char*)xMEMPUSHTEMP(0x1000);
        break;
    case eEventInvisible:
        xMEMPOPTEMP(buffer);
        buffer = NULL;
        break;
    case eEventPadPressX:
        if (current < 0.5f) {
            return false;
        }
        if (autosaveErrorHack) {
            autosaveErrorHack = false;
            zUIText* acceptText = (zUIText*)zSceneFindObject(xStrHash("UI STATS CONTINUE TEXT"));
            zEntEvent(acceptText, eEventEnable);
            zEntEvent(acceptText, eEventVisible);
            return false;
        }
        if (ui_text->asset->customWidget && (saved || !globals.autoSaveFeature)) {
#if IN_SEP12 || IN_SEP13
            if (globals.sceneCur->sceneID == IDTAG('N','I','0','3')) {
#else
            if (globals.sceneCur->sceneID == IDTAG('N','I','0','3') && !bBattleSceneAvailable) {
#endif
                pSysMessageManager->Signal(ui, eEventUISysMsgWaitConfirm);

                F32 toParams[4] = { 0 };

#if !IN_JUL19
                ((zUICustomSysMessageManager*)pSysMessageManager_Custom)->ShowSystemMessage(
                    ZDSP_elcb_event, eEventUISysMsgWaitConfirm, eEventDispatcher_SetGameState_SceneSwitch, toParams, from,
                    NULL, 0, xTextFindString(xStrHash("UI TXT BATTLEMODE UNLOCKED")));
#endif

                ((zUI*)from)->Signal(ui, eEventUIFocusOff_Unselect);
            } else {
#if !IN_JUL19
                ZDSP_elcb_event(from, from, eEventDispatcher_SetGameState_SceneSwitch, toParam, toParamWidget,
                                toParamWidgetID);
#endif
            }
        }
        break;
    case eEventSceneBegin:
        break;
    }

    return zUICustom::HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zUICustomStatBox::Exit()
{
    if (buffer) {
        xMEMPOPTEMP(buffer);
    }
}

bool zUICustomStatBox::create_stats_buffer(F32 dt)
{
    zUI* failed = (zUI*)zSceneFindObject(xStrHash("AUTO_SAVE_FAILED"));
    bool advance = true;
    if (failed->visible) {
        advance = false;
    }
    if (gTrcPad[0].state == TRC_PadMissing) {
        advance = false;
    }

    if (!xSndMgrIsPlaying(stat_cycle_sound) && !cont && advance) {
        if (last_stat < stat_strings_count) {
            stat_cycle_sound = xSndMgrPlay(xSndMgrGetSoundGroup("STATS_CYCLE_SGRP"), 0, NULL);
        }
    } else if (cont || last_stat >= stat_strings_count || !advance) {
        xSndMgrStop(stat_cycle_sound);
    }

    current += dt;
    if (advance) {
        time -= dt;
    } else {
        dt = 0.0f;
    }

    if (time <= 0.0f && last_stat < stat_strings_count) {
        time = 0.5f;
        count = 0.0f;
        cont = false;
        if (last_stat >= 0) {
            xSndMgrPlay(xSndMgrGetSoundGroup("STATS_STOP_SGRP"), 0, NULL);
        }
        last_stat++;
    }

    length = 0;
    for (S32 i = 0; i < stat_strings_count; i++) {
        if (i > last_stat) {
            break;
        }

        switch (brain_id) {
        case PLAYER_TYPE_MR_INCREDIBLE_YOUNG:
        case PLAYER_TYPE_MR_INCREDIBLE_DISGUISED:
        case PLAYER_TYPE_MR_INCREDIBLE_OLD_FAT_BLUE:
        case PLAYER_TYPE_MR_INCREDIBLE_OLD_FAT_RED:
        case PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT:
            create_mr_i_stat(i, dt);
            break;
        case PLAYER_TYPE_ELASTI_GIRL_YOUNG:
        case PLAYER_TYPE_ELASTI_GIRL_OLD:
            create_elasti_girl_stat(i, dt);
            break;
        case PLAYER_TYPE_DASH_REGULAR:
        case PLAYER_TYPE_DASH_COSTUMED:
            create_dash_stat(i, dt);
            break;
        case PLAYER_TYPE_INCREDI_BALL:
            create_incrediball_stat(i, dt);
            break;
        case PLAYER_TYPE_VIOLET:
            create_violet_stat(i, dt);
            break;
        }
    }

    return last_stat == stat_strings_count && time < 0.0f;
}

void zUICustomStatBox::create_stat(F32 value, F32 rate, char* temp, S32 index, F32 dt)
{
    if (last_stat == index) {
        if (2.0f * rate > value) {
            count += dt * (2.0f * rate);
        } else {
            count += value * dt;
        }
        if (count > value) {
            count = value;
            cont = true;
        }
        value = count;
    }
    sprintf(temp, "%.0f", value);
}

void zUICustomStatBox::create_stat(const char* stat_string, F32 rate, char* temp, S32 index, F32 dt)
{
    create_stat(stats::get(stat_string), rate, temp, index, dt);
}

void zUICustomStatBox::create_time(const char* stat_string, char* temp, S32 index, F32 dt)
{
    S32 seconds = stats::get(stat_string);
    if (last_stat == index) {
        if (30.0f > seconds / 2.0f) {
            count += 30.0f * dt;
        } else {
            count += seconds / 2.0f * dt;
        }
        if (count > seconds) {
            count = seconds;
            cont = true;
        }
        seconds = count;
    }

    S32 minutes = seconds / 60;
    seconds %= 60;
    S32 hours = minutes / 60;
    minutes %= 60;
    if (hours > 0) {
        sprintf(temp, "%d:%02d:%02d", hours, minutes, seconds);
    } else {
        sprintf(temp, "%d:%02d", minutes, seconds);
    }
}

void zUICustomStatBox::create_combo_name(char* temp, S32, F32)
{
    S32 level = stats::get("Combo Level");
    if (level > 0) {
        strcpy(temp, (char*)(comboReward[level].textAsset + 1));
    } else {
        strcpy(temp, "");
    }
    cont = true;
}

void zUICustomStatBox::create_hit_percentage(char* temp, S32 index, F32 dt)
{
    F32 total = MAX(1.0f, stats::get("Normal Attacks") + stats::get("Incredi Moves"));
    F32 percent = stats::get("Attack Hits") / total;
    if (last_stat == index) {
        count += 25.0f * dt;
        if (count > 100.0f * percent) {
            count = 100.0f * percent;
            cont = true;
        }
        percent = count;
    }
    sprintf(temp, "%.0f", 100.0f * percent);
}

void zUICustomStatBox::throw_hit_percentage(char* temp, S32 index, F32 dt)
{
    F32 total = MAX(1.0f, stats::get("Throws"));
    F32 percent = stats::get("Throws Hit") / total;
    if (last_stat == index) {
        count += 25.0f * dt;
        if (count > 100.0f * percent) {
            count = 100.0f * percent;
            cont = true;
        }
        percent = count;
    }
    sprintf(temp, "%.0f", 100.0f * percent);
}

void zUICustomStatBox::create_mr_i_stat(S32 index, F32 dt)
{
    char temp[128];
    switch (index) {
    case 0:
        create_time("Time", temp, index, dt);
        break;
    case 1:
        create_stat("Killed", 20.0f, temp, index, dt);
        break;
    case 2:
        create_stat("Damage Taken", 20.0f, temp, index, dt);
        break;
    case 3:
        create_stat("Damage Delt", 20.0f, temp, index, dt);
        break;
    case 4:
        create_stat("Health", 50.0f, temp, index, dt);
        break;
    case 5:
        create_stat("Incredi Moves", 10.0f, temp, index, dt);
        break;
    case 6:
        create_stat("Calories", 10.0f, temp, index, dt);
        break;
    }
    add_string_to_buffer(index, temp);
}

void zUICustomStatBox::add_string_to_buffer(S32 index, char* temp)
{
    char line[128];
    sprintf(line, "%s{n}", stat_strings[index]);
    for (S32 i = line_size[index]; i > 0; i--) {
        sprintf(temp, "%s{n}", temp);
    }
    length += strlen(temp);
    strcat(buffer, temp);
}

void zUICustomStatBox::create_elasti_girl_stat(S32 index, F32 dt)
{
    create_mr_i_stat(index, dt);
}

void zUICustomStatBox::create_dash_stat(S32 index, F32 dt)
{
    char temp[128];
    switch (index) {
    case 0:
        create_time("Time", temp, index, dt);
        break;
    case 1:
        create_stat("Max Speed", 30.0f, temp, index, dt);
        break;
    case 2:
        create_stat("Average Speed", 30.0f, temp, index, dt);
        break;
    case 3:
        create_stat("Deaths", 2.0f, temp, index, dt);
        break;
    case 4:
        create_stat("Trips", 2.0f, temp, index, dt);
        break;
    case 5:
        create_time("Time Boosting", temp, index, dt);
        break;
    case 6:
        create_stat(stats::get("Average Speed") * stats::get("Time") / 3600.0f, 50.0f, temp, index, dt);
        break;
    case 7:
        create_stat("Calories", 10.0f, temp, index, dt);
        break;
    }
    add_string_to_buffer(index, temp);
}

void zUICustomStatBox::create_violet_stat(S32 index, F32 dt)
{
    char temp[128];
    switch (index) {
    case 0:
        create_time("Time", temp, index, dt);
        break;
    case 1:
        create_time("Invisible Time", temp, index, dt);
        break;
    case 2:
        create_stat("IncrediPoints", 50.0f, temp, index, dt);
        break;
    case 3:
        create_stat(16.0f, 10.0f, temp, index, dt);
        break;
    case 4:
        create_stat("Deaths", 5.0f, temp, index, dt);
        break;
    case 5:
        create_time("Idle Time", temp, index, dt);
        break;
    case 6:
        create_stat("Calories", 10.0f, temp, index, dt);
        break;
    }
    add_string_to_buffer(index, temp);
}

void zUICustomStatBox::create_incrediball_stat(S32 index, F32 dt)
{
    char temp[128];
    switch (index) {
    case 0:
        create_time("Time", temp, index, dt);
        break;
    case 1:
        create_stat("Killed", 20.0f, temp, index, dt);
        break;
    case 2:
        create_stat("Damage Taken", 20.0f, temp, index, dt);
        break;
    case 3:
        create_stat("Damage Delt", 20.0f, temp, index, dt);
        break;
    case 4:
        create_stat("Health", 50.0f, temp, index, dt);
        break;
    case 5:
        create_stat("Rotations", 100.0f, temp, index, dt);
        break;
    case 6:
        create_stat("Bounces", 10.0f, temp, index, dt);
        break;
    case 7:
        create_stat("Calories", 10.0f, temp, index, dt);
        break;
    }
    add_string_to_buffer(index, temp);
}

zUICustom* zUICustomAllocate(U32 hashID, zUI* ui)
{
    switch (hashID) {
    case HASH_NumberScroller:
        return new zUICustomNumberScroller(ui);
    case HASH_Volume_Music_:
        return new zUICustomVolume(ui, xSndCat_MUSIC);
    case HASH_Wireframe:
        return globals.InitializingLoadingScreen ? new zUICustomWireframe(ui) : NULL;
    case HASH_DescriptionScroller:
        return new zUICustomDescriptionScroller(ui);
    case HASH_SoundMode:
        return new zUICustomSoundMode(ui);
    case HASH_SceneImage:
        return new zUICustomSceneImage(ui);
    case HASH_Static:
        return new zUICustomStatic(ui);
    case HASH_ControlOverlay:
        return new zUICustomControlOverlay(ui);
    case HASH_Checkpoints:
        return new zUICustomCheckpoints(ui);
    case HASH_MapScroller:
        return new zUICustomMapScroller(ui);
    case HASH_MovieManager:
        return new zUICustomMovieManager(ui);
    case HASH_BattleModeDescriptionScroller:
        return new zUICustomBattleModeDescriptionScroller(ui);
    case HASH_BattleModeSelectSceneManager:
        return pBattleSceneManager = new zUICustomBattleModeSelectSceneManager(ui);
    case HASH_BattleModeSelectPlayerManager:
        return new zUICustomBattleModeSelectPlayerManager(ui);
    case HASH_SysMsgManager:
        return new zUICustomSysMessageManager(ui);
    case HASH_StatBox:
        return new zUICustomStatBox(ui);
    case HASH_StatImage:
        return new zUICustomStatImage(ui);
    case HASH_PowerEffect:
        return new zUICustomPowerEffect(ui);
    case HASH_LevelManager:
        return new zUICustomLevelManager(ui);
    case HASH_ArtworkManager:
        return new zUICustomArtworkManager(ui);
    case HASH_Volume_SFX_:
        return new zUICustomVolume(ui, xSndCat_ALL_BUT_MUSIC);
    case HASH_SecretsScreenControl:
        return new zUICustomSecretsScreenControl(ui);
    case HASH_SlideshowImage:
        return new zUICustomImageSlideshow(ui);
    case HASH_ConditionallyDisabled:
        return new zUICustomConditionallyDisabled(ui);
    }

    return NULL;
}

zUICustomImageSlideshow::zUICustomImageSlideshow(zUI* ui) : zUICustom(ui), m_CurrentImage(0), m_NumImages(0), m_TextureGroup(NULL)
{
    U32 widgetID = ui->GetAsset()->customWidget;
    if (widgetID)
        SetTextureList(widgetID);
}

void zUICustomImageSlideshow::Reset()
{
    m_CurrentImage = 0;
    if (m_TextureGroup)
        UpdateTexture();
}

bool zUICustomImageSlideshow::HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    switch (toEvent) {
    case eEventUISignalUp:
        m_CurrentImage = m_CurrentImage < m_NumImages - 1 ? m_CurrentImage + 1 : 0;
        return true;

    case eEventUISignalDown:
        m_CurrentImage = m_CurrentImage ? m_CurrentImage - 1 : m_NumImages - 1;
        return true;

    case eEventUIChangeTexture:
        UpdateTexture();
        return false;

    default:
        return zUICustom::HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
    }
}

void zUICustomImageSlideshow::SetTextureList(U32 groupID)
{
    xBase* textureGroup = zSceneFindObject(groupID);
    SetTextureList((xGroup*)textureGroup);
}

void zUICustomImageSlideshow::SetTextureList(xGroup* textureList)
{
    m_TextureGroup = textureList;
    m_CurrentImage = 0;
    m_NumImages = xGroupGetCount(m_TextureGroup);
}

void zUICustomImageSlideshow::UpdateTexture()
{
    U32 textureID = xGroupGetItem(m_TextureGroup, m_CurrentImage);

    zUIImage* image = (zUIImage*)ui;
    image->SetTexture(textureID);
}

zUICustomConditionallyDisabled::zUICustomConditionallyDisabled(zUI* ui) : zUICustom(ui), m_pCondition(NULL)
{
    xBase* pCond = zSceneFindObject(ui->asset->customWidget);
    if (pCond) {
        if (pCond && pCond->baseType == eBaseTypeCond) {
            m_pCondition = (zConditional*)pCond;
        }
    }
}

void zUICustomConditionallyDisabled::PreUpdate(F32)
{
    if (m_pCondition) {
#if IN_SEP12 || IN_SEP13
        m_bCondition = zConditional_Evaluate(m_pCondition);
#else
        bool new_condition = zConditional_Evaluate(m_pCondition);
        if (m_bCondition != new_condition) {
            m_bCondition = new_condition;
            if (!m_bCondition) {
                GetUI()->AutoMenu(&zUIAsset::autoMenuUp, eEventUIAutoMenuRunUp);
            }
        }
#endif
    } else
        m_bCondition = true;
}

bool zUICustomConditionallyDisabled::PreAutoMenu()
{
    return m_bCondition;
}

bool zUICustomConditionallyDisabled::PreRender()
{
    return m_bCondition;
}
