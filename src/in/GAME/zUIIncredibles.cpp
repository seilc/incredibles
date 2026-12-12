#include "xCommon.h"
#include "zUIIncredibles.h"

#include "iMath.h"
#include "xEvent.h"
#include "xFile.h"
#include "xFont.h"
#include "xGlobals.h"
#include "xGroup.h"
#include "xIni.h"
#include "xMath.h"
#include "xpkrsvc.h"
#include "xRand.h"
#include "xserializer.h"
#include "xSnd.h"
#include "xSndMgr.h"
#include "xstransvc.h"
#include "xString.h"
#include "xTextAsset.h"
#include "xTextureManager.h"
#include "xutil.h"
#include "zBase.h"
#include "zConfiguration.h"
#include "zDispatcher.h"
#include "zGame.h"
#include "zGameState.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zLoadingScreen.h"
#include "zMain.h"
#include "zMusic.h"
#include "zNPCBossOmnidroid10.h"
#include "zPortal.h"
#include "zRenderState.h"
#include "zScene.h"
#include "zScript.h"
#include "zUI.h"
#include "zUIController.h"
#include "zUICustomBattleModeSelectPlayer.h"
#include "zUICustomBattleModeSelectScene.h"
#include "zUICustomSysMessage.h"
#include "zUIImage.h"
#include "zUIText.h"
#include "zWireFrameAsset.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define MAX_CHECKPOINTS 8
#define VOLUME_BAR_COUNT 11
#if IN_JUL19
#define TOTAL_BONUS ((U32)30)
#define MOVIES_COUNT 41
#else
#define TOTAL_BONUS ((U32)69)
#define MOVIES_COUNT 40
#endif

struct Scene
{
    enum
    {
        MAX_SCENES = 32
    };

    char levelCode[5];
    U8 bonusCount;
    U8 mapX;
    U8 mapY;
    const char* levelName;
    const char* levelDescription;
    U16 levelNameLength;
    U16 levelDescriptionLength;
    U32 imageID;
    U32 flags;
};

S32 APPLE_DEMO;
char sceneBaseName[32];
char sceneBaseDescription[256];

namespace stats
{
    struct entry
    {
        char name[128];
        F32 value;
    };

    entry entries[20];
    S32 entry_count;

    void reset()
    {
        entry_count = 0;
    }

    // GUESSED NAMES: locals
    void add(const char* name, F32 value)
    {
        S32 index = get_index_by_name(name);
        strcpy(entries[index].name, name);
        entries[index].value += value;
    }

    // GUESSED NAMES: locals
    void set(const char* name, F32 value)
    {
        S32 index = get_index_by_name(name);
        strcpy(entries[index].name, name);
        entries[index].value = value;
    }

    F32 get(const char* name)
    {
        for (S32 i = 0; i < entry_count; i++) {
            if (strcmp(name, entries[i].name) == 0) {
                return entries[i].value;
            }
        }

        return 0.0f;
    }

    // GUESSED NAMES: args, locals
    S32 get_index_by_name(const char* name)
    {
        for (S32 i = 0; i < entry_count; i++) {
            if (strcmp(name, entries[i].name) == 0) {
                return i;
            }
        }

        entry_count++;
        entries[entry_count - 1].value = 0.0f;
        return entry_count - 1;
    }
} // namespace stats

U32 loadSceneID;

namespace
{
    xTWEAKABLE xColor VOLUME_ACTIVE_COLOR = { 0x62, 0xD8, 0xFF, 0xFF };
    xTWEAKABLE F32 VOLUME_WIDTH_PERCENTAGE = 0.6f;
    xTWEAKABLE F32 VOLUME_HEIGHT_PERCENTAGE = 0.3f;
    xTWEAKABLE F32 ARTWORK_SCROLL_TIMER = 0.5f;

    const char* SCENE_STATUS_BONUS;
    Scene scenes[Scene::MAX_SCENES];
    S32 numScenes;
    S32 latestScene;
    bool unlockCheatOn;
    bool updateUnlock;
    bool unlockedMovies[MOVIES_COUNT];
    U8 battleModeBonusCount;
    bool isBM01;
    U32 stageBeforeBattleMode;
#if IN_JUL19
    bool unlockedBonus[30];
#else
    bool unlockedBonus[70];
#endif
    U32 MOVIE_MANAGER_FMV_LIST[] = {
#if IN_JUL19
        7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
#else
        7, 8, 9, 34, 10, 39, 11, 12, 13, 29, 14, 30, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 31, 27, 28,
#endif
    };
    U32 BONUS_FMV_LIST[] = { 8, 29, 31 };
    char sceneBaseImage[32];
    U32 sceneCurrent;
    bool sceneUnlockAll;
    U32 sceneCheckPointTotal;
    U32 sceneCheckPointHit;

    // Scene::flags
#if IN_JUL19
    const U32 SCENEFLAGS_VISITED = 0x1;
    const U32 SCENEFLAGS_BONUS = 0x2;
#else
    const U32 SCENEFLAGS_COMPLETED = 0x1;
#endif

#if IN_JUL19
    U32 GetSceneNumber(const char* str, U32 size)
#else
    U32 GetSceneNumber(const char* str, U32 size, bool* isBM01)
#endif
    {
#if !IN_JUL19
        if (isBM01) {
            *isBM01 = false;
        }
#endif

        if (size == 7 && imemcmp(str, "current", 7) == 0) {
            return sceneCurrent;
        }

        bool isNumber = true;
        for (U32 i = 0; i < size; i++)
            if (!isdigit(str[i])) {
                isNumber = false;
                break;
            }

        U32 sceneNumber = 0;
        if (isNumber) {
            for (U32 i = 0; i < size; i++) {
                sceneNumber *= 10;
                sceneNumber += str[i] - '0';
            }
        } else {
            U32 id = xStrHash(str, size);
            xBase* base = zSceneFindObject(id);
#if IN_JUL19
            if (!base || base->baseType != eBaseTypeCounter)
                return 0;
#else
            if (!base) {
                return 0;
            }

            if (base->baseType == eBaseTypeUIController) {
                zUIController* controller = (zUIController*)base;
                if (!controller->custom) {
                    return 0;
                }

                if (isBM01) {
                    *isBM01 = ((zUICustomBattleModeSelectSceneManager*)controller->custom)->selectedContent == 0;
                }

                return 0;
            }

            if (base->baseType != eBaseTypeCounter)
                return 0;
#endif
            sceneNumber = ((xCounter*)base)->count;
        }

        if (sceneNumber >= (U32)numScenes)
            sceneNumber = 0;
        return sceneNumber;
    }

    void ParseTagSceneName(xtextbox::jot& j, const xtextbox&, const xtextbox&, const xtextbox::split_tag& ti)
    {
        j.reset_flags();
        j.flag.invisible = j.flag.ethereal = true;
        if (ti.action.size != 1 || ti.action.text[0] != ':' || !ti.value.size) {
            return;
        }

#if IN_JUL19
        U32 sceneNumber = GetSceneNumber(ti.value.text, ti.value.size);
#else
        U32 sceneNumber = GetSceneNumber(ti.value.text, ti.value.size, NULL);

        j.context = NULL;
        if (sceneNumber == 0) {
            char full[64], sceneStr[8];
            SCENEIDSTR(xglobals->sceneCur->sceneID, sceneStr);
            sprintf(full, "%s %s", sceneBaseName, sceneStr);
            U32 len = 0;
            j.context = (void*)xTextFindString(full, &len);
            j.context_size = len;
        }

        if (!j.context) {
#endif
            Scene* sceneCur = &scenes[sceneNumber];
            j.context = (void*)sceneCur->levelName;
            j.context_size = sceneCur->levelNameLength;
#if !IN_JUL19
        }
#endif

        j.flag.insert = true;
    }

    void ParseTagSceneDescription(xtextbox::jot& j, const xtextbox&, const xtextbox&, const xtextbox::split_tag& ti)
    {
        j.reset_flags();
        j.flag.invisible = j.flag.ethereal = true;
        if (ti.action.size != 1 || ti.action.text[0] != ':' || !ti.value.size) {
            return;
        }

#if IN_JUL19
        U32 sceneNumber = GetSceneNumber(ti.value.text, ti.value.size);
#else
        U32 sceneNumber = GetSceneNumber(ti.value.text, ti.value.size, NULL);
#endif
        Scene* sceneCur = &scenes[sceneNumber];
        j.context = (void*)sceneCur->levelDescription;
        j.context_size = sceneCur->levelDescriptionLength;
        j.flag.insert = true;
    }

    void ParseTagSceneStatus(xtextbox::jot& j, const xtextbox&, const xtextbox&, const xtextbox::split_tag& ti)
    {
        j.reset_flags();
        j.flag.invisible = j.flag.ethereal = true;
        if (ti.action.size != 1 || ti.action.text[0] != ':' || !ti.value.size) {
            return;
        }

#if IN_JUL19
        U32 sceneNumber = GetSceneNumber(ti.value.text, ti.value.size);
        const char* status = scenes[sceneNumber].flags & SCENEFLAGS_BONUS ? SCENE_STATUS_BONUS : ""; // GUESSED NAME
        j.context = (void*)status;
        j.context_size = strlen(status);
#else
        bool isBM01 = false;
        U32 sceneNumber = GetSceneNumber(ti.value.text, ti.value.size, &isBM01);

        U32 bonusCount = scenes[sceneNumber].bonusCount;
        if (isBM01 && sceneNumber == 0) {
            bonusCount = battleModeBonusCount;
        }

        if (bonusCount) {
            static char buffer[48];
            sprintf(buffer, SCENE_STATUS_BONUS, bonusCount);
            j.context = buffer;
            j.context_size = strlen(buffer);
        } else {
            j.context = (void*)"";
            j.context_size = 0;
        }
#endif

        j.flag.insert = true;
    }

    void ParseTagLoadingSceneName(xtextbox::jot& j, const xtextbox&, const xtextbox&, const xtextbox::split_tag&)
    {
        j.reset_flags();
        j.flag.invisible = j.flag.ethereal = true;

        const char* sceneName = zSceneGetLevelName(loadSceneID);
        j.context = (void*)sceneName;
        j.context_size = strlen(sceneName);
        j.flag.insert = true;
    }

    void ParseTagIgnore(xtextbox::jot& j, const xtextbox&, const xtextbox&, const xtextbox::split_tag&)
    {
        j.reset_flags();
        j.flag.invisible = j.flag.ethereal = true;
    }

#if !IN_JUL19
    void ParseTagSpace(xtextbox::jot& j, const xtextbox&, const xtextbox&, const xtextbox::split_tag&)
    {
        j.reset_flags();
        j.flag.invisible = j.flag.ethereal = true;
        j.context = (void*)" ";
        j.context_size = 1;
        j.flag.insert = true;
    }
#endif

    xtextbox::tag_type newTags[] = {
#if !IN_JUL19
        { { "loadingscenename", 16 }, ParseTagLoadingSceneName, NULL, NULL },
#endif
        { { "scenedesc", 9 }, ParseTagSceneDescription, NULL, NULL },
        { { "scenename", 9 }, ParseTagSceneName, NULL, NULL },
        { { "scenestatus", 11 }, ParseTagSceneStatus, NULL, NULL },
#if !IN_JUL19
        { { "tlh", 3 }, ParseTagIgnore, NULL, NULL },
        { { "tli", 3 }, ParseTagIgnore, NULL, NULL },
        { { "tls", 3 }, ParseTagSpace, NULL, NULL },
#endif
    };

    void RenderQuadList(RwIm2DVertex* vertex, U32 count)
    {
        RwReal z = RwIm2DGetNearScreenZ();
        if (xabs(z) <= EPSILON) {
            z = (z >= 0.0f) ? EPSILON : -EPSILON;
        }

        for (U32 i = 0; i < count * 4; i++) {
            RwIm2DVertexSetScreenZ(&vertex[i], z);
        }

        for (U32 i = 0; i < count; i++) {
            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, &vertex[i * 4], 4);
        }
    }

    char* BreakString(char*& dest, const char* baseString)
    {
#if !IN_JUL19
        if (!baseString) {
            return NULL;
        }
#endif

        S32 totalLength = strlen(baseString);
#if IN_JUL19
        S32 breakPoint = -1;
        for (const char* it = baseString; *it; it++) {
            if (*it == ' ') {
                breakPoint = it - baseString;
            }

            if (breakPoint >= totalLength * 2 / 5) {
                break;
            }
        }
#else
        S32 breakPoint = -1, afterBreakPoint;
        bool addHypen = false;

        const char* tag = strstr(baseString, "{tl");
        if (tag) {
            breakPoint = tag - baseString;
            addHypen = strncmp(tag, "{tlh}", 5) == 0;
            while (*tag && *tag != '}') {
                tag++;
            }
            if (*tag == '}') {
                tag++;
            }

            if (*tag) {
                afterBreakPoint = tag - baseString;
            } else {
                breakPoint = -1;
            }
        } else {
            for (const char* it = baseString; *it; it++) {
                if (*it == ' ') {
                    breakPoint = it - baseString;
                    afterBreakPoint = breakPoint + 1;
                }

                if (breakPoint >= totalLength * 2 / 5) {
                    break;
                }
            }
        }
#endif

        char* ret = dest;
        if (breakPoint == -1) {
            strcpy(dest, baseString);
            dest += totalLength;
        } else {
            memcpy(dest, baseString, breakPoint);
            dest += breakPoint;
#if IN_JUL19
            strcpy(dest, "{n}");
            dest += 3;
            strcpy(dest, baseString + breakPoint + 1);
            dest += totalLength - (breakPoint + 1);
#else
            if (addHypen) {
                *dest++ = '-';
            }

            baseString += afterBreakPoint;
            if (*baseString) {
                strcpy(dest, "{n}");
                dest += 3;
                strcpy(dest, baseString);
                dest += strlen(baseString);
            }
#endif
        }

        dest++;
        return ret;
    }
}

