#ifndef XSNDMGR_H
#define XSNDMGR_H

#include "iSnd.h"
#include "xEnt.h"
#include "xMath3.h"
#include "xSnd.h"
#include "xString.h"

#define XSNDMGR_INVALID_SND_HANDLE ((iSndHandle)0xFFFFFFFF)

enum
{
    // GUESSED NAMES, except xSndCat_GAME_3D, xSndCat_FIRST_CATEGORY, xSndCat_LAST_CATEGORY
    xSndCat_ALL = -3,
    xSndCat_ALL_BUT_MUSIC = -2,
    xSndCat_GAME_3D = 0,
    xSndCat_GAME_2D,
    xSndCat_DIALOG,
    xSndCat_MUSIC,
    xSndCat_CUTSCENE,
    xSndCat_UI,
    xSndCat_FIRST_CATEGORY = xSndCat_GAME_3D,
    xSndCat_LAST_CATEGORY = xSndCat_UI
};

enum xSndEffect
{
    xSndEffect_NONE,
    xSndEffect_CAVE,
    xSndEffect_MAX_TYPES
};

struct xSndGroupHeader : xBaseAsset
{
    U32 uPlayedMask;
    U8 uInfoCount;
    U8 uSetBits;
    S8 nMaxPlays;
    U8 uPriority;
    U8 uFlags;
    U8 eSoundCategory;
    U8 ePlayRule;
#if IN_JUL19
    U8 uInfoPad0;
#else
    U8 uLastSelected;
#endif
    F32 fInnerRadius;
    F32 fOuterRadius;
    const char* pszGroupName;
};

struct xSndGroupInfo
{
    U32 uSoundNameHash;
    F32 fVolume;
    F32 fMinPitchMult;
    F32 fMaxPitchMult;
};

struct xSndGroup
{
    xSndGroupHeader header;
    xSndGroupInfo aSndGroupInfo[0];
};

extern xSndEffect m_eCurrentEffect;
extern U32 gCurrSoundMemoryUsed;
extern U32 gHighwaterSoundMemoryUsed;

xSndGroup* xSndMgr_AllocGroup(U8 nSoundAssets);
void xSndMgrInit();
void xSndMgrSelectListenerMode(xSndListener Mode);
void xSndMgrSetEffect(xSndEffect Effect);
xSndEffect xSndMgrGetEffect();
void xSndMgrProcessSoundPosition(const xVec3* pActual, xVec3* pProcessed);
void xSndMgr_UpdateListenerPosition();
bool xSndMgr_UpdateVoicePosition(xSndVoiceInfo* pVoice);
#if IN_JUL19
xSndVoiceInfo* xSndMgr_GetFreeVirtualVoiceInfo();
#else
xSndVoiceInfo* xSndMgr_GetFreeVirtualVoiceInfo(U32 priority, U32 flags);
#endif
void xSndMgr_Stop(xSndVoiceInfo* pVoice);
void xSndMgr_Pause(xSndVoiceInfo* pVoice, bool bPaused);
void xSndMgr_CutscenePause(xSndVoiceInfo* pVoice, bool bPaused);
bool xSndMgr_SetInaudible(xSndVoiceInfo* pVoice);
bool xSndMgr_SetAudible(xSndVoiceInfo* pVoiceStorage);
void xSndMgrSceneInit();
void xSndMgrUpdate();
void xSndMgrSceneExit();
void xSndMgrExit();
bool xSndMgrDoesEffects(S16 eSoundCategory);
#if IN_JUL19
void xSndMgrStopSounds(S16 eSoundCategory);
#else
void xSndMgrStopSounds(S16 eSoundCategory, bool bSkipPaused = false);
#endif
void xSndMgrPauseSounds(S16 eSoundCategory, bool bPaused, bool bPauseFutureSoundsOfThisType = true);
void xSndMgrCutscenePause(S16 eSoundCategory, bool bPaused, bool bPauseFutureSoundsOfThisType);
void xSndMgrSetUserVolume(S16 eSoundCategory, F32 fVolume);
F32 xSndMgrGetUserVolume(S16 eSoundCategory);
#if IN_JUL19
void xSndMgrSetVolume(S16 eSoundCategory, F32 fVolume);
F32 xSndMgrGetVolume(S16 eSoundCategory);
#endif
F32 xSndMgrGetDampedVolume(S16 eSoundCategory);
void xSndMgrStopSounds(xSndGroupHandle hActiveSound);
U32 xSndMgrGetGroupId(xSndGroupHandle hSound); // UNUSED
U8 xSndMgrGetSoundCount(xSndGroupHandle hSound);
U32 xSndMgrGetSoundId(xSndGroupHandle hSound, U32 uIndexOfSound);
xSndGroupHandle xSndMgrGetSoundGroup(U32 uSoundGroupNameHash);

inline xSndGroupHandle xSndMgrGetSoundGroup(char* pszSoundGroupName)
{
    return xSndMgrGetSoundGroup(xStrHash(pszSoundGroupName));
}

