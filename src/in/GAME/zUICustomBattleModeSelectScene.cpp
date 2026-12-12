#include "xCommon.h"
#include "zUICustomBattleModeSelectScene.h"

#include "xEvent.h"
#include "xFont.h"
#include "xGroup.h"
#include "xMath.h"
#include "xString.h"
#include "xTextAsset.h"
#include "xutil.h"
#include "zConfiguration.h"
#include "zGlobals.h"
#include "zScene.h"
#include "zUIIncredibles.h"

#include <stdio.h>
#include <string.h>

namespace {

char* levelDescriptionBaseText;
char* pText;

} // namespace

U32 curr_content_sceneID;
bool bBattleSceneAvailable;
#if !IN_JUL19
bool gBattleCheat;
#endif

zUICustomBattleModeSelectSceneManager::zUICustomBattleModeSelectSceneManager(zUI* ui) : zUICustom(ui)
{
}

void zUICustomBattleModeSelectSceneManager::init_item(S32 i)
{
    items[i]->SetText("");
    items[i]->visible = false;
#if !IN_JUL19
    items[i]->selected = false;
#endif
    items[i]->locked = true;
}

void zUICustomBattleModeSelectSceneManager::Init()
{
    xGroup* group = (xGroup*)zSceneFindObject(ui->asset->customWidget);

    items = NULL;
    downloadable_content_available = false;
    numItems = 0;

    for (U32 i = 0; i < xGroupGetCount(group); i++) {
        xBase* b = xGroupGetItemPtr(group, i);
        if (b) {
            if (b->baseType == eBaseTypeDispatcher) {
                dispatcher = b;
#if IN_JUL19
            } else if (((zUI*)b)->asset->type == xStrHash("ui:image")) {
                control = (zUIImage*)b;
            } else {
#else
            } else if (b->baseType == eBaseTypeUIText) {
#endif
                numItems++;
            }
        }
    }

    items = (zUIText**)zUIAllocStaticMemory(numItems * sizeof(zUIText*));

    removeButton = NULL;

    S32 count = 0;
    for (U32 i = 0; i < xGroupGetCount(group); i++) {
        xBase* b = xGroupGetItemPtr(group, i);
#if IN_JUL19
        if (b && b->baseType != eBaseTypeDispatcher && b != control) {
            ((zUI*)b)->forcepreupdate = true;
#else
        if (b && b->baseType == eBaseTypeUIText) {
#endif
            items[count++] = (zUIText*)b;
        }
    }

    removeButton = (zUIText*)zSceneFindObject(xStrHash("UI BATTLE MODE REMOVE TEXT"));
    levelName = (zUIText*)zSceneFindObject(xStrHash("UI BATTLE MODE SCENE NAME TEXT"));
    levelDescription = (zUIText*)zSceneFindObject(xStrHash("UI BATTLE MODE SCENE DESCRIPTION TEXT"));
    image = (zUIImage*)zSceneFindObject(xStrHash("UI BATTLE MODE SCENE PIC IMAGE"));

    maxContents = 0;
    selectedContent = 0;
    displayIndex = 0;
    activeItem = 0;
    manager_available = false;
}

void zUICustomBattleModeSelectSceneManager::reset_items()
{
    U32 i;
    S32 count = numItems > maxContents ? maxContents : numItems;

    for (i = 0; i < count; i++) {
        items[i]->focus = false;
        items[i]->selected = false;
        items[i]->locked = false;
        items[i]->visible = true;
    }

    for (i = maxContents; i < numItems; i++) {
        items[i]->focus = false;
        items[i]->selected = false;
        items[i]->locked = true;
        items[i]->visible = false;
    }
}

U32 zUICustomBattleModeSelectSceneManager::get_items_focus_idx()
{
    for (U32 i = 0; i < numItems; i++) {
        if (items[i]->focus) {
            return i;
        }
    }
    return 0;
}

void zUICustomBattleModeSelectSceneManager::lockUI()
{
    if (pBattleSceneManager) {
        zUIText* text = ((zUICustomBattleModeSelectSceneManager*)pBattleSceneManager)->fromUIText;
        if (text) {
            if (bBattleSceneAvailable) {
                text->locked = false;
                zEntEvent(text, text, eEventUIBattleScenesAvailable);
            } else {
                text->locked = true;
                zEntEvent(text, text, eEventUIBattleScenesNotAvailable);
            }
        }
    }

#if !IN_JUL19
    if (((zUICustomBattleModeSelectSceneManager*)pBattleSceneManager)->manager_available) {
#endif
        levelName->SetText(battle_scenes[0].name);
        levelDescriptionBaseText = battle_scenes[0].description;
        levelDescription->SetText(pText);
        levelDescription->Signal(ui, eEventSetText);

        if (battle_scenes[0].contentType == TYPE_LOCAL) {
            char buffer[64];
#if IN_JUL19
            sprintf(buffer, "UI IMAGE BONUS VIDEO 22");
#else
            char levelCode[16];
            levelCode[0] = battle_scenes[0].filename[0];
            levelCode[1] = battle_scenes[0].filename[1];
            levelCode[2] = battle_scenes[0].filename[2];
            levelCode[3] = battle_scenes[0].filename[3];
            levelCode[4] = '\0';

            sprintf(buffer, "UI IMAGE SCENE %s", levelCode);
#endif
            U32 id = xStrHash(buffer);
            image->SetTexture(id);
        }
#if !IN_JUL19
    }
#endif
}

void zUICustomBattleModeSelectSceneManager::getBattleScenes()
{
    init_battle_scenes();
    get_default_scenes();

#if IN_JUL19
    bBattleSceneAvailable = maxContents > 0;
#else
    if (zUIIncrediblesSceneIsCompleted("NI03") || gBattleCheat) {
        bBattleSceneAvailable = true;
    } else {
        bBattleSceneAvailable = false;
    }
#endif

    lockUI();
}

bool zUICustomBattleModeSelectSceneManager::HandleEvent(xBase* from, U32 toEvent, const F32* toParam,
                                                        xBase* toParamWidget, U32 toParamWidgetID)
{
    zUICustom::HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);

    switch (toEvent) {
#if !IN_JUL19
    case eEventPadPressStart:
        ui->focus = false;
        ui->lastFocus = false;
        ui->selected = false;
        break;
    case eEventPadPressTriangle:
        break;
    case eEventUIFocusOff_Unselect:
        if (image) {
            image->StopMovie();
        }
        break;
    case eEventUIFocusOn_Select:
        reset_items();
        items[0]->HandleEvent(ui, eEventUIFocusOn_Select);
        items[0]->Signal(eEventUIFocusOn_Select);
        break;
#endif
#if IN_JUL19
    case eEventUISignalActivateScreen:
#else
    case eEventUISignalActivatedScreen:
#endif
        selectedContent = 0;
        ((zUICustomBattleModeSelectSceneManager*)pBattleSceneManager)->manager_available = true;
        items[0]->HandleEvent(ui, eEventUIFocusOff_Unselect);
        items[0]->Signal(eEventUIFocusOff_Unselect);
#if !IN_JUL19
        levelDescription->visible = true;
        levelDescription->Signal(ui, eEventSetText);
#endif
        break;
    case eEventUISignalDeactivateScreen:
        ((zUICustomBattleModeSelectSceneManager*)pBattleSceneManager)->manager_available = false;
#if !IN_JUL19
        levelDescription->visible = false;
        if (image) {
            image->StopMovie();
        }
#endif
        break;
    case eEventUISelect:
    case eEventUIMotionInFinished:
        getBattleScenes();
        activeItem = 0;
        if (((zUICustomBattleModeSelectSceneManager*)pBattleSceneManager)->manager_available) {
            ShowContent();
        }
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
        if (displayIndex + numItems < maxContents) {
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
#if IN_JUL19
        if (maxContents != 0) {
#else
        if (((zUICustomBattleModeSelectSceneManager*)pBattleSceneManager)->manager_available && maxContents != 0) {
#endif
            U32 final_idx = displayIndex + get_items_focus_idx();
            if (battle_scenes[final_idx].contentType != TYPE_NET) {
                char* filename = battle_scenes[final_idx].filename;
                curr_content_sceneID = IDTAG(filename[0], filename[1], filename[2], filename[3]);
                globals.pad0->pressed = 0;
            }
        }
        break;
    case eEventPadPressUp:
    case eEventPadPressDown:
#if !IN_JUL19
        if (((zUICustomBattleModeSelectSceneManager*)pBattleSceneManager)->manager_available) {
#endif
            ShowRemoveButton();

            S32 focus = get_items_focus_idx();
            U32 final_idx = displayIndex + focus;
#if !IN_JUL19
            if (final_idx == 0 && toEvent == eEventPadPressUp) {
                break;
            }
            if (displayIndex + focus + 1 >= MIN(numItems, maxContents) && toEvent == eEventPadPressDown) {
                break;
            }
#endif

            levelName->SetText(battle_scenes[final_idx].name);
            levelDescriptionBaseText = battle_scenes[final_idx].description;
            levelDescription->SetText(pText);

#if !IN_JUL19
            if (((zUICustomBattleModeSelectSceneManager*)pBattleSceneManager)->manager_available) {
#endif
                levelDescription->visible = true;
                levelDescription->Signal(ui, eEventSetText);

                if (battle_scenes[final_idx].contentType == TYPE_LOCAL) {
                    char buffer[64];
                    // BUG: scene 0's name, not the selected scene's code
#if IN_JUL19
                    sprintf(buffer, "UI IMAGE BONUS VIDEO %s", battle_scenes[0].name);
#else
                    sprintf(buffer, "UI IMAGE SCENE %s", battle_scenes[0].name);
#endif
                    U32 id = xStrHash(buffer);
                    image->SetTexture(id);
                }

#if IN_JUL19
                ui->Signal(final_idx > 5 ? eEventUISignalLess : eEventUISignalNoLess);
                ui->Signal(final_idx + 5 < maxContents ? eEventUISignalMore : eEventUISignalNoMore);
#else
                items[focus]->Signal(final_idx > 5 ? eEventUISignalLess : eEventUISignalNoLess);
                items[focus]->Signal(final_idx + 5 < maxContents ? eEventUISignalMore : eEventUISignalNoMore);
#endif
#if !IN_JUL19
            }
        }
#endif
        break;
    }

    return true;
}

void zUICustomBattleModeSelectSceneManager::init_battle_scenes()
{
    for (S32 i = 0; i < numItems; i++) {
        init_item(i);
    }

    maxContents = 0;
    defaultContents = 0;
    local_content_available = false;
}

void zUICustomBattleModeSelectSceneManager::get_default_scenes()
{
    U32 sceneID = IDTAG((U8)BATTLE_SCENE_PREFIX[0], (U8)BATTLE_SCENE_PREFIX[1], '0', '0');
    U32 startIdx = 0, foundID;

    while ((foundID = zConfig_findNextScene(sceneID, 2, startIdx)) != 0) {
        local_content_available = true;

        contentDetails& content = battle_scenes[maxContents++];
        content.contentType = TYPE_LOCAL;
        content.contentListIdx = -1;

        char full[64], levelCode[5];
        U32 len;

        levelCode[0] = (foundID & 0xFF000000) >> 24;
        levelCode[1] = (foundID & 0xFF0000) >> 16;
        levelCode[2] = (foundID & 0xFF00) >> 8;
        levelCode[3] = foundID & 0xFF;
        levelCode[4] = '\0';

        sprintf(full, "%s %s", sceneBaseName, levelCode);
        const char* sceneName = xTextFindString(full, &len);
        if (sceneName) {
            sprintf(content.name, "%s", sceneName);
        } else {
            sprintf(content.name, "Battle Mode Scene%u", maxContents - 1);
        }

        sprintf(content.filename, "%s", levelCode);

        sprintf(full, "%s %s", sceneBaseDescription, levelCode);
        const char* sceneDescription = xTextFindString(full, &len);
        if (sceneDescription) {
            sprintf(content.description, "%s", sceneDescription);
        } else {
            sprintf(content.description, "Battle Mode Scene%u Temporary Description", maxContents - 1);
        }

        startIdx++;
    }
}

void zUICustomBattleModeSelectSceneManager::ShowRemoveButton()
{
    if (battle_scenes[displayIndex + get_items_focus_idx()].contentType == TYPE_NET) {
#if !IN_JUL19
        U32 sceneID = globals.sceneCur->sceneID;
        U8 c0 = sceneID >> 24;
        U8 c1 = sceneID >> 16;
        if (BATTLE_SCENE_PREFIX[0] == c0 && BATTLE_SCENE_PREFIX[1] == c1) {
            removeButton->visible = false;
        } else {
#endif
            removeButton->visible = true;
#if !IN_JUL19
        }
#endif
    } else {
        removeButton->visible = false;
    }
}

void zUICustomBattleModeSelectSceneManager::ShowContent()
{
    if (maxContents != 0) {
        displayIndex = selectedContent - activeItem;
        if (displayIndex < 0) {
            activeItem += displayIndex;
            displayIndex = 0;
        }

        UpdateText();
        items[activeItem]->HandleEvent(ui, eEventUIFocusOn_Select);
        items[activeItem]->Signal(eEventUIFocusOn_Select);
        ShowRemoveButton();
    }
}

void zUICustomBattleModeSelectSceneManager::PreUpdate(F32 dt)
{
    zUICustom::PreUpdate(dt);
}

void zUICustomBattleModeSelectSceneManager::UpdateText()
{
    S32 count = MIN(numItems, maxContents);
    for (S32 i = 0; i < count; i++) {
        if (displayIndex + i < maxContents) {
            items[i]->SetText(battle_scenes[displayIndex + i].name);
            items[i]->visible = true;
            items[i]->locked = false;
        } else {
            init_item(i);
        }
    }
}

zUICustomBattleModeDescriptionScroller::zUICustomBattleModeDescriptionScroller(zUI* ui) : zUICustom(ui)
{
}

void zUICustomBattleModeDescriptionScroller::Reset()
{
    currentTime = 0.0f;
    baseText = ((zUIText*)ui)->GetText();
    buffer[0] = '\0';
    ((zUIText*)ui)->SetText(buffer);
    running = baseText != NULL;
}

void zUICustomBattleModeDescriptionScroller::PreUpdate(F32 dt)
{
    if (running) {
        S32 numCharacters = currentTime * 200.0f;
        S32 length = textstrlen(baseText);

        const S32 CHARS = 6;

        if (numCharacters >= length + CHARS) {
            strcpy(buffer, baseText);
            running = false;
            return;
        }

        char* outDest = buffer;
        const char* outSource = baseText;
        if (numCharacters > CHARS) {
            textstrncpy(outDest, baseText, numCharacters - CHARS, &outDest, &outSource);
        }

        S32 start = numCharacters > CHARS ? 0 : CHARS - numCharacters;
        for (S32 i = start; i < CHARS; i++) {
            const F32 alpha = 1.0f - 1.0f / CHARS;
            sprintf(outDest, "{a=%.2f}{sa=%.2f}", alpha, alpha);
            outDest += strlen(outDest);
            textstrncpy(outDest, outSource, 1, &outDest, &outSource);
        }
        strcpy(outDest, "{a=0}{sa=0}");
        strcat(outDest, outSource);

        currentTime += dt;
    }
}

bool zUICustomBattleModeDescriptionScroller::HandleEvent(xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventSetText:
        currentTime = 0.0f;
        buffer[0] = '\0';
        baseText = levelDescriptionBaseText;
        running = baseText != NULL;
        pText = buffer;
        return false;
    }
    return true;
}

void zUIIncredibles_IsBattleScene(zUI* ui)
{
    zEntEvent(ui, eEventUIBattleSceneNo);

    U32 sceneID = globals.sceneCur->sceneID;
    U8 c0 = sceneID >> 24;
    U8 c1 = sceneID >> 16;
    if (BATTLE_SCENE_PREFIX[0] == c0 && BATTLE_SCENE_PREFIX[1] == c1) {
        ui->current.color.a = 0x37;
        zEntEvent(ui, eEventUIBattleSceneYes);
    } else {
        ui->current.color.a = 0xFF;
        zEntEvent(ui, eEventUIBattleSceneNo);
    }
}