char* allsoaklevels[Scene::MAX_SCENES];

xTWEAKABLE S32 NUMBER_SCROLLER_ELEMENTS_PER_LINE = 12;
xTWEAKABLE F32 NUMBER_SCROLLER_SWITCH_TIME = 0.4f;
xTWEAKABLE F32 DESCRIPTION_SCROLLER_SPEED = 200.0f;
xTWEAKABLE S32 DESCRIPTION_SCROLLER_FADE_CHARS = 6;
xTWEAKABLE F32 MAP_SCROLLER_MAX_SPEED = 3.0f;
xTWEAKABLE F32 MAP_SCROLLER_ACCELERATION = 0.75f;
xTWEAKABLE F32 MAP_SCROLLER_SLOW_SPEED = 0.5f;
xTWEAKABLE F32 MAP_SCROLLER_SLOW_DISTANCE = 0.055f;

zUICustomNumberScroller::zUICustomNumberScroller(zUI* ui) : zUICustom(ui), current(0), timeLeft(0.0f)
{
}

void zUICustomNumberScroller::Reset()
{
    current = 0;
    timeLeft = 0.0f;
}

void zUICustomNumberScroller::PreUpdate(F32 dt)
{
    static S32 numbers[] = {
#if IN_JUL19
        120960, 111073, 70573, 12676, 10780, 10303, 11804, 30647, 72446, 91076,
#else
        120970, 111073, 70573, 12676, 10780, 10303, 11804, 30647, 72446, 91076,
#endif
        210779, 111473, 11234, 71336, 50278, 40881, 62282, 42879, 100579,
    };

    if (timeLeft <= 0.0f) {
        char* bufferIterator = buffer;
        for (S32 i = 0; i < NUMBER_SCROLLER_ELEMENTS_PER_LINE; i++) {
            sprintf(bufferIterator, "%s%06d", i == 0 ? "" : " ", numbers[(current + i) % (S32)ARRAY_LENGTH(numbers)]);
            bufferIterator += i == 0 ? 6 : 7;
        }

        if (++current >= (S32)ARRAY_LENGTH(numbers))
            current = 0;

        timeLeft = NUMBER_SCROLLER_SWITCH_TIME;
    } else
        timeLeft -= dt;

    zUIText* text = (zUIText*)ui;
    text->SetText(buffer);
}

zUICustomSceneImage::zUICustomSceneImage(zUI* ui) : zUICustom(ui), counter(NULL)
{
}

void zUICustomSceneImage::Reset()
{
    counter = NULL;

    if (ui->asset->customWidget) {
        xBase* b = zSceneFindObject(ui->asset->customWidget);
        if (b && b->baseType == eBaseTypeCounter) {
            counter = (xCounter*)b;
        }
    }
}

bool zUICustomSceneImage::HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    switch (toEvent) {
    case eEventUIChangeTexture:
        UpdateTexture();
        return false;
    }

    return zUICustom::HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zUICustomSceneImage::UpdateTexture()
{
    U32 scene = counter ? counter->count : sceneCurrent;
    if (scene > numScenes) {
        scene = 0;
    }

#if !IN_JUL19
    if (scene == 0) {
        char full[64], sceneStr[8];
        SCENEIDSTR(xglobals->sceneCur->sceneID, sceneStr);
        sprintf(full, "%s %s", sceneBaseImage, sceneStr);
        U32 imageID = xStrHash(full);
        ((zUIImage*)ui)->SetTexture(imageID);
    } else {
#endif
        ((zUIImage*)ui)->SetTexture(scenes[scene].imageID);
#if !IN_JUL19
    }
#endif
}

zUICustomCheckpoints::zUICustomCheckpoints(zUI* ui) : zUICustom(ui)
{
}

void zUICustomCheckpoints::Reset()
{
    texture = (RwTexture*)xSTFindAsset(ui->asset->customWidget);
}

bool zUICustomCheckpoints::PreRender()
{
    if (sceneCheckPointTotal == 0) {
        return false;
    }

    RwRaster* raster = RwTextureGetRaster(texture);

    zRenderState(SDRS_Default);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESSU, (void*)rwTEXTUREADDRESSWRAP);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESSV, (void*)rwTEXTUREADDRESSWRAP);

    U32 effectiveCheckpoints = MIN(MAX_CHECKPOINTS, sceneCheckPointTotal);

    RwIm2DVertex vertex[MAX_CHECKPOINTS * 4];
    F32 widthPerItem = ui->current.width / MAX_CHECKPOINTS;
    for (U32 i = 0; i < effectiveCheckpoints; i++) {
        F32 leftX = (ui->current.x + widthPerItem * i) * FB_XRES * (1.0f / 640.0f),
            bottomY = (ui->current.y + ui->current.height) * FB_YRES * (1.0f / 480.0f),
            topY = (ui->current.y + (i >= sceneCheckPointHit ? 0.6f * ui->current.height : 0.0f)) * FB_YRES * (1.0f / 480.0f),
            topV = i >= sceneCheckPointHit ? 0.75f : 1.0f;

        RwIm2DVertexSetScreenX(&vertex[i * 4 + 0], leftX);
        RwIm2DVertexSetScreenY(&vertex[i * 4 + 0], topY);
        RwIm2DVertexSetU(&vertex[i * 4 + 0], 0.0f, 0.0f);
        RwIm2DVertexSetV(&vertex[i * 4 + 0], topV, 0.0f);
        RwIm2DVertexSetScreenX(&vertex[i * 4 + 1], leftX);
        RwIm2DVertexSetScreenY(&vertex[i * 4 + 1], bottomY);
        RwIm2DVertexSetU(&vertex[i * 4 + 1], 0.0f, 0.0f);
        RwIm2DVertexSetV(&vertex[i * 4 + 1], 1.0f, 0.0f);
        RwIm2DVertexSetScreenX(&vertex[i * 4 + 2], leftX + 0.75f * widthPerItem * FB_XRES * (1.0f / 640.0f));
        RwIm2DVertexSetScreenY(&vertex[i * 4 + 2], topY);
        RwIm2DVertexSetU(&vertex[i * 4 + 2], 1.0f, 0.0f);
        RwIm2DVertexSetV(&vertex[i * 4 + 2], topV, 0.0f);
        RwIm2DVertexSetScreenX(&vertex[i * 4 + 3], leftX + 0.75f * widthPerItem * FB_XRES * (1.0f / 640.0f));
        RwIm2DVertexSetScreenY(&vertex[i * 4 + 3], bottomY);
        RwIm2DVertexSetU(&vertex[i * 4 + 3], 1.0f, 0.0f);
        RwIm2DVertexSetV(&vertex[i * 4 + 3], 1.0f, 0.0f);
    }

    for (S32 i = 0; i < (S32)effectiveCheckpoints * 4; i++) {
        RwIm2DVertexSetIntRGBA(&vertex[i], ui->current.color.r, ui->current.color.g, ui->current.color.b, ui->current.color.a);
    }

    RenderQuadList(vertex, effectiveCheckpoints);

    return false;
}

zUICustomLevelManager::zUICustomLevelManager(zUI* ui) : zUICustom(ui)
{
}

void zUICustomLevelManager::Init()
{
    xGroup* group = (xGroup*)zSceneFindObject(ui->asset->customWidget);

    items = NULL;
    counter = NULL;

    numItems = 0;
    for (U32 i = 0; i < xGroupGetCount(group); i++) {
        xBase* b = xGroupGetItemPtr(group, i);
        if (b == NULL)
            continue;

        if (b->baseType == eBaseTypeCounter) {
            counter = (xCounter*)b;
            continue;
        }

        numItems++;
    }

    items = (zUIText**)zUIAllocStaticMemory(numItems * sizeof(zUIText*));

    S32 itemIterator = 0; // GUESSED NAME
    for (U32 i = 0; i < xGroupGetCount(group); i++) {
        xBase* b = xGroupGetItemPtr(group, i);
        if (b == NULL || b->baseType == eBaseTypeCounter)
            continue;

        items[itemIterator++] = (zUIText*)b;
    }

    counter->count = sceneCurrent;
    sceneList = (S32*)zUIAllocStaticMemory(Scene::MAX_SCENES * sizeof(S32));
}

bool zUICustomLevelManager::HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase*, U32)
{
    switch (toEvent) {
#if !IN_JUL19
    case eEventPadPressX:
    {
        pSysMessageManager->Signal(ui, eEventUISysMsgWaitResponse);

        F32 toParams[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
        toParams[0] = sceneList[sceneListDisplay + activeItem];
        if (APPLE_DEMO) {
            toParams[0] = sceneList[sceneListDisplay + activeItem + 1];
        }

        ((zUICustomSysMessageManager*)pSysMessageManager_Custom)->ShowSystemMessage(
            ZDSP_elcb_event, eEventUISysMsgWaitResponse, eEventWarpGo, toParams, from, NULL, 0,
            xTextFindString(xStrHash("UI TXT SYS MSG CHANGE MISSION")));

        ((zUI*)from)->Signal(ui, eEventUIFocusOff_Unselect);
        break;
    }
#endif
    case eEventUISignalActivateScreen:
#if IN_JUL19
        sceneListCount = 0;
        for (S32 i = 1; i < numScenes; i++) {
            if (scenes[i].flags & SCENEFLAGS_VISITED || i == sceneCurrent) {
                sceneList[sceneListCount] = i;
                if (i == sceneCurrent) {
                    sceneListDisplay = sceneListCount;
                }
                sceneListCount++;
            }
        }
#else
        if (APPLE_DEMO) {
            sceneList[1] = 1;
            sceneList[2] = 2;
            sceneListCount = 2;
        } else {
            sceneListCount = 0;
            S32 lastScene = MIN(latestScene, numScenes - 1); // GUESSED NAME
            for (S32 i = 1; i <= lastScene; i++) {
                sceneList[sceneListCount] = i;
                if (i == sceneCurrent) {
                    sceneListDisplay = sceneListCount;
                }
                sceneListCount++;
            }
        }
#endif

        if (sceneListCount == 0) {
            sceneList[sceneListCount++] = 1;
        }

        activeItem = numItems / 2;
        sceneListDisplay -= activeItem;
        if (sceneListDisplay < 0) {
            activeItem += sceneListDisplay;
            sceneListDisplay = 0;
        }

        UpdateText();
        break;

    case eEventUISignalActivatedScreen:
        items[activeItem]->HandleEvent(ui, eEventUIFocusOn_Select);
        items[activeItem]->Signal(eEventUIFocusOn_Select);
        break;

    case eEventUISignalUp:
        if (sceneListDisplay > 0) {
            sceneListDisplay--;
            UpdateText();
            items[activeItem]->HandleEvent(ui, eEventUIFocusOn_Select);
            items[activeItem]->Signal(eEventUIFocusOn_Select);
            items[activeItem]->Signal(eEventSuccess);
        } else {
            items[activeItem]->Signal(eEventFailure);
        }
        break;

    case eEventUISignalDown:
        if (sceneListDisplay + numItems < sceneListCount) {
            sceneListDisplay++;
            UpdateText();
            items[activeItem]->HandleEvent(ui, eEventUIFocusOn_Select);
            items[activeItem]->Signal(eEventUIFocusOn_Select);
            items[activeItem]->Signal(eEventSuccess);
        } else {
            items[activeItem]->Signal(eEventFailure);
        }
        break;

    case eEventUISelect:
        activeItem = toParam[0];
#if !IN_JUL19
        if (APPLE_DEMO) {
            counter->count = sceneList[sceneListDisplay + activeItem + 1];
        } else {
#endif
            counter->count = sceneList[sceneListDisplay + activeItem];
#if !IN_JUL19
        }
#endif
        break;

    case eEventUISignalSyncToCurrent:
        counter->count = sceneCurrent;
        break;
    }

    return true;
}

void zUICustomLevelManager::UpdateText()
{
    char* dest = levelBuffer;
    *dest = '\0';

    for (S32 i = 0; i < numItems; i++) {
        if (sceneListDisplay + i < sceneListCount) {
            S32 realItem = sceneList[sceneListDisplay + i];
#if IN_JUL19
            items[i]->SetText(BreakString(dest, scenes[realItem].levelName));
#else
            items[i]->SetText(BreakString(dest, scenes[APPLE_DEMO ? realItem + 1 : realItem].levelName));
#endif
            items[i]->visible = true;
        } else {
            items[i]->SetText("");
            items[i]->visible = false;
        }
    }

    ui->Signal(sceneListDisplay > 0 ? eEventUISignalLess : eEventUISignalNoLess);
    ui->Signal(sceneListDisplay + numItems < sceneListCount ? eEventUISignalMore : eEventUISignalNoMore);
}

zUICustomMapScroller::zUICustomMapScroller(zUI* ui) : zUICustom(ui), counter(NULL)
{
}

void zUICustomMapScroller::Reset()
{
    counter = NULL;
    if (ui->asset->customWidget) {
        xBase* b = zSceneFindObject(ui->asset->customWidget);
        if (b && b->baseType == eBaseTypeCounter)
            counter = (xCounter*)b;
    }

    SignalEffect();
    currentX = destX;
    currentY = destY;
    currentSpeed = 0.0f;
    lastRunning = false;
}

bool zUICustomMapScroller::HandleEvent(xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventUISignalEffect:
        SignalEffect();
        return true;
    }

    return true;
}