bool xSndMgrIsPlaying(xSndGroupHandle hSoundGroup);
#if IN_JUL19
bool xSndMgrIsPlaying(xSndGroupHandle hSoundGroup, xEnt* pParentEnt);
bool xSndMgrArePlaying(U32 uGroupId, U8 nMaxPlays);
#endif
U8 xSndMgrGetPriority(xSndGroupHandle hSound, bool bStreaming, bool bLooping);
xSndVoiceInfo* xSndGetFreeVoiceInfo(const xSndGroupHeader* pSnd, U32 iFlags);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
iSndHandle xSndMgrPlay(xSndGroupHandle hSoundToPlay, U32 uFlags, const xVec3* pPos_WS, const xVec3* pVel = NULL, xEnt* pParentEnt = NULL, F32* pfOverrideVolume = NULL, F32* pfOverridePitch = NULL);
#else
iSndHandle xSndMgrPlay(xSndGroupHandle hSoundToPlay, U32 uFlags, const xVec3* pPos_WS, const xVec3* pVel = NULL, xEnt* pParentEnt = NULL, const F32* pfOverrideVolume = NULL, const F32* pfOverridePitch = NULL);
#endif
U32 xSndMgrGetSoundId(iSndHandle hSound);
bool xSndMgrIsPlaying(iSndHandle hSound);
bool xSndMgrIsLooping(iSndHandle hSound);
U32 xSndMgrIsReady(iSndHandle hSound);
void xSndMgrPause(iSndHandle hSound, bool bPause);
void xSndMgrStop(iSndHandle& hSound);
#if IN_JUL19
void xSndMgrSetVolume(iSndHandle hSound, F32 fVolume);
#else
void xSndMgrSetVolume(iSndHandle hSound, F32 fVolume, bool assetRelative);
#endif
void xSndMgrSetPitch(iSndHandle hSound, F32 fPitch);
void xSndMgrStartStereo(iSndHandle hSnd00, iSndHandle hSnd01);
void xSndMgrStopChildren(xEnt* pParentEnt);
iSndHandle xSndMgrFadeOn(xSndGroupHandle hSoundToPlay, F32 fadeTime, U32 uFlags, const xVec3* pPos_WS, const xVec3* pVel, xEnt* pParentEnt, const F32* pfOverrideVolume, const F32* pfOverridePitch);
void xSndMgrFadeOff(iSndHandle& hSound, F32 fadeTime);
void xSndMgr_SetPaused(S16 whichCat, bool bPause);
bool xSndMgrIsPaused(S16 eSoundCategory);
#if IN_JUL19
bool xSndMgr_IsPaused(S16 eSoundCategory);
#endif

inline xSndGroup* xSndMgr_GetGroup(xSndGroupHandle hHandle) { return (xSndGroup*)hHandle; }
inline xSndGroupHandle xSndMgr_GetHandle(xSndGroup* pSnd) { return (xSndGroupHandle)pSnd; }

inline void xSndMgrSetDialogPlaying(bool bPlaying)
{
    bPlaying ? (gSnd.m_uSndMgrFlags |= k_XSNDMGR_DIALOG_PLAYING) : (gSnd.m_uSndMgrFlags &= ~k_XSNDMGR_DIALOG_PLAYING);
}
inline bool xSndMgrIsDialogPlaying()
{
    return gSnd.m_uSndMgrFlags & k_XSNDMGR_DIALOG_PLAYING;
}

inline bool xSndMgrIsEnvironmentalStream(xSndGroupHandle hSound)
{
    if (hSound == ISND_INVALID_SND_GROUP_HANDLE) return false;

    xSndGroup* pSndGroup = xSndMgr_GetGroup(hSound);

    return pSndGroup->header.uFlags & 0x2;
}

#if IN_JUL19
inline F32 xSndMgrGetOuterRadius(xSndGroupHandle hSound)
{
    if (hSound == ISND_INVALID_SND_GROUP_HANDLE) return 0.0f;

    xSndGroup* pSndGroup = xSndMgr_GetGroup(hSound);

    return pSndGroup->header.uPriority; // BUG: reads the priority
}
#endif

template <S32 SIZE>
class sound_queue
{
public:
    sound_queue() { head = 0; tail = 0; }

    void clear()
    {
        while (size() > 0) pop();
    }

    S32 size() const
    {
        return tail < head ? tail + (SIZE+1) - head : tail - head;
    }

    void play(xSndGroupHandle hSoundToPlay, U32 uFlags, const xVec3* pPos_WS, const xVec3* pVel, xEnt* pParentEnt, F32* pfOverrideVolume, F32* pfOverridePitch)
    {
        iSndHandle handle = xSndMgrPlay(hSoundToPlay, uFlags, pPos_WS, pVel, pParentEnt, pfOverrideVolume, pfOverridePitch);
        push(handle);
    }

    void push(iSndHandle handle)
    {
        _playing[tail] = handle;
        S32 begin = head;
        S32 end = tail+1;
        if (end <= begin) end += SIZE+1;
        S32 len = end - begin;
        if (len > SIZE) {
            xSndMgrStop(_playing[begin]);
            begin++;
            head = begin % (SIZE+1);
        }
        tail = end % (SIZE+1);
    }

    void pop()
    {
        xSndMgrStop(_playing[head]);
        head = (head + 1) % (SIZE+1);
    }

    bool playing(S32 amount, bool all) const
    {
        S32 s = size();
        if (amount < 0 || amount > s) amount = s;
        if (all) {
            for (S32 i = 0; i < amount; i++) {
                iSndHandle hRecent = recent(i);
                if (!xSndMgrIsPlaying(hRecent)) {
                    return false;
                }
            }
            return true;
        } else {
            for (S32 i = 0; i < amount; i++) {
                iSndHandle hRecent = recent(i);
                if (xSndMgrIsPlaying(hRecent)) {
                    return true;
                }
            }
            return false;
        }
    }

    iSndHandle recent(S32 index) const
    {
        S32 i = tail - index - 1;
        if (i < 0) i += SIZE+1;
        return _playing[i];
    }

private:
    iSndHandle _playing[SIZE+1];
    S32 head;
    S32 tail;
};

#endif
