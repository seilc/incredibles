#ifndef ZUICUSTOMBATTLEMODESELECTSCENE_H
#define ZUICUSTOMBATTLEMODESELECTSCENE_H

#include "zUICustomBattleModeSelectPlayer.h"

class zUICustomBattleModeSelectSceneManager : public zUICustom
{
public:
    struct contentDetails
    {
        char name[128];
        char filename[128];
        char description[128];
        char moviename[128];
        enCONTENT_TYPE contentType;
#if !IN_JUL19
        enCONTENT_STATE contentState;
#endif
        S32 contentListIdx;
    };

    zUICustomBattleModeSelectSceneManager(zUI* ui);

    void init_item(S32 i);
    void Init();
    void reset_items();
    U32 get_items_focus_idx();
    void lockUI();
    void getBattleScenes();
    bool HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                     U32 toParamWidgetID);
    void init_battle_scenes();
    void get_default_scenes();
    void ShowRemoveButton();
    void ShowContent();
    void PreUpdate(F32 dt);
    void UpdateText();

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    bool IsForcePreUpdate()
    {
        return true;
    }
#endif

    S32 numItems;
    zUIText** items;
    zUIText* removeButton;
    xBase* dispatcher;
#if IN_JUL19
    zUIImage* control;
#endif
    zUIText* levelName;
    zUIText* levelDescription;
    zUIText* fromUIText;
    zUIImage* image;
    zUI* fromUI;
    contentDetails battle_scenes[128];
    S32 maxContents;
    S32 defaultContents;
    S32 activeItem;
    S32 selectedContent;
    S32 displayIndex;
    bool downloadable_content_available;
    bool local_content_available;
    bool manager_available;
};

class zUICustomBattleModeDescriptionScroller : public zUICustom
{
public:
    zUICustomBattleModeDescriptionScroller(zUI* ui);

    void Reset();
    void PreUpdate(F32 dt);
    bool HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                     U32 toParamWidgetID);

private:
    const char* baseText;
    char buffer[384];
    F32 currentTime;
    bool running;
};

extern U32 curr_content_sceneID;
extern bool bBattleSceneAvailable;
extern bool gBattleCheat;

void zUIIncredibles_IsBattleScene(zUI*);

#endif