void zUICustomMapScroller::PreUpdate(F32 dt)
{
    if (currentX != destX || currentY != destY) {
        if (!lastRunning) {
            ui->Signal(eEventUISignalMapStart);
            lastRunning = true;
        }

        F32 dx = destX - currentX, dy = destY - currentY;
        F32 distance = xsqrt(dx * dx + dy * dy);

        if (distance < MAP_SCROLLER_SLOW_DISTANCE) {
            currentSpeed -= MAP_SCROLLER_ACCELERATION * dt;
            if (currentSpeed < MAP_SCROLLER_SLOW_SPEED)
                currentSpeed = MAP_SCROLLER_SLOW_SPEED;
        } else {
            currentSpeed += MAP_SCROLLER_ACCELERATION * dt;
            if (currentSpeed > MAP_SCROLLER_MAX_SPEED)
                currentSpeed = MAP_SCROLLER_MAX_SPEED;
        }

        F32 maxMove = currentSpeed * dt;
        if (distance < maxMove) {
            currentX = destX;
            currentY = destY;
        } else {
            F32 angle = xatan2(dy, dx);
            currentX += maxMove * icos(angle);
            currentY += maxMove * isin(angle);
        }
    } else {
        if (lastRunning) {
            ui->Signal(eEventUISignalMapEnd);
            lastRunning = false;
        }
        currentSpeed = 0.0f;
    }
}

void zUICustomMapScroller::PreApplyMotionFrame(zUIMotionFrame* frame)
{
    frame->offsetU = currentX;
    frame->offsetV = currentY;
}

void zUICustomMapScroller::SignalEffect()
{
    S32 scene = counter ? counter->count : sceneCurrent;
    if (scene < 0 || scene > numScenes)
        scene = 0;

    zUIImage* image = (zUIImage*)ui;
    F32 x = scenes[scene].mapX / 255.0f, y = scenes[scene].mapY / 255.0f;
    F32 spanU = image->GetAsset()->u2 - image->GetAsset()->u1;
    F32 spanV = image->GetAsset()->v3 - image->GetAsset()->v1;
    destX = x - spanU / 2.0f;
    destY = y - spanV / 2.0f;
}

zUICustomDescriptionScroller::zUICustomDescriptionScroller(zUI* ui) : zUICustom(ui)
{
}

void zUICustomDescriptionScroller::Reset()
{
    currentTime = 0.0f;
    counter = NULL;
    if (ui->asset->customWidget) {
        xBase* b = zSceneFindObject(ui->asset->customWidget);
        if (b && b->baseType == eBaseTypeCounter)
            counter = (xCounter*)b;
    }

    baseText = ((zUIText*)ui)->GetText();
    buffer[0] = '\0';
    ((zUIText*)ui)->SetText(buffer);
    running = baseText != NULL;
}

#if !IN_JUL19 && !IN_SEP12 && !IN_SEP13
namespace {

S32 descstrlen(const char* baseText)
{
    S32 ret = 0;
    bool inBlock = false;

    while (*baseText) {
        U32 ch = *baseText++;
        if (ch >= 0x80) {
            ch = (ch & 0x80) << 7;
            ch |= *baseText++ & 0x7F;
        }

        if (ch == '{')
            inBlock = true;
        else if (ch == '}')
            inBlock = false;
        else if (!inBlock)
            ret++;
    }
    return ret;
}

char* descstrncpy(char* dest, const char* source, S32 chars, char** outDest, const char** outSource)
{
    bool inBlock = false;

    while (*source && chars > 0) {
        U32 ch = *source;
        *dest++ = *source++;
        if (ch >= 0x80) {
            ch = (ch & 0x7F) << 7;
            ch |= *source & 0x7F;
            *dest++ = *source++;
        }
        if (ch == 0x3FFF)
            dest -= 2;

        if (ch == '{')
            inBlock = true;
        else if (!inBlock && ch != 0x3FFF)
            chars--;
        else if (ch == '}')
            inBlock = false;
    }
    *dest = '\0';
    if (outDest)
        *outDest = dest;
    if (outSource)
        *outSource = source;
    return dest;
}

} // namespace
#endif

void zUICustomDescriptionScroller::PreUpdate(F32 dt)
{
    if (running) {
        S32 numCharacters = currentTime * DESCRIPTION_SCROLLER_SPEED;
#if IN_JUL19 || IN_SEP12 || IN_SEP13
        S32 length = textstrlen(baseText);
#else
        S32 length = descstrlen(baseText);
#endif

#if !IN_JUL19
        char* outDest = buffer;
#endif
        const S32 CHARS = DESCRIPTION_SCROLLER_FADE_CHARS;

#if !IN_JUL19
        xRegion region = xSTGetLocalizationEnum();
#if IN_SEP12 || IN_SEP13
        if (region == eRegionKR) {
#else
        if ((region == eRegionKR || region == eRegionJP) && globals.demoType == zDT_NONE) {
#endif
            strcpy(outDest, "{w*1.3}{h*1.3}");
            outDest += strlen(outDest);
        }
#endif

        if (numCharacters >= length + CHARS) {
#if IN_JUL19
            strcpy(buffer, baseText);
#else
            strcpy(outDest, baseText);
#endif
            running = false;
            return;
        }

#if IN_JUL19
        char* outDest = buffer;
#endif
        const char* outSource = baseText;
        if (numCharacters > CHARS)
#if IN_JUL19 || IN_SEP12 || IN_SEP13
            textstrncpy(outDest, baseText, numCharacters - CHARS, &outDest, &outSource);
#else
            descstrncpy(outDest, baseText, numCharacters - CHARS, &outDest, &outSource);
#endif

        S32 start = numCharacters > CHARS ? 0 : CHARS - numCharacters;
        for (S32 i = start; i < CHARS; i++) {
            const F32 alpha = 1.0f - 1.0f / CHARS;
            sprintf(outDest, "{a=%.2f}{sa=%.2f}", alpha, alpha);
            outDest += strlen(outDest);
#if IN_JUL19 || IN_SEP12 || IN_SEP13
            textstrncpy(outDest, outSource, 1, &outDest, &outSource);
#else
            descstrncpy(outDest, outSource, 1, &outDest, &outSource);
#endif
        }
        strcpy(outDest, "{a=0}{sa=0}");
#if IN_JUL19 || IN_SEP12 || IN_SEP13
        strcat(outDest, outSource);
#endif

        currentTime += dt;
    }
}

bool zUICustomDescriptionScroller::HandleEvent(xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventSetText:
        currentTime = 0.0f;
        buffer[0] = '\0';

        S32 scene = counter == NULL ? sceneCurrent : counter->count;
        if (scene < 0 || scene >= numScenes)
            scene = 0;

        baseText = scenes[scene].levelDescription;
        running = baseText != NULL;
        return false;
    }
    return true;
}

zUICustomVolume::zUICustomVolume(zUI* ui, S16 category) : zUICustom(ui), category(category)
{
}

bool zUICustomVolume::PreRender()
{
    zRenderState(SDRS_Default);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);

#if IN_JUL19
    S32 volume = GetVolume() * 10.0f + 0.25f;
#else
    S32 volume = GetVolume() * 11.0f + 0.25f;
#endif

    RwIm2DVertex vertex[VOLUME_BAR_COUNT * 4];
    F32 widthPerItem = ui->current.width / VOLUME_BAR_COUNT;
    xColor activeColor = VOLUME_ACTIVE_COLOR;
    activeColor.a = ui->current.color.a;
    for (U32 i = 0; i < VOLUME_BAR_COUNT; i++) {
        F32 leftX = (ui->current.x + widthPerItem * i) * FB_XRES * (1.0f / SCREEN_WIDTH);
        F32 rightX = leftX + VOLUME_WIDTH_PERCENTAGE * widthPerItem * FB_XRES * (1.0f / SCREEN_WIDTH);
        F32 topY = (ui->current.y + ui->current.height * (1.0f - i / 10.0f) * VOLUME_HEIGHT_PERCENTAGE) * FB_YRES * (1.0f / SCREEN_HEIGHT);
        F32 bottomY = (ui->current.y + ui->current.height) * FB_YRES * (1.0f / SCREEN_HEIGHT);
#if IN_JUL19
        xColor* color = (S32)i <= volume ? &activeColor : &ui->current.color;
#else
        xColor* color = (S32)i < volume ? &activeColor : &ui->current.color;
#endif

        RwIm2DVertexSetScreenX(&vertex[i * 4 + 0], leftX);
        RwIm2DVertexSetScreenY(&vertex[i * 4 + 0], topY);
        RwIm2DVertexSetIntRGBA(&vertex[i * 4 + 0], color->r, color->g, color->b, color->a);
        RwIm2DVertexSetScreenX(&vertex[i * 4 + 1], leftX);
        RwIm2DVertexSetScreenY(&vertex[i * 4 + 1], bottomY);
        RwIm2DVertexSetIntRGBA(&vertex[i * 4 + 1], color->r, color->g, color->b, color->a);
        RwIm2DVertexSetScreenX(&vertex[i * 4 + 2], rightX);
        RwIm2DVertexSetScreenY(&vertex[i * 4 + 2], topY);
        RwIm2DVertexSetIntRGBA(&vertex[i * 4 + 2], color->r, color->g, color->b, color->a);
        RwIm2DVertexSetScreenX(&vertex[i * 4 + 3], rightX);
        RwIm2DVertexSetScreenY(&vertex[i * 4 + 3], bottomY);
        RwIm2DVertexSetIntRGBA(&vertex[i * 4 + 3], color->r, color->g, color->b, color->a);
    }

    RenderQuadList(vertex, VOLUME_BAR_COUNT);

    return false;
}

bool zUICustomVolume::HandleEvent(xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventIncrement: {
        F32 oldVol = GetVolume();
        F32 vol = oldVol;
#if IN_JUL19
        vol += 1.0f / 10.0f;
#else
        vol += 1.0f / 11.0f;
#endif
        if (vol > 1.0f)
            vol = 1.0f;
        SetVolume(vol);
        ui->Signal(oldVol != vol ? eEventIncrementSuccess : eEventIncrementFailed);
        break;
    }
    case eEventDecrement: {
        F32 oldVol = GetVolume();
        F32 vol = oldVol;
#if IN_JUL19
        vol -= 1.0f / 10.0f;
#else
        vol -= 1.0f / 11.0f;
#endif
        if (vol < 0.0f)
            vol = 0.0f;
        SetVolume(vol);
        ui->Signal(oldVol != vol ? eEventDecrementSuccess : eEventDecrementFailed);
        break;
    }
    }

    return true;
}

F32 zUICustomVolume::GetVolume() const
{
#if IN_JUL19
    return xSndMgrGetVolume(category == xSndCat_ALL_BUT_MUSIC ? (S16)xSndCat_GAME_3D : category);
#else
    return xSndMgrGetUserVolume(category == xSndCat_ALL_BUT_MUSIC ? (S16)xSndCat_GAME_3D : category);
#endif
}

void zUICustomVolume::SetVolume(F32 volume)
{
    if (category == xSndCat_ALL_BUT_MUSIC) {
#if IN_JUL19
        xSndMgrSetVolume(xSndCat_GAME_3D, volume);
        xSndMgrSetVolume(xSndCat_GAME_2D, volume);
        xSndMgrSetVolume(xSndCat_DIALOG, volume);
        xSndMgrSetVolume(xSndCat_CUTSCENE, volume);
        xSndMgrSetVolume(xSndCat_UI, volume);
#else
        xSndMgrSetUserVolume(xSndCat_GAME_3D, volume);
        xSndMgrSetUserVolume(xSndCat_GAME_2D, volume);
        xSndMgrSetUserVolume(xSndCat_DIALOG, volume);
        xSndMgrSetUserVolume(xSndCat_CUTSCENE, volume);
        xSndMgrSetUserVolume(xSndCat_UI, volume);
#endif
    } else {
#if IN_JUL19
        xSndMgrSetVolume(category, volume);
#else
        xSndMgrSetUserVolume(category, volume);
#endif
    }
}

zUICustomSoundMode::zUICustomSoundMode(zUI* ui) : zUICustom(ui)
{
}

void zUICustomSoundMode::Reset()
{
    for (U32 i = 0; i < xSndMode_Count; i++) {
        names[i] = xTextFindString(ui->GetAsset()->customWidget + i);
    }
}

void zUICustomSoundMode::PreUpdate(F32)
{
    ((zUIText*)ui)->SetText(names[gSnd.sndMode]);
}

bool zUICustomSoundMode::HandleEvent(xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventIncrement:
        if (globals.ForceMono) {
            ui->Signal(eEventIncrementFailed);
            return false;
        }

        if (gSnd.sndMode != xSndMode_Mono) {
            S32 oldMode = gSnd.sndMode;
            S32 newMode = gSnd.sndMode + 1;
            if (newMode >= xSndMode_Count)
                newMode = xSndMode_Count - 1;
            if (newMode != gSnd.sndMode)
                xSndSetMode((xSndMode)newMode);
            ui->Signal(oldMode != newMode ? eEventIncrementSuccess : eEventIncrementFailed);
        } else {
            ui->Signal(eEventIncrementFailed);
        }
        break;
    case eEventDecrement:
        if (globals.ForceMono) {
            ui->Signal(eEventDecrementFailed);
            return false;
        }

        if (gSnd.sndMode != xSndMode_Mono && gSnd.sndMode != xSndMode_Stereo) {
            S32 oldMode = gSnd.sndMode;
            S32 newMode = gSnd.sndMode - 1;
            if (newMode < 0)
                newMode = 0;
            if (newMode != gSnd.sndMode)
                xSndSetMode((xSndMode)newMode);
            ui->Signal(oldMode != newMode ? eEventDecrementSuccess : eEventDecrementFailed);
        } else {
            ui->Signal(eEventDecrementFailed);
        }
        break;
    }
    return true;
}

