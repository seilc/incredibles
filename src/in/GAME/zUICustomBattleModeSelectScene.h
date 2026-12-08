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
        enCONTENT_STATE contentState;
        S32 contentListIdx;
    };

    zUICustomBattleModeSelectSceneManager(zUI* ui);

    void getBattleScenes();

    S32 numItems;
    zUIText** items;
    zUIText* removeButton;
    xBase* dispatcher;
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
