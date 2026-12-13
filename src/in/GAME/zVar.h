#ifndef ZVAR_H
#define ZVAR_H

#include "types.h"

struct substr;

// zVarEntry::entry
// GUESSED NAMES
enum
{
    eVarEntrySndMode,
    eVarEntrySndMusicVol,
    eVarEntrySndFXVol,
    eVarEntryMCAvailable,
    eVarEntryVibrationOn,
    eVarEntrySubtitlesOn,
    eVarEntryCurrentSceneLetter,
    eVarEntryCurrentRoom,
    eVarEntryDate,
    eVarEntryHour,
    eVarEntryMinute,
    eVarEntryCounterValue,
    eVarEntryIsEnabled,
    eVarEntryIsVisible,
    eVarEntryTimerSecondsLeftValue,
    eVarEntryTimerMilliSecondsLeftValue,
    eVarEntryIsMNUS,
    eVarEntryDemoType,
    eVarEntryIsReferenceNULL,
    eVarEntryHitCheckpoints,
    eVarEntryTotalCheckpoints,
    eVarEntryPauseType,
    eVarEntryUserSelectsYes,
    eVarEntryUserSelectsNo,
    eVarEntryUserSelectsBack,
#if !IN_JUL19
    // GUESSED NAMES
    eVarEntryPlayerType,
    eVarEntryIsSignedIn,
    eVarEntryPendingFriendRequest,
    eVarEntryPendingGameInvite,
    eVarEntryStriaghtToMainMenuOnXbox,
    eVarEntryShowEnglishVideos,
#endif
    eVarEntryCount // GUESSED NAME
};

struct zVarEntry
{
    U32 entry;
    U32 varNameID;
    char* varName;
    U32 (*varCB)(void*);
};

extern zVarEntry zVarEntryTable[];
extern S32 bad_card_needed;
extern S32 bad_card_available;

#if !IN_JUL19
U32 zVarEntryCB_IsSignedIn(void*);
U32 zVarEntryCB_PendingFriendRequest(void*);
U32 zVarEntryCB_PendingGameInvite(void*);
#endif
void var_init();
const char* var_text(const substr& name);
void zVarInit(zVarEntry* table);
void zVarNewGame();
U32 zVarEntryCB_SndMode(void* = NULL);
U32 zVarEntryCB_SndMusicVol(void* = NULL);
U32 zVarEntryCB_SndFXVol(void* = NULL);
U32 zVarEntryCB_MCAvailable(void*);
U32 zVarEntryCB_VibrationOn(void*);
U32 zVarEntryCB_SubtitlesOn(void*);
U32 zVarEntryCB_CurrentSceneLetter(void*);
U32 zVarEntryCB_CurrentRoom(void*);
U32 zVarEntryCB_Date(void*);
U32 zVarEntryCB_Hour(void*);
U32 zVarEntryCB_Minute(void*);
U32 zVarEntryCB_CounterValue(void* context);
U32 zVarEntryCB_IsEnabled(void* context);
U32 zVarEntryCB_IsVisible(void* context);
U32 zVarEntryCB_TimerSecondsLeftValue(void* context);
U32 zVarEntryCB_TimerMilliSecondsLeftValue(void* context);
U32 zVarEntryCB_IsMNUS(void*);
U32 zVarEntryCB_UserSelectsYes(void*);
U32 zVarEntryCB_UserSelectsNo(void*);
U32 zVarEntryCB_UserSelectsBack(void*);
#if !IN_JUL19
U32 zVarEntryCB_PlayerType(void*);
#endif
U32 zVarEntryCB_DemoType(void*);
U32 zVarEntryCB_IsReferenceNULL(void* context);
#if !IN_JUL19
U32 zVarEntryCB_StriaghtToMainMenuOnXbox(void*);
#endif
U32 zVarEntryCB_HitCheckpoints(void*);
U32 zVarEntryCB_TotalCheckpoints(void*);
U32 zVarEntryCB_PauseType(void*);
#if !IN_JUL19
U32 zVarEntryCB_ShowEnglishVideos(void*);
#endif

#endif