xTWEAKABLE F32 STATIC_ALPHA = 128.0f;
xTWEAKABLE F32 STATIC_MIN_OFF_TIME = 3.0f;
xTWEAKABLE F32 STATIC_MAX_OFF_TIME = 7.0f;
xTWEAKABLE F32 STATIC_FADE_IN_TIME = 0.4f;
xTWEAKABLE F32 STATIC_MIN_ON_TIME = 0.2f;
xTWEAKABLE F32 STATIC_MAX_ON_TIME = 0.5f;
xTWEAKABLE F32 STATIC_FADE_OUT_TIME = 0.5f;
xTWEAKABLE F32 STATIC_UV_STRENGTH = 0.05f;

zUICustomStatic::zUICustomStatic(zUI* ui) : zUICustom(ui)
{
}

void zUICustomStatic::Reset()
{
    stage = Stage_Off;
    timer = xrand_RandomFloatRange(STATIC_MIN_OFF_TIME, STATIC_MAX_OFF_TIME);
}

void zUICustomStatic::PreUpdate(F32 dt)
{
    timer -= dt;
    if (timer <= 0.0f)
        switch (stage) {
        case Stage_Off:
            stage = Stage_FadeIn;
            timer = STATIC_FADE_IN_TIME;
            break;

        case Stage_FadeIn:
            stage = Stage_On;
            timer = xrand_RandomFloatRange(STATIC_MIN_ON_TIME, STATIC_MAX_ON_TIME);
            break;

        case Stage_On:
            stage = Stage_FadeOut;
            timer = STATIC_FADE_OUT_TIME;
            break;

        case Stage_FadeOut:
            stage = Stage_Off;
            timer = xrand_RandomFloatRange(STATIC_MIN_OFF_TIME, STATIC_MAX_OFF_TIME);
            break;
        }
}

void zUICustomStatic::PreApplyMotionFrame(zUIMotionFrame* frame)
{
    if (stage == Stage_Off) {
        frame->color.a = 0;
        return;
    }

    frame->offsetU = STATIC_UV_STRENGTH * (2.0f * xrand_RandomFloat() - 1.0f);
    frame->offsetV = STATIC_UV_STRENGTH * (2.0f * xrand_RandomFloat() - 1.0f);

    if (stage == Stage_FadeIn)
        // BUG: should be STATIC_FADE_IN_TIME
        frame->color.a = STATIC_ALPHA * (1.0f - timer / STATIC_FADE_OUT_TIME);
    else if (stage == Stage_FadeOut)
        frame->color.a = STATIC_ALPHA * timer / STATIC_FADE_OUT_TIME;
    else
        frame->color.a = STATIC_ALPHA;
}

xTWEAKABLE F32 POWER_EFFECT_MIN_WAIT = 3.0f;
xTWEAKABLE F32 POWER_EFFECT_MAX_WAIT = 20.0f;
xTWEAKABLE F32 POWER_EFFECT_MIN_SCROLL = 3.0f;
xTWEAKABLE F32 POWER_EFFECT_MAX_SCROLL = 4.0f;

zUICustomPowerEffect::zUICustomPowerEffect(zUI* ui) : zUICustom(ui)
{
}

void zUICustomPowerEffect::Reset()
{
    waitTime = xrand_RandomFloatRange(POWER_EFFECT_MIN_WAIT, POWER_EFFECT_MAX_WAIT);
    scrollTime = xrand_RandomFloatRange(POWER_EFFECT_MIN_SCROLL, POWER_EFFECT_MAX_SCROLL);
    scrollTotal = scrollTime;
}

void zUICustomPowerEffect::PreUpdate(F32 dt)
{
    if (waitTime >= 0.0f)
        waitTime -= dt;
    if (waitTime <= 0.0f) {
        waitTime = 0.0f;
        scrollTime -= dt;
        if (scrollTime < 0.0f) {
            waitTime = xrand_RandomFloatRange(POWER_EFFECT_MIN_WAIT, POWER_EFFECT_MAX_WAIT);
            scrollTime = xrand_RandomFloatRange(POWER_EFFECT_MIN_SCROLL, POWER_EFFECT_MAX_SCROLL);
            scrollTotal = scrollTime;
        }
    }
}

bool zUICustomPowerEffect::PreRender()
{
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDZERO);
    return false;
}

void zUICustomPowerEffect::PostRender()
{
}

void zUICustomPowerEffect::PreApplyMotionFrame(zUIMotionFrame* frame)
{
    if (waitTime == 0.0f) {
        const zUIImageAsset* asset = ((zUIImage*)ui)->GetAsset();
        F32 span = asset->u2 - asset->u1;
        if (span < 0.0f)
            span -= 1.0f;
        else
            span += 1.0f;
        frame->offsetU = span * ((scrollTotal - scrollTime) / scrollTotal);
    } else {
        frame->offsetU = 0.0f;
    }
}

xTWEAKABLE F32 WIREFRAME_ROTATE_SPEED = 25.0f;
xTWEAKABLE F32 WIREFRAME_UPDATE_RATE = 20.0f;

zUICustomWireframe::zUICustomWireframe(zUI* ui) : zUICustom(ui)
{
    wireframeAsset = NULL;
    vertices = NULL;
}

void zUICustomWireframe::Init()
{
    char wireframeName[1024], sceneName[5];
    strcpy(wireframeName, "UI WIREFRAME ");

    char* ID = (char*)&loadSceneID;
#if IN_JUL19
    sceneName[0] = ID[3];
    sceneName[1] = ID[2];
    sceneName[2] = ID[1];
    sceneName[3] = ID[0];
#else
    sceneName[0] = ID[0];
    sceneName[1] = ID[1];
    sceneName[2] = ID[2];
    sceneName[3] = ID[3];
#endif
    sceneName[4] = '\0';
    strcat(wireframeName, sceneName);

    rotation = 0.0f;
    vertices = NULL;

    PKRAssetTOCInfo info;
    memset(&info, 0, sizeof(info));
    S32 found = xSTGetAssetInfo(xStrHash(wireframeName), &info);
    if (!found) {
        wireframeAsset = NULL;
        vertices = NULL;
        return;
    }

#if IN_JUL19
    wireframeAsset = (zWireframeAsset*)zUIAllocStaticMemory(info.size);
#else
    U32 size = (info.size + 31) & ~31;
    wireframeAsset = (zWireframeAsset*)zUIAllocStaticMemory(size);
#endif
    const char* hipFilename = xST_xAssetID_HIPFullPath(info.aid);

    bool error = false;
    if (hipFilename) {
        xFile hipFile;
        S32 err = iFileOpen(hipFilename, IFILE_READ, &hipFile);
        if (err == 0) {
            err = iFileSeek(&hipFile, info.plus_offset + info.sector * iFileGetSectorSize(XFILE_DRIVE_CDVD), 0);
            if (err > -1) {
#if IN_JUL19
                err = iFileRead(&hipFile, wireframeAsset, info.size);
#else
                err = iFileRead(&hipFile, wireframeAsset, size);
#endif
                if (err) {
                    err = iFileClose(&hipFile);
                    if (err)
                        error = true;
                } else
                    error = true;
            } else
                error = true;
        } else
            error = true;
    } else
        error = true;

    if (error) {
        wireframeAsset = NULL;
        vertices = NULL;
        return;
    }

    vertices = (RwIm2DVertex*)zUIAllocStaticMemory(wireframeAsset->vertexCount * sizeof(RwIm2DVertex));

    WireframeAssetSetupPointers(wireframeAsset);

    F32 dx = 0.0f, dy = 0.0f;
    for (U32 i = 0; i < wireframeAsset->vertexCount; i++) {
        F32 dist = xsqrt(xsqr(wireframeAsset->vertices[i].x) + xsqr(wireframeAsset->vertices[i].z));
        if (dist > dx)
            dx = dist;

        if (xabs(wireframeAsset->vertices[i].y) > dy)
            dy = xabs(wireframeAsset->vertices[i].y);
    }

    dX = 2.0f * dx;
    dY = 2.0f * dy;

#if !IN_JUL19
    dY *= 1.333f;
#endif
}

bool zUICustomWireframe::PreRender()
{
    if (!wireframeAsset)
        return false;

    F32 scaleX = ui->current.width / dX;
    F32 scaleY = ui->current.height / dY;

    scale = MIN(scaleX, scaleY);

    RwReal z = RwIm2DGetNearScreenZ();
    RwReal zRecip = 1.0f / z;
    zWireframeVertex* assetVertices = wireframeAsset->vertices;
    RwImVertexIndex* indices = (RwImVertexIndex*)wireframeAsset->lines;

    const F32 WIREFRAME_ROTATE_UNIT = WIREFRAME_ROTATE_SPEED / WIREFRAME_UPDATE_RATE;
    S32 rotationIndex = rotation / WIREFRAME_ROTATE_UNIT;
    F32 phi = DEG2RAD(rotationIndex * WIREFRAME_ROTATE_UNIT);
    F32 sinPhi = isin(phi);
    F32 cosPhi = icos(phi);

    F32 sinTheta = isin(DEG2RAD(20.0f));
    F32 cosTheta = icos(DEG2RAD(20.0f));

    for (U32 i = 0; i < wireframeAsset->vertexCount; i++) {
        xVec3 currVert;
        currVert.x = assetVertices[i].x;
        currVert.y = assetVertices[i].y;
        currVert.z = assetVertices[i].z;

        F32 newX, newY, newZ;
        newX = cosPhi * currVert.x + sinPhi * currVert.z;
        newZ = -sinPhi * currVert.x + cosPhi * currVert.z;
        currVert.x = newX;
        currVert.z = newZ;

        newY = cosTheta * currVert.y - sinTheta * currVert.z;
        newZ = sinTheta * currVert.y + cosTheta * currVert.z;
        currVert.y = newY;
        currVert.z = newZ;

        RwIm2DVertexSetScreenX(&vertices[i], (ui->current.x + currVert.x * scale + ui->current.width / 2.0f) * FB_XRES * (1.0f / SCREEN_WIDTH));
        RwIm2DVertexSetScreenY(&vertices[i], (ui->current.y + currVert.y * -scale + ui->current.height / 2.0f) * FB_YRES * (1.0f / SCREEN_HEIGHT));
#if IN_JUL19
        RwIm2DVertexSetScreenZ(&vertices[i], 1.0f);
#else
        RwIm2DVertexSetScreenZ(&vertices[i], 0.0f);
#endif
        RwIm2DVertexSetRecipCameraZ(&vertices[i], zRecip);
        RwIm2DVertexSetIntRGBA(&vertices[i], 255, 255, 255, 255);
    }

    RwShadeMode oldShadeMode;
    RwBool oldAlphaEnable;
#if !IN_JUL19
    RwCullMode oldCullMode;
#endif
    RwRenderStateGet(rwRENDERSTATESHADEMODE, &oldShadeMode);
    RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &oldAlphaEnable);
#if !IN_JUL19
    RwRenderStateGet(rwRENDERSTATECULLMODE, &oldCullMode);
#endif

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEFLAT);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
#if !IN_JUL19
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);

    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
#endif

    RwIm2DRenderIndexedPrimitive(rwPRIMTYPELINELIST, vertices, wireframeAsset->vertexCount, indices, wireframeAsset->lineCount * 2);

    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)oldShadeMode);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)oldAlphaEnable);
#if !IN_JUL19
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)oldCullMode);
#endif

    return false;
}

void zUICustomWireframe::PreUpdate(F32 dt)
{
    if (wireframeAsset) {
        rotation += dt * WIREFRAME_ROTATE_SPEED;
        if (rotation > 360.0f)
            rotation -= 360.0f * (S32)(rotation / 360.0f);
    }
}

void zUICustomWireframe::Exit()
{
}

struct zUICustomControlOverlayLineList
{
    F32 x1;
    F32 y1;
    F32 x2;
    F32 y2;
    F32 x3;
    F32 y3;
};

zUICustomControlOverlay::zUICustomControlOverlay(zUI* ui) : zUICustom(ui)
{
}

void zUICustomControlOverlay::Init()
{
    controlCount = 10;
    currPlayer = 0;

#if IN_JUL19
    xColor tcolor, scolor;
    for (U32 i = 0; i < controlCount; i++) {
        tbs[i] = xtextbox::create(xfont::create(0, 0.021875f, 0.0375f, 0.0f), screen_bounds, 0);
        tcolor.r = 195;
        tcolor.g = 124;
        tcolor.b = 255;
        tcolor.a = 255;
        scolor.r = scolor.g = scolor.b = 0;
        scolor.a = 255;
        tbs[i].font.color = tcolor;
        tbs[i].font.shadowColor = scolor;
        tbs[i].font.shadowOffsetX = 2.0f;
        tbs[i].font.shadowOffsetY = 2.0f;
        tbs[i].font.space = 0.005f;
    }

    tbs[2].flags |= 0x2;
    tbs[1].flags |= 0x2;
    tbs[6].flags |= 0x2;
    tbs[4].flags |= 0x1;
    tbs[0].flags |= 0x1;
#endif
}

void zUICustomControlOverlay::UpdatePlayerText()
{
#if IN_JUL19
    xTextFindString(xStrHash("PLY TXT LEFTSTICK"));
    tbs[0].set_text(xTextFindString(xStrHash("PLY TXT LEFTSTICK")));
    tbs[1].set_text(xTextFindString(xStrHash("PLY TXT RIGHTSTICK")));
    tbs[2].set_text(xTextFindString(xStrHash("PLY TXT LTRIGGER")));
    tbs[3].set_text(xTextFindString(xStrHash("PLY TXT RTRIGGER")));
    tbs[4].set_text(xTextFindString(xStrHash("PLY TXT START")));
    tbs[5].set_text(xTextFindString(xStrHash("PLY TXT Y")));
    tbs[6].set_text(xTextFindString(xStrHash("PLY TXT X")));
    tbs[7].set_text(xTextFindString(xStrHash("PLY TXT A")));
    tbs[8].set_text(xTextFindString(xStrHash("PLY TXT B")));
    tbs[9].set_text(xTextFindString(xStrHash("PLY TXT WHITE")));
#else
    zUIText* text = (zUIText*)zSceneFindObject(xStrHash("UI PLY LSTICK TEXT"));
    text->SetText(xTextFindString(xStrHash("PLY TXT LEFTSTICK")));

    text = (zUIText*)zSceneFindObject(xStrHash("UI PLY RIGHTSTICK TEXT"));
    text->SetText(xTextFindString(xStrHash("PLY TXT RIGHTSTICK")));

    text = (zUIText*)zSceneFindObject(xStrHash("UI PLY LTRIGGER TEXT"));
    text->SetText(xTextFindString(xStrHash("PLY TXT LTRIGGER")));

    text = (zUIText*)zSceneFindObject(xStrHash("UI PLY RTRIGGER TEXT"));
    text->SetText(xTextFindString(xStrHash("PLY TXT RTRIGGER")));

    text = (zUIText*)zSceneFindObject(xStrHash("UI PLY START TEXT"));
    text->SetText(xTextFindString(xStrHash("PLY TXT START")));

    text = (zUIText*)zSceneFindObject(xStrHash("UI PLY Y TEXT"));
    text->SetText(xTextFindString(xStrHash("PLY TXT Y")));

    text = (zUIText*)zSceneFindObject(xStrHash("UI PLY X TEXT"));
    text->SetText(xTextFindString(xStrHash("PLY TXT X")));

    text = (zUIText*)zSceneFindObject(xStrHash("UI PLY A TEXT"));
    text->SetText(xTextFindString(xStrHash("PLY TXT A")));

    text = (zUIText*)zSceneFindObject(xStrHash("UI PLY B TEXT"));
    text->SetText(xTextFindString(xStrHash("PLY TXT B")));

    text = (zUIText*)zSceneFindObject(xStrHash("UI PLY WHITE TEXT"));
    text->SetText(xTextFindString(xStrHash("PLY TXT WHITE")));
#endif
}

void zUICustomControlOverlay::PreUpdate(F32)
{
    if (currPlayer != globals.playerTag) {
        UpdatePlayerText();
        currPlayer = globals.playerTag;
    }
}

bool zUICustomControlOverlay::PreRender()
{
    RenderLines();
#if IN_JUL19
    RenderText();
#endif
    return false;
}

void zUICustomControlOverlay::RenderLines()
{
    RwIm2DVertex vertices[80];
    RwImVertexIndex indices[120];
    zUICustomControlOverlayLineList lineList[10] = {
#if IN_JUL19
        { 234.0f, 215.0f, 195.0f, 214.0f, -1.0f, -1.0f },
        { 357.0f, 301.0f, 355.0f, 343.0f, -1.0f, -1.0f },
        { 220.0f, 144.0f, 188.0f, 135.0f, -1.0f, -1.0f },
        { 412.0f, 134.0f, 429.0f, 127.0f, -1.0f, -1.0f },
        { 320.0f, 209.0f, 315.0f, 185.0f, -1.0f, -1.0f },
        { 407.0f, 176.0f, 436.0f, 161.0f, -1.0f, -1.0f },
        { 363.0f, 247.0f, 348.0f, 253.0f, -1.0f, -1.0f },
        { 406.0f, 234.0f, 451.0f, 252.0f, -1.0f, -1.0f },
        { 433.0f, 209.0f, 448.0f, 208.0f, -1.0f, -1.0f },
        { -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f },
#else
        { 130.0f, 210.0f, 130.0f, 130.0f, 385.0f, 130.0f },
        { 245.0f, 280.0f, 245.0f, 290.0f, 385.0f, 290.0f },
        { -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f },
#if IN_SEP12 || IN_SEP13
        { -1.0f, -1.0f, 290.0f, 165.0f, 395.0f, 165.0f },
#else
        { -1.0f, -1.0f, 290.0f, 165.0f, 385.0f, 165.0f },
#endif
        { -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f },
        { 280.0f, 195.0f, 280.0f, 205.0f, 385.0f, 205.0f },
        { 255.0f, 240.0f, 255.0f, 330.0f, 385.0f, 330.0f },
        { 280.0f, 220.0f, 280.0f, 370.0f, 385.0f, 370.0f },
        { 312.0f, 220.0f, 312.0f, 250.0f, 385.0f, 250.0f },
        { -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f },
#endif
    };

    F32 lineHalfWidth = 1.5f;
    S32 vertexCount = 0;
    S32 indexCount = 0;

    RwReal z = RwIm2DGetNearScreenZ();
    if (xabs(z) <= EPSILON)
        z = (z >= 0.0f) ? EPSILON : -EPSILON;

    RwReal zRecip = 1.0f / z;
#if IN_JUL19
    F32 scaleX = ui->current.width / 256.0f;
    F32 scaleY = ui->current.height / 256.0f;
#else
    F32 scaleX = ui->current.width / FB_XRES;
    F32 scaleY = ui->current.height / FB_YRES;
#endif

    for (U32 i = 0; i < controlCount; i++) {
        if (lineList[i].x2 == -1.0f || lineList[i].y2 == -1.0f)
            continue;

        if (lineList[i].x1 != -1.0f && lineList[i].y1 != -1.0f) {
            xVec3 p1, p2, dir;
#if IN_JUL19
            p1.x = (ui->current.x + scaleX * (lineList[i].x1 - 192.0f)) * FB_XRES * (1.0f / SCREEN_WIDTH);
            p1.y = (ui->current.y + scaleY * (lineList[i].y1 - 112.0f)) * FB_YRES * (1.0f / SCREEN_HEIGHT);
            p1.z = 0.0f;
            p2.x = (ui->current.x + scaleX * (lineList[i].x2 - 192.0f)) * FB_XRES * (1.0f / SCREEN_WIDTH);
            p2.y = (ui->current.y + scaleY * (lineList[i].y2 - 112.0f)) * FB_YRES * (1.0f / SCREEN_HEIGHT);
            p2.z = 0.0f;
#else
            p1.x = lineList[i].x1 * FB_XRES * (1.0f / SCREEN_WIDTH);
            p1.y = lineList[i].y1 * FB_YRES * (1.0f / SCREEN_HEIGHT);
            p1.z = 0.0f;
            p2.x = lineList[i].x2 * FB_XRES * (1.0f / SCREEN_WIDTH);
            p2.y = lineList[i].y2 * FB_YRES * (1.0f / SCREEN_HEIGHT);
            p2.z = 0.0f;
#endif

            xVec3Sub(&dir, &p2, &p1);
            xVec3Normalize(&dir, &dir);
            F32 dot = xVec3Dot(&p1, &dir);
            xVec3SMulBy(&dir, dot);
            xVec3Sub(&dir, &p1, &dir);
            xVec3Normalize(&dir, &dir);
            xVec3SMulBy(&dir, lineHalfWidth);

            S32 oldCount = vertexCount;

            RwIm2DVertexSetScreenX(&vertices[vertexCount], p1.x - dir.x);
            RwIm2DVertexSetScreenY(&vertices[vertexCount], p1.y - dir.y);
            RwIm2DVertexSetScreenZ(&vertices[vertexCount], z);
            RwIm2DVertexSetRecipCameraZ(&vertices[vertexCount], zRecip);
            RwIm2DVertexSetIntRGBA(&vertices[vertexCount], 89, 197, 236, 255);
            vertexCount++;

            RwIm2DVertexSetScreenX(&vertices[vertexCount], p1.x + dir.x);
            RwIm2DVertexSetScreenY(&vertices[vertexCount], p1.y + dir.y);
            RwIm2DVertexSetScreenZ(&vertices[vertexCount], z);
            RwIm2DVertexSetRecipCameraZ(&vertices[vertexCount], zRecip);
            RwIm2DVertexSetIntRGBA(&vertices[vertexCount], 89, 197, 236, 255);
            vertexCount++;

            RwIm2DVertexSetScreenX(&vertices[vertexCount], p2.x + dir.x);
            RwIm2DVertexSetScreenY(&vertices[vertexCount], p2.y + dir.y);
            RwIm2DVertexSetScreenZ(&vertices[vertexCount], z);
            RwIm2DVertexSetRecipCameraZ(&vertices[vertexCount], zRecip);
            RwIm2DVertexSetIntRGBA(&vertices[vertexCount], 89, 197, 236, 255);
            vertexCount++;

            RwIm2DVertexSetScreenX(&vertices[vertexCount], p2.x - dir.x);
            RwIm2DVertexSetScreenY(&vertices[vertexCount], p2.y - dir.y);
            RwIm2DVertexSetScreenZ(&vertices[vertexCount], z);
            RwIm2DVertexSetRecipCameraZ(&vertices[vertexCount], zRecip);
            RwIm2DVertexSetIntRGBA(&vertices[vertexCount], 89, 197, 236, 255);
            vertexCount++;

            indices[indexCount++] = oldCount;
            indices[indexCount++] = oldCount + 1;
            indices[indexCount++] = oldCount + 2;
            indices[indexCount++] = oldCount + 2;
            indices[indexCount++] = oldCount + 3;
            indices[indexCount++] = oldCount;
        }

        if (lineList[i].x3 != -1.0f && lineList[i].y3 != -1.0f) {
            xVec3 p1, p2, dir;
#if IN_JUL19
            p1.x = (ui->current.x + scaleX * (lineList[i].x3 - 192.0f)) * FB_XRES * (1.0f / SCREEN_WIDTH);
            p1.y = (ui->current.y + scaleY * (lineList[i].y3 - 112.0f)) * FB_YRES * (1.0f / SCREEN_HEIGHT);
            p1.z = 0.0f;
            p2.x = (ui->current.x + scaleX * (lineList[i].x2 - 192.0f)) * FB_XRES * (1.0f / SCREEN_WIDTH);
            p2.y = (ui->current.y + scaleY * (lineList[i].y2 - 112.0f)) * FB_YRES * (1.0f / SCREEN_HEIGHT);
            p2.z = 0.0f;
#else
            p1.x = lineList[i].x3 * FB_XRES * (1.0f / SCREEN_WIDTH);
            p1.y = lineList[i].y3 * FB_YRES * (1.0f / SCREEN_HEIGHT);
            p1.z = 0.0f;
            p2.x = lineList[i].x2 * FB_XRES * (1.0f / SCREEN_WIDTH);
            p2.y = lineList[i].y2 * FB_YRES * (1.0f / SCREEN_HEIGHT);
            p2.z = 0.0f;
#endif

            xVec3Sub(&dir, &p2, &p1);
            xVec3Normalize(&dir, &dir);
            F32 dot = xVec3Dot(&p1, &dir);
            xVec3SMulBy(&dir, dot);
            xVec3Sub(&dir, &p1, &dir);
            xVec3Normalize(&dir, &dir);
            xVec3SMulBy(&dir, lineHalfWidth);

            S32 oldCount = vertexCount;

            RwIm2DVertexSetScreenX(&vertices[vertexCount], p1.x - dir.x);
            RwIm2DVertexSetScreenY(&vertices[vertexCount], p1.y - dir.y);
            RwIm2DVertexSetScreenZ(&vertices[vertexCount], z);
            RwIm2DVertexSetRecipCameraZ(&vertices[vertexCount], zRecip);
#if IN_JUL19
            RwIm2DVertexSetIntRGBA(&vertices[vertexCount], 255, 255, 255, 255);
#else
            RwIm2DVertexSetIntRGBA(&vertices[vertexCount], 89, 197, 236, 255);
#endif
            vertexCount++;

            RwIm2DVertexSetScreenX(&vertices[vertexCount], p1.x + dir.x);
            RwIm2DVertexSetScreenY(&vertices[vertexCount], p1.y + dir.y);
            RwIm2DVertexSetScreenZ(&vertices[vertexCount], z);
            RwIm2DVertexSetRecipCameraZ(&vertices[vertexCount], zRecip);
#if IN_JUL19
            RwIm2DVertexSetIntRGBA(&vertices[vertexCount], 255, 255, 255, 255);
#else
            RwIm2DVertexSetIntRGBA(&vertices[vertexCount], 89, 197, 236, 255);
#endif
            vertexCount++;

            RwIm2DVertexSetScreenX(&vertices[vertexCount], p2.x + dir.x);
            RwIm2DVertexSetScreenY(&vertices[vertexCount], p2.y + dir.y);
            RwIm2DVertexSetScreenZ(&vertices[vertexCount], z);
            RwIm2DVertexSetRecipCameraZ(&vertices[vertexCount], zRecip);
#if IN_JUL19
            RwIm2DVertexSetIntRGBA(&vertices[vertexCount], 255, 255, 255, 255);
#else
            RwIm2DVertexSetIntRGBA(&vertices[vertexCount], 89, 197, 236, 255);
#endif
            vertexCount++;

            RwIm2DVertexSetScreenX(&vertices[vertexCount], p2.x - dir.x);
            RwIm2DVertexSetScreenY(&vertices[vertexCount], p2.y - dir.y);
            RwIm2DVertexSetScreenZ(&vertices[vertexCount], z);
            RwIm2DVertexSetRecipCameraZ(&vertices[vertexCount], zRecip);
#if IN_JUL19
            RwIm2DVertexSetIntRGBA(&vertices[vertexCount], 255, 255, 255, 255);
#else
            RwIm2DVertexSetIntRGBA(&vertices[vertexCount], 89, 197, 236, 255);
#endif
            vertexCount++;

            indices[indexCount++] = oldCount;
            indices[indexCount++] = oldCount + 1;
            indices[indexCount++] = oldCount + 2;
            indices[indexCount++] = oldCount + 2;
            indices[indexCount++] = oldCount + 3;
            indices[indexCount++] = oldCount;
        }
    }

    RwShadeMode oldShadeMode;
    RwBool oldAlphaEnable;
    RwRenderStateGet(rwRENDERSTATESHADEMODE, &oldShadeMode);
    RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &oldAlphaEnable);

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEFLAT);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);

    RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, vertices, vertexCount, indices, indexCount);

    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)oldShadeMode);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)oldAlphaEnable);
}

#if IN_JUL19
// GUESSED NAMES: locals
void zUICustomControlOverlay::RenderText()
{
    F32 scaleX = ui->current.width / 256.0f;
    F32 height = ui->current.height;
    F32 scaleY = height / 256.0f;
    xVec2 textPos[10] = {
        { 100.0f, 285.0f }, { 310.0f, 470.0f }, { 143.0f, 158.0f }, { 434.0f, 170.0f }, { 240.0f, 230.0f },
        { 441.0f, 208.0f }, { 257.0f, 337.0f }, { 454.0f, 339.0f }, { 455.0f, 280.0f }, { 275.0f, 120.0f },
    };
    F32 fontHeight = (1.0f / SCREEN_HEIGHT) * (17.9f * (height / 240.0f) + 0.1f);

    for (U32 i = 0; i < controlCount; i++) {
        tbs[i].font.height = fontHeight;
        tbs[i].bounds = screen_bounds;
        if (i != 9) {
            tbs[i].bounds.contract(0.0f, 0.0f, (1.0f / SCREEN_WIDTH) * 500.0f, (1.0f / SCREEN_HEIGHT) * 462.0f);
        }

        tbs[i].bounds.move((1.0f / SCREEN_WIDTH) * (ui->current.x + scaleX * (textPos[i].x - 192.0f)),
                           (1.0f / SCREEN_WIDTH) * (ui->current.y + scaleY * (textPos[i].y - 112.0f)));
        tbs[i].render(false);
    }
}
#endif

zUICustomSecretsScreenControl::zUICustomSecretsScreenControl(zUI* ui) : zUICustom(ui), input(NULL)
{
}

void zUICustomSecretsScreenControl::Init()
{
}

void zUICustomSecretsScreenControl::Setup()
{
    input = zSceneFindObject(ui->asset->customWidget);
}

#if !IN_JUL19
void zUICustomSecretsScreenControl::PostUpdate(F32 dt)
{
    zUICustom::PostUpdate(dt);

    S32 brightness = ui->current.brightness * 2 + 32;
    if (brightness > 255)
        brightness = 255;
    ui->current.brightness = brightness;
}
#endif

bool zUICustomSecretsScreenControl::PreRender()
{
    if (!ui->hdrPass) {
        return true;
    }

    F32 offsetX = ui->current.x;
    F32 offsetY = ui->current.y;
    F32 scaleX = ui->current.width / 256.0f;
    F32 scaleY = ui->current.height / 256.0f;
    F32 glowBoxData[28][3] = {
        { 52.0f, 23.0f, 32.0f },
        { 92.0f, 23.0f, 32.0f },
        { 132.0f, 23.0f, 32.0f },
        { 172.0f, 23.0f, 32.0f },
        { 32.0f, 58.0f, 32.0f },
        { 72.0f, 58.0f, 32.0f },
        { 112.0f, 58.0f, 32.0f },
        { 152.0f, 58.0f, 32.0f },
        { 192.0f, 58.0f, 32.0f },
        { 12.0f, 93.0f, 32.0f },
        { 52.0f, 93.0f, 32.0f },
        { 92.0f, 93.0f, 32.0f },
        { 132.0f, 93.0f, 32.0f },
        { 172.0f, 93.0f, 32.0f },
        { 212.0f, 93.0f, 32.0f },
        { 12.0f, 128.5f, 32.0f },
        { 52.0f, 128.5f, 32.0f },
        { 92.0f, 128.5f, 32.0f },
        { 132.0f, 128.5f, 32.0f },
        { 172.0f, 128.5f, 32.0f },
        { 212.0f, 128.5f, 32.0f },
        { 32.0f, 163.0f, 32.0f },
        { 72.0f, 163.0f, 32.0f },
        { 112.0f, 163.0f, 32.0f },
        { 152.0f, 163.0f, 32.0f },
        { 192.0f, 163.0f, 32.0f },
        { 51.5f, 198.5f, 64.0f },
        { 140.5f, 198.5f, 64.0f },
    };
    RwReal z = RwIm2DGetNearScreenZ();
    if (xabs(z) <= EPSILON) {
        z = (z >= 0.0f) ? EPSILON : -EPSILON;
    }
    RwReal zRecip = 1.0f / z;
    RwIm2DVertex vertices[4];

    F32 x1 = (offsetX + scaleX * glowBoxData[currFocus][0]) * FB_XRES * (1.0f / SCREEN_WIDTH);
    F32 y1 = (offsetY + scaleY * glowBoxData[currFocus][1]) * FB_YRES * (1.0f / SCREEN_HEIGHT);
    F32 x2 = x1 + scaleX * glowBoxData[currFocus][2] * FB_XRES * (1.0f / SCREEN_WIDTH);
    F32 y2 = y1 + 32.0f * scaleY * FB_YRES * (1.0f / SCREEN_HEIGHT);

    RwIm2DVertexSetScreenX(&vertices[0], x1);
    RwIm2DVertexSetScreenY(&vertices[0], y1);
    RwIm2DVertexSetScreenX(&vertices[1], x1);
    RwIm2DVertexSetScreenY(&vertices[1], y2);
    RwIm2DVertexSetScreenX(&vertices[2], x2);
    RwIm2DVertexSetScreenY(&vertices[2], y1);
    RwIm2DVertexSetScreenX(&vertices[3], x2);
    RwIm2DVertexSetScreenY(&vertices[3], y2);

#if !IN_JUL19
    xprintf("ui alpha:  %d\n", ui->current.color.a);

    U8 alpha = 0;
    alpha = 255;
#endif
    for (S32 i = 0; i < 4; i++) {
        RwIm2DVertexSetScreenZ(&vertices[i], z);
        RwIm2DVertexSetRecipCameraZ(&vertices[i], zRecip);
#if IN_JUL19
        RwIm2DVertexSetIntRGBA(&vertices[i], 0, 0, 0, ui->current.color.a);
#else
        RwIm2DVertexSetIntRGBA(&vertices[i], 0, 0, 0, alpha);
#endif
    }

    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
#if !IN_JUL19
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);
    RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTION, (void*)rwALPHATESTFUNCTIONALWAYS);
#endif
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
    return false;
}

bool zUICustomSecretsScreenControl::HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    switch (toEvent) {
    case eEventPadPressUp:
        changeFocusY(-1);
        break;
    case eEventPadPressDown:
        changeFocusY(1);
        break;
    case eEventPadPressLeft:
        changeFocusX(-1);
        break;
    case eEventPadPressRight:
        changeFocusX(1);
        break;
    case eEventPadPressX:
        if (currFocus < 26) {
            F32 param = currFocus + 'A';
            zEntEvent(input, eEventUIAddChar, param);
        }
        else if (currFocus == 26) {
            zEntEvent(input, eEventUISendStringAsCheat, 0.0f);
        }
        else if (currFocus == 27) {
            zEntEvent(input, eEventUIDelChar, 0.0f);
        }
        break;
    case eEventUIReset:
        Reset();
        zEntEvent(input, eEventUIReset, 0.0f);
        break;
    }

    return zUICustom::HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zUICustomSecretsScreenControl::Reset()
{
    currFocus = 0;
    currRow = 0;
    currCol = 0;
}

void zUICustomSecretsScreenControl::changeFocusX(S32 dir)
{
    S32 rows[6] = { 4, 5, 6, 6, 5, 2 };

    currCol += (S8)dir;

    if (currCol >= rows[currRow])
        currCol = 0;
    else if (currCol < 0)
        currCol = rows[currRow] - 1;

    currFocus = 0;
    S8 i = 0;
    while (i < currRow) {
        currFocus += (U16)rows[i];
        i++;
    }

    currFocus += currCol;
}

void zUICustomSecretsScreenControl::changeFocusY(S32 dir)
{
    S32 rows[6] = { 4, 5, 6, 6, 5, 2 };

    bool isSpecialCase = false;
    S32 oldRow = currRow;
    S32 oldCol = currCol;

    if (oldRow == 5) {
        isSpecialCase = true;
    }

    currRow += (S8)dir;

    if (currRow < 0)
        currRow = 5;
    else if (currRow > 5)
        currRow = 0;

    if (currRow == 5) {
        isSpecialCase = true;
    }

    if (isSpecialCase) {
        if (currRow == 5)
            (currCol < rows[oldRow] / 2) ? (currCol = 0) : (currCol = 1);
        else
            (oldCol == 0) ? (currCol = rows[currRow] / 2 - 1) : (currCol = rows[currRow] / 2 + 1);
    } else {
        while (currCol >= rows[currRow])
            currCol--;
    }

    currFocus = 0;
    S8 i = 0;
    while (i < currRow) {
        currFocus += (U16)rows[i];
        i++;
    }

    currFocus += currCol;
}

void zUIIncrediblesUnlock(UnlockFeature feature)
{
    switch (feature) {
    case Unlock_Scenes:
#if IN_JUL19
        for (S32 i = 0; i < numScenes; i++) {
#else
        for (S32 i = 1; i < numScenes; i++) {
#endif
            Scene* scene = &scenes[i];
#if IN_JUL19
            scene->flags = SCENEFLAGS_VISITED;
#else
            scene->flags = SCENEFLAGS_COMPLETED;
#endif
        }
#if !IN_JUL19
        unlockCheatOn = true;
        latestScene = numScenes;
#endif
        break;
    }
}

#if !IN_JUL19
void zUIIncrediblesAdvanceStage()
{
    for (S32 i = 1; i < numScenes; i++) {
        U32 sceneID = IDTAG(
            scenes[i].levelCode[0], scenes[i].levelCode[1], scenes[i].levelCode[2], scenes[i].levelCode[3]);
        if (globals.sceneCur->sceneID == sceneID) {
            scenes[i].flags |= SCENEFLAGS_COMPLETED;
            latestScene = MAX(latestScene, i + 1);
            return;
        }
    }
}
#endif

zUICustomMovieManager::zUICustomMovieManager(zUI* ui) : zUICustom(ui)
{
}

void zUICustomMovieManager::Init()
{
    xGroup* group = (xGroup*)zSceneFindObject(ui->asset->customWidget);

    items = NULL;

    numItems = 0;
    for (U32 i = 0; i < xGroupGetCount(group); i++) {
        xBase* b = xGroupGetItemPtr(group, i);
        if (b == NULL)
            continue;

        if (b->baseType == eBaseTypeDispatcher) {
            dispatcher = b;
            continue;
        }

        zUI* ui = (zUI*)b;

        if (ui->asset->type == xStrHash("ui:image")) {
            control = (zUIImage*)ui;
            continue;
        }

        numItems++;
    }

    items = (zUIText**)zUIAllocStaticMemory(numItems * sizeof(zUIText*));

    S32 itemIterator = 0; // GUESSED NAME
    for (U32 i = 0; i < xGroupGetCount(group); i++) {
        xBase* b = xGroupGetItemPtr(group, i);
        if (b == NULL || b->baseType == eBaseTypeDispatcher || b == control)
            continue;

        items[itemIterator++] = (zUIText*)b;
    }

    movies = (U32*)zUIAllocStaticMemory(sizeof(MOVIE_MANAGER_FMV_LIST));
    maxMovies = 0;
    selectedMovie = 0;
    displayIndex = 0;
    activeItem = 0;
}

bool zUICustomMovieManager::HandleEvent(xBase* from, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventUISignalActivateScreen:
        selectedMovie = 0;
        maxMovies = 0;
        for (U32 i = 0; i < ARRAY_LENGTH(MOVIE_MANAGER_FMV_LIST); i++) {
            if (unlockedMovies[MOVIE_MANAGER_FMV_LIST[i]]) {
                movies[maxMovies++] = MOVIE_MANAGER_FMV_LIST[i];
            }
        }

        activeItem = 0;
        displayIndex = 0;
        break;

    case eEventUISelect:
        for (S32 i = 0; i < numItems; i++) {
            if (from != items[i])
                continue;

            selectedMovie = displayIndex + i;
#if IN_JUL19
            char buffer[32]; // GUESSED NAME
            sprintf(buffer, "UI IMAGE BONUS VIDEO %d", movies[selectedMovie]);
            U32 id = xStrHash(buffer); // GUESSED NAME
            activeItem = i;
            control->SetTexture(id);
#else
            activeItem = i;
            UpdateMovie();
#endif
            return false;
        }

        UpdateText();

        items[activeItem]->HandleEvent(ui, eEventUIFocusOn_Select);
        items[activeItem]->Signal(eEventUIFocusOn_Select);
        break;

    case eEventUISignalUp:
        if (displayIndex > 0) {
            displayIndex--;
            UpdateText();
            items[activeItem]->HandleEvent(ui, eEventUIFocusOn_Select);
            items[activeItem]->Signal(eEventUIFocusOn_Select);
            items[activeItem]->Signal(eEventSuccess);
        } else {
            items[activeItem]->Signal(eEventFailure);
        }
        break;

    case eEventUISignalDown:
        if (displayIndex + numItems < maxMovies) {
            displayIndex++;
            UpdateText();
            items[activeItem]->HandleEvent(ui, eEventUIFocusOn_Select);
            items[activeItem]->Signal(eEventUIFocusOn_Select);
            items[activeItem]->Signal(eEventSuccess);
        } else {
            items[activeItem]->Signal(eEventFailure);
        }
        break;

    case eEventPadPressX:
        for (S32 i = 0; i < numItems; i++) {
            if (from != items[i])
                continue;

#if !IN_JUL19
            activeItem = i;
            control->StopMovie();
#endif

            F32 params[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
            params[0] = movies[displayIndex + i];
            zEntEvent(ui, dispatcher, eEventPlayMovie, params, NULL, 0);

#if !IN_JUL19
            UpdateMovie();
#endif
            break;
        }
        break;
    }

    return true;
}

void zUICustomMovieManager::UpdateText()
{
    char* dest = nameBuffer;
    *dest = '\0';

    for (S32 i = 0; i < numItems; i++) {
        if (displayIndex + i < maxMovies) {
            S32 realItem = movies[displayIndex + i];

            char buffer[32];
            sprintf(buffer, "UI TXT BONUS VIDEO %d", realItem);

            const char* str = xTextFindString(xStrHash(buffer));
            if (!str) {
                str = "";
            }

            items[i]->SetText(BreakString(dest, str));
            items[i]->visible = true;
        } else {
            items[i]->SetText("");
            items[i]->visible = false;
        }
    }

    ui->Signal(displayIndex > 0 ? eEventUISignalLess : eEventUISignalNoLess);
    ui->Signal(displayIndex + numItems < maxMovies ? eEventUISignalMore : eEventUISignalNoMore);
}

// GUESSED NAMES: locals
void zUICustomMovieManager::UpdateMovie()
{
    char buffer[32];
    sprintf(buffer, "UI IMAGE BONUS VIDEO %d", movies[selectedMovie]);
    U32 id = xStrHash(buffer);
    control->SetTexture(id);
}

zUICustomArtworkManager::zUICustomArtworkManager(zUI* ui) : zUICustom(ui)
{
}

void zUICustomArtworkManager::Init()
{
    xGroup* group = (xGroup*)zSceneFindObject(ui->asset->customWidget);

    items = NULL;
#if !IN_JUL19
    control = NULL;
    bigControl = NULL;
    bigTextControl = NULL;
    nextDescription = NULL;
#endif

    numItems = 0;
    for (U32 i = 0; i < xGroupGetCount(group); i++) {
        xBase* b = xGroupGetItemPtr(group, i);
        if (b == NULL)
            continue;

#if !IN_JUL19
        if (b->baseType == eBaseTypeUIText) {
            bigTextControl = (zUIText*)b;
            continue;
        }
#endif

        zUIImage* ui = (zUIImage*)b;

#if IN_JUL19
        if (ui->asset->customWidget) {
#else
        if (ui->asset->customWidget == 1) {
#endif
            control = ui;
            continue;
        }
#if !IN_JUL19
        if (ui->asset->customWidget == 2) {
            bigControl = ui;
            continue;
        }
#endif

        numItems++;
    }

    items = (zUIImage**)zUIAllocStaticMemory(numItems * sizeof(zUIImage*));

    S32 itemIterator = 0;
    for (U32 i = 0; i < xGroupGetCount(group); i++) {
        xBase* b = xGroupGetItemPtr(group, i);
#if IN_JUL19
        if (b == NULL || b == control)
#else
        if (b == NULL || b == control || b == bigControl || b->baseType == eBaseTypeUIText)
#endif
            continue;

        zUIImage* image = (zUIImage*)b;
        items[itemIterator++] = image;
    }

    selectedArtwork = 0;
    displayIndex = 0;
    activeItem = 0;
    timeBeforeScroll = 0.0f;
    delayScroll = false;
}

bool zUICustomArtworkManager::HandleEvent(xBase* from, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
#if !IN_JUL19
    case eEventInvisible:
    case eEventUISignalDeactivateScreen:
    case eEventUISignalDeactivatedScreen:
        timeBeforeScroll = 0.0f;
        delayScroll = false;
        nextDescription = NULL;
        break;
#endif

    case eEventUISignalActivateScreen:
        selectedArtwork = 0;
        activeItem = 0;
        displayIndex = 0;
        timeBeforeScroll = 0.0f;
        delayScroll = false;
        break;

    case eEventUISelect:
        for (S32 i = 0; i < numItems; i++) {
            if (from != items[i])
                continue;

            selectedArtwork = displayIndex + i;

#if IN_JUL19
            char buffer[32];
            if (unlockedBonus[selectedArtwork])
                sprintf(buffer, "UI BONUS %d", selectedArtwork + 1);
            else
                strcpy(buffer, "UI BONUS NO");
#else
            char buffer[32], textBuffer[48];
            strcpy(buffer, "UI BONUS ");
            AddArtworkIndex(buffer, selectedArtwork);
            strcpy(textBuffer, "UI TXT BONUS DESCRIPTION ");
            AddArtworkIndex(textBuffer, selectedArtwork);
#endif
            activeItem = i;

            control->SetTexture(xStrHash(buffer));
#if !IN_JUL19
            if (bigControl)
                bigControl->SetTexture(xStrHash(buffer));
            if (bigTextControl) {
                nextDescription = xTextFindString(textBuffer);
                if (!nextDescription)
                    nextDescription = "";
                lastDescriptionValid = nextDescription[0] != '\0';
            }
#endif
            return false;
        }

        UpdateImages();

        items[activeItem]->HandleEvent(ui, eEventUIFocusOn_Select);
        items[activeItem]->Signal(eEventUIFocusOn_Select);
        break;

    case eEventUISignalUp:
        if (timeBeforeScroll > 0.0f) {
            lastScrollUp = true;
            delayScroll = true;
            break;
        }

        timeBeforeScroll = ARTWORK_SCROLL_TIMER;

        if (displayIndex > 0) {
            displayIndex--;
            UpdateImages();

            items[activeItem]->HandleEvent(ui, eEventUIFocusOn_Select);
            items[activeItem]->Signal(eEventUIFocusOn_Select);

            items[activeItem]->Signal(eEventSuccess);
        } else
            items[activeItem]->Signal(eEventFailure);
        break;

    case eEventUISignalDown:
        if (timeBeforeScroll > 0.0f) {
            lastScrollUp = false;
            delayScroll = true;
            break;
        }

        timeBeforeScroll = ARTWORK_SCROLL_TIMER;

        if (displayIndex + numItems < TOTAL_BONUS) {
            displayIndex++;
            UpdateImages();

            items[activeItem]->HandleEvent(ui, eEventUIFocusOn_Select);
            items[activeItem]->Signal(eEventUIFocusOn_Select);

            items[activeItem]->Signal(eEventSuccess);
        } else
            items[activeItem]->Signal(eEventFailure);
        break;

#if !IN_JUL19
    case eEventUISignalEnlargeWindow:
        if (bigTextControl)
            bigTextControl->Signal(lastDescriptionValid ? eEventSuccess : eEventFailure);
#endif
    }

    return true;
}

void zUICustomArtworkManager::PreUpdate(F32 dt)
{
    if (timeBeforeScroll > 0.0f) {
        timeBeforeScroll -= dt;
        if (timeBeforeScroll <= 0.0f) {
            timeBeforeScroll = 0.0f;
#if IN_JUL19
            if (delayScroll) {
#else
            if (delayScroll && items[0]->visible) {
#endif
                HandleEvent(NULL, lastScrollUp ? eEventUISignalUp : eEventUISignalDown, NULL, NULL, 0);
                delayScroll = false;
            }
        }
    }

#if !IN_JUL19
    if (nextDescription && control->GetTexture().IsReady()) {
        bigTextControl->SetText(nextDescription);
        if (bigControl && bigControl->visible)
            bigTextControl->Signal(lastDescriptionValid ? eEventSuccess : eEventFailure);
        nextDescription = NULL;
    }
#endif
}

void zUICustomArtworkManager::UpdateImages()
{
    for (S32 i = 0; i < numItems; i++) {
        S32 realItem = i + displayIndex;
        char buffer[32];

#if IN_JUL19
        if (unlockedBonus[realItem])
            sprintf(buffer, "UI BONUS THUMB %d", realItem + 1);
        else
            strcpy(buffer, "UI BONUS THUMB NO");
#else
        strcpy(buffer, "UI BONUS THUMB ");
        AddArtworkIndex(buffer, realItem);
#endif

        items[i]->SetTexture(xStrHash(buffer));
#if IN_JUL19
        items[i]->visible = true;
#endif
    }

    ui->Signal(displayIndex > 0 ? eEventUISignalLess : eEventUISignalNoLess);
    ui->Signal(displayIndex + numItems < TOTAL_BONUS ? eEventUISignalMore : eEventUISignalNoMore);
}

#if !IN_JUL19
void zUICustomArtworkManager::AddArtworkIndex(char* buffer, S32 index)
{
    static S32 translationTable[TOTAL_BONUS] = {
        -1, 1, 2, 3, 4, 5, 6, 7, 8, 9,
        10, 11, 12, 13, 14, 15, 16, 17, 18, 19,
        20, 21, 22, 23, 24, 25, 26, 27, 28, 29,
        30, 31, -2, 33, 36, 42, 44, 45, 47, 48,
        50, 51, 35, 52, 53, 54, 55, 56, 57, 58,
        59, 60, 61, 62, 63, 64, 65, 66, 67, 68,
        69, 70, 71, 72, 73, 74, 75, 76, 77
    };

    buffer += strlen(buffer);
    S32 realIndex = translationTable[index];
    S32 unlockIndex = index == 0 ? 0 : (U32)index <= 31 ? index - 1 : index == 32 ? 0 : index - 2;

    switch (realIndex) {
    case -1:
        strcpy(buffer, "HI");
        break;
    case -2:
        strcpy(buffer, "PIXAR");
        break;
    default:
        if (unlockedBonus[unlockIndex])
            sprintf(buffer, "%d", realIndex);
        else
            sprintf(buffer, "NO %d", index % 2 + 1);
    }
}
#endif

namespace
{
    bool zUIIncrediblesIsBattleMode(U32 sceneID)
    {
        return (sceneID & 0xFFFF0000) == IDTAG('B','M',0,0);
    }
}

void zUIIncrediblesInitINI(xIniFile* ini)
{
    sceneUnlockAll = xIniGetInt(ini, "UnlockAll", 0) != 0;

    strcpy(scenes[0].levelCode, "XXXX");
#if IN_JUL19
    scenes[0].flags = SCENEFLAGS_VISITED;
#else
    scenes[0].flags = SCENEFLAGS_COMPLETED;
#endif
    scenes[0].mapX = 0;
    scenes[0].mapY = 0;

#if IN_JUL19
    numScenes = 1;
#else
    numScenes = APPLE_DEMO ? 2 : 1;
#endif

    for (S32 i = 1;; i++) {
        char buffer[32];
        sprintf(buffer, "Scene%02d", i);
        const char* str = xIniGetString(ini, buffer, NULL);
        if (!str) {
            break;
        }

        const char* end = str;
        while (*end && *end != ',') {
            end++;
        }
        if (*end) {
            end++;
        }

        U32 levelCodeLength = end - str > 4 ? 4 : end - str;
        memcpy(scenes[i].levelCode, str, levelCodeLength);
        scenes[i].levelCode[levelCodeLength] = '\0';

        char number[16];
        str = end;
        while (isspace(*str)) {
            str++;
        }
        end = str;
        while (*end && *end != ',') {
            end++;
        }
        if (*end) {
            end++;
        }
        memcpy(number, str, end - str);
        number[end - str] = '\0';
        scenes[i].mapX = atoi(number);

        str = end;
        while (isspace(*str)) {
            str++;
        }
        end = str;
        while (*end && *end != ',') {
            end++;
        }
        if (*end) {
            end++;
        }
        memcpy(number, str, end - str);
        number[end - str] = '\0';
        scenes[i].mapY = atoi(number);

        scenes[i].flags = 0;
        allsoaklevels[i - 1] = scenes[i].levelCode;
        numScenes = i + 1;
    }

    allsoaklevels[numScenes - 1] = NULL;

    strcpy(sceneBaseName, xIniGetString(ini, "SceneBaseName", ""));
    strcpy(sceneBaseDescription, xIniGetString(ini, "SceneBaseDescription", ""));
    strcpy(sceneBaseImage, xIniGetString(ini, "SceneBaseImage", ""));
}

void zUIIncrediblesStartup()
{
    xtextbox::register_tags(newTags, ARRAY_LENGTH(newTags));
    zUIIncrediblesResetGame();
}

void zUIIncrediblesInit()
{
    zScene* scene = globals.sceneCur;

    for (S32 i = 0; i < numScenes; i++) {
        char full[64];
        U32 len;

        sprintf(full, "%s %s", sceneBaseName, scenes[i].levelCode);
        len = 0;
        scenes[i].levelName = xTextFindString(full, &len);
        if (!scenes[i].levelName) {
            scenes[i].levelName = "";
        }
        scenes[i].levelNameLength = len;

        sprintf(full, "%s %s", sceneBaseDescription, scenes[i].levelCode);
        len = 0;
        scenes[i].levelDescription = xTextFindString(full, &len);
        if (!scenes[i].levelDescription) {
            scenes[i].levelDescription = "";
        }
        scenes[i].levelDescriptionLength = len;

        sprintf(full, "%s %s", sceneBaseImage, scenes[i].levelCode);
        scenes[i].imageID = xStrHash(full);
    }

    sceneCurrent = 0;

    for (S32 i = 1; i < numScenes; i++) {
        const char* lc = scenes[i].levelCode;
        if (globals.sceneCur->sceneID == IDTAG(lc[0], lc[1], lc[2], lc[3])) {
            sceneCurrent = (S16)i;
#if IN_JUL19
            scenes[i].flags |= SCENEFLAGS_VISITED;
#endif
            if (i > latestScene) {
                latestScene = i;
            }
            break;
        }
    }

#if IN_JUL19
    sceneCheckPointTotal = 0;
#else
    isBM01 = globals.sceneCur->sceneID == IDTAG('B','M','0','1');
#endif
    sceneCheckPointHit = 0;

#if !IN_JUL19
    if (globals.sceneCur && globals.sceneCur->parameters && globals.sceneCur->parameters->numCheckpoints) {
        sceneCheckPointTotal = globals.sceneCur->parameters->numCheckpoints;
        return;
    }

    sceneCheckPointTotal = 0;
#endif

    for (S32 i = 0; i < scene->num_trigs; i++) {
        xEnt* trigger = scene->trigs[i];
        for (S32 j = 0; j < trigger->linkCount; j++) {
            if (trigger->link[j].dstEvent == eEventDispatcher_StoreCheckPoint) {
                sceneCheckPointTotal++;
            }
        }
    }

    zScript* script = (zScript*)scene->baseList[eBaseTypeScript];
    for (S32 i = 0; i < scene->baseCount[eBaseTypeScript]; i++) {
        const xScriptAsset* asset = (script++)->tasset;
        const xScriptEventAsset* event = (const xScriptEventAsset*)(asset + 1);
        for (S32 j = 0; j < (S32)asset->eventCount; j++) {
            if ((event++)->paramEvent == eEventDispatcher_StoreCheckPoint) {
                sceneCheckPointTotal++;
            }
        }
    }
}

void zUIIncrediblesResetGame()
{
#if !IN_JUL19
    unlockCheatOn = false;
#endif

    for (S32 i = 1; i < numScenes; i++) {
#if IN_JUL19
        scenes[i].flags = sceneUnlockAll ? SCENEFLAGS_VISITED | SCENEFLAGS_BONUS : 0;
#else
        scenes[i].flags = sceneUnlockAll ? SCENEFLAGS_COMPLETED : 0;
        scenes[i].bonusCount = 0;
#endif
    }

#if !IN_JUL19
    battleModeBonusCount = 0;
#endif

    for (S32 i = 0; i < MOVIES_COUNT; i++)
        unlockedMovies[i] = sceneUnlockAll;

    for (S32 i = 0; i < ARRAY_LENGTH(unlockedBonus); i++)
        unlockedBonus[i] = sceneUnlockAll;

#if IN_JUL19
    latestScene = 1;
#else
    latestScene = sceneUnlockAll ? numScenes : 1;
#endif
}

void zUIIncrediblesSceneSetup()
{
    SCENE_STATUS_BONUS = xTextFindString("UI TXT SCENE STATUS BONUS");
}

U32 zUIIncrediblesGetTotalCheckpoints()
{
    return sceneCheckPointTotal;
}

U32 zUIIncrediblesGetHitCheckpoints()
{
    return sceneCheckPointHit;
}

void zUIIncrediblesWarp(xCounter* counter)
{
    U32 sceneCode = IDTAG(
        scenes[counter->count].levelCode[0], scenes[counter->count].levelCode[1],
        scenes[counter->count].levelCode[2], scenes[counter->count].levelCode[3]);
    zUIIncrediblesWarp(sceneCode);
}

void zUIIncrediblesWarpDirect(U32 sceneIndex)
{
    U32 sceneCode = IDTAG(
        scenes[sceneIndex].levelCode[0], scenes[sceneIndex].levelCode[1],
        scenes[sceneIndex].levelCode[2], scenes[sceneIndex].levelCode[3]);
    zUIIncrediblesWarp(sceneCode);
}

void zUIIncrediblesWarp(U32 sceneCode)
{
    zLoadingScreen::UnSetShowStats();

    static zPortal portal;
    static xPortalAsset portalAsset;
    memset(&portalAsset, 0, sizeof(portalAsset));
    portalAsset.baseType = eBaseTypePortal;
    portalAsset.assetCameraID = HASH_START;
    portalAsset.assetMarkerID = HASH_WARP_MARKER;
    portalAsset.sceneID = sceneCode;
    zMusicKill();
    xTextureManager::Get().FreeMemory();
    zPortalInit(&portal, &portalAsset);
    zSceneSwitch(&portal, 1);
    if (sceneCode != SCENE_ID_MNU_START)
        zGameStateSwitchEvent(eEventDispatcher_SetGameState_SceneSwitch);
    else {
#if !IN_JUL19
        if (globals.sceneCur->sceneID != IDTAG('H','S','0','1') || !zNPC::gOm10Defeated) {
#endif
            zGameStateSwitchEvent(eEventDispatcher_SetGameState_Exit);
#if !IN_JUL19
            zUIIncrediblesResetGame();
        } else {
            gExitAfterPause = true;
        }
#endif
    }
}

void zUIIncrediblesHitCheckPoint()
{
    sceneCheckPointHit++;
}

void zUIIncrediblesPlayedMovie(S32 index)
{
    if (index >= 0 && index < MOVIES_COUNT)
        unlockedMovies[index] = true;
}

void zUIIncrediblesOpenBonus(S32 index)
{
#if !IN_JUL19
    if (!unlockedBonus[index]) {
        if (isBM01) {
            battleModeBonusCount++;
        } else {
            scenes[sceneCurrent].bonusCount++;
        }
    }
#endif
    unlockedBonus[index] = true;

#if !IN_JUL19
    if (index >= ARRAY_LENGTH(unlockedBonus) - ARRAY_LENGTH(BONUS_FMV_LIST)) {
        zUIIncrediblesPlayedMovie(BONUS_FMV_LIST[index - (ARRAY_LENGTH(unlockedBonus) - ARRAY_LENGTH(BONUS_FMV_LIST))]);
    }
#endif
}

#if IN_JUL19
void zUIIncrediblesFlagLevel()
{
    scenes[sceneCurrent].flags |= SCENEFLAGS_BONUS;
}
#endif

void zUIIncrediblesSave(xSerial* serial)
{
#if IN_JUL19
    for (S32 i = 0; i < numScenes; i++) {
#else
    for (S32 i = 1; i < numScenes; i++) {
#endif
        serial->Write(scenes[i].flags);
#if !IN_JUL19
        serial->Write(scenes[i].bonusCount);
#endif
    }

#if IN_JUL19
    U32 movies = 0;
    for (S32 i = 0; i < MOVIES_COUNT; i++) {
        if (unlockedMovies[i]) {
            movies |= 1 << i;
        }
    }
    serial->Write(movies);
#else
    serial->Write(battleModeBonusCount);

    for (U32 i = 0; i < MOVIES_COUNT; i++) {
        U8 b = unlockedMovies[i] ? (U8)1 : (U8)0;
        serial->Write(b);
    }
#endif

    const U32 TOTAL_BONUS_CONST = ARRAY_LENGTH(unlockedBonus);
    const U32 INDEX_COUNT = (TOTAL_BONUS_CONST + 31) / 32;
    U32 index[INDEX_COUNT];
    for (S32 i = 0; i < INDEX_COUNT; i++) {
        index[i] = 0;
    }

    for (S32 i = 0; i < TOTAL_BONUS_CONST; i++) {
        if (unlockedBonus[i]) {
            index[i >> 5] |= 1 << (i & 31);
        }
    }

    for (S32 i = 0; i < INDEX_COUNT; i++) {
        serial->Write(index[i]);
    }

#if !IN_JUL19
    serial->Write_b1((U32)globals.invertJoystick);
    serial->Write_b1((U32)globals.invertCameraX);
    serial->Write_b1((U32)globals.invertCameraY);
    serial->Write(curr_content_sceneID);
    serial->Write(curr_content_playerID);
    serial->Write((U32)gBattleCheat);
#endif
}

#if IN_JUL19
static S32 pause_type;

S32 zUIIncrediblesGetPauseType() { return pause_type; }

void zUIIncrediblesSetPauseType(S32 type)
#else
static ePauseType pause_type;

ePauseType zUIIncrediblesGetPauseType() { return pause_type; }

void zUIIncrediblesSetPauseType(ePauseType type)
#endif
{
    pause_type = type;
}

#if IN_JUL19
static void zUIIncrediblesUnlockUpToLatest()
{
    for (S32 i = 1; i < numScenes; i++) {
        if (sceneUnlockAll || i <= latestScene) {
            scenes[i].flags |= SCENEFLAGS_VISITED;
        } else {
            scenes[i].flags = 0;
        }
    }
}
#endif

void zUIIncrediblesLoad(xSerial* serial)
{
#if !IN_JUL19
    if (!zUIIncrediblesIsBattleMode(globals.sceneCur->sceneID)) {
        stageBeforeBattleMode = globals.sceneCur->sceneID;
    }
#endif

#if IN_JUL19
    for (S32 i = 0; i < numScenes; i++) {
#else
    for (S32 i = 1; i < numScenes; i++) {
#endif
        serial->Read(&scenes[i].flags);
#if !IN_JUL19
        serial->Read(&scenes[i].bonusCount);
#endif
    }

#if IN_JUL19
    U32 movies;
    serial->Read(&movies);
    for (S32 i = 0; i < MOVIES_COUNT; i++) {
        unlockedMovies[i] = movies & (1 << i);
    }
#else
    serial->Read(&battleModeBonusCount);

    for (U32 i = 0; i < MOVIES_COUNT; i++) {
        U8 b;
        serial->Read(&b);
        unlockedMovies[i] = b;
    }
#endif

    const U32 TOTAL_BONUS_CONST = ARRAY_LENGTH(unlockedBonus);
    const U32 INDEX_COUNT = (TOTAL_BONUS_CONST + 31) / 32;
    U32 index[INDEX_COUNT];
    for (S32 i = 0; i < INDEX_COUNT; i++) {
        serial->Read(&index[i]);
    }

    for (S32 i = 0; i < TOTAL_BONUS_CONST; i++) {
        unlockedBonus[i] = index[i >> 5] & (1 << (i & 31));
    }

#if IN_JUL19
    if (updateUnlock) {
        zUIIncrediblesSetLatestSceneToCur();
        updateUnlock = false;
    }

    zUIIncrediblesUnlockUpToLatest();
#else
    S32 val = 0;
    serial->Read_b1(&val);
    globals.invertJoystick = val ? true : false;
    serial->Read_b1(&val);
    globals.invertCameraX = val ? true : false;
    serial->Read_b1(&val);
    globals.invertCameraY = val ? true : false;
    serial->Read(&curr_content_sceneID);
    serial->Read(&curr_content_playerID);
    zConfig_setScenePlayer_MapEntry_Fixed(curr_content_sceneID, curr_content_playerID, 0);

    U32 cheat;
    serial->Read(&cheat);
    gBattleCheat = cheat;
    zUIIncrediblesSetLatestSceneFromSave();
#endif
}

#if IN_JUL19
// GUESSED NAMES: locals
void zUIIncrediblesSetLatestSceneToCur()
{
    for (S32 i = 1; i < numScenes; i++) {
        const char* lc = scenes[i].levelCode;
        if (globals.sceneCur->sceneID == IDTAG(lc[0], lc[1], lc[2], lc[3])) {
            latestScene = i;
            return;
        }
    }
}
#endif

void zUIIncrediblesSetUpdateUnlock()
{
    updateUnlock = true;
}

#if !IN_JUL19
void zUIIncrediblesSetLatestSceneFromSave()
{
    for (latestScene = 1; latestScene < numScenes; latestScene++) {
        if (!(scenes[latestScene].flags & SCENEFLAGS_COMPLETED)) {
            return;
        }
    }
}
#endif

U32 zUIIncrediblesGetGameProgress()
{
    return 100.0f * ((F32)(latestScene - 1) / (numScenes - 1)) + 0.5f;
}

#if !IN_JUL19
bool zUIIncrediblesSceneIsCompleted(const char* level)
{
    for (S32 i = 1; i < numScenes; i++) {
        if (strcmp(scenes[i].levelCode, level) == 0) {
            return scenes[i].flags & SCENEFLAGS_COMPLETED;
        }
    }
    return false;
}
#endif

U32 zUIIncrediblesGetAutoSaveStage()
{
    if (zUIIncrediblesIsBattleMode(globals.sceneCur->sceneID)) {
        return stageBeforeBattleMode;
    }

    if (globals.sceneCur->pendingPortal) {
        return globals.sceneCur->pendingPortal->passet->sceneID;
    }
    return globals.sceneCur->sceneID;
}
