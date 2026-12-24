#ifndef XSND_H
#define XSND_H

#include "iSnd.h"
#include "xDebug.h"
#include "xDebugTweak.h"
#include "xMath3.h"

struct xEnt;
struct xSndGroup;

typedef iSndGroupHandle xSndGroupHandle;

#define XSND_MAX_VOICES (ISND_MAX_VOICES) // GUESSED NAME
#if IN_JUL19
#define XSND_MAX_VIRTUAL_VOICES (48) // GUESSED NAME
#else
#define XSND_MAX_VIRTUAL_VOICES (72) // GUESSED NAME
#endif
#define XSND_TOTAL_VOICES (XSND_MAX_VOICES +XSND_MAX_VIRTUAL_VOICES )

// xSndVoiceInfo::flags
enum
{
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    xSnd_ACTIVE = 0x4000,
    xSnd_CALC3D = 0x8000,
    xSnd_INAUDIBLE = 0x20000,
    xSnd_SAMPLE = 0x40000, // GUESSED NAME
    xSnd_EFFECTS = 0x80000, // GUESSED NAME
    xSnd_STREAMED = 0x100000, // GUESSED NAME
    xSnd_PAUSED = 0x800000, // GUESSED NAME
    xSnd_CUTSCENE = 0x1, // GUESSED NAME
    xSnd_FOLLOW = 0x2,
    xSnd_NOEFFECTS = 0x8, // GUESSED NAME
    xSnd_PANLEFT = 0x10, // GUESSED NAME
    xSnd_PANRIGHT = 0x20, // GUESSED NAME
    xSnd_LOOP = 0x800, // GUESSED NAME
    xSnd_DOPPLER = 0x1000,
    xSnd_UNIQUE = 0x2000, // GUESSED NAME
#else
    xSnd_ACTIVE = 0x1,
    xSnd_CALC3D = 0x2,
    xSnd_INAUDIBLE = 0x8,
    xSnd_SAMPLE = 0x10, // GUESSED NAME
    xSnd_EFFECTS = 0x20, // GUESSED NAME
    xSnd_STREAMED = 0x40, // GUESSED NAME
    xSnd_PAUSED = 0x200, // GUESSED NAME
    xSnd_CUTSCENE = 0x400, // GUESSED NAME
    xSnd_FOLLOW = 0x800,
    xSnd_NOEFFECTS = 0x2000, // GUESSED NAME
    xSnd_PANLEFT = 0x4000, // GUESSED NAME
    xSnd_PANRIGHT = 0x8000, // GUESSED NAME
    xSnd_LOOP = 0x200000, // GUESSED NAME
    xSnd_DOPPLER = 0x400000,
    xSnd_UNIQUE = 0x800000, // GUESSED NAME
#endif
    // GUESSED NAMES
    xSnd_RELATIVEVOLUME = 0x1000000,
    xSnd_RELATIVEPITCH = 0x2000000
};

struct xSndVoiceInfo
{
    union
    {
        xSndGroup* soundGroup;
        xSndGroupHandle soundGroupHandle;
    };
    U32 assetID;
    iSndHandle sndUniqueID;
    xEnt* pParent;
    const xVec3* pPosition;
    U32 flags;
    F32 vol;
#if !IN_JUL19
    F32 assetVol;
#endif
    F32 xpitch;
    F32 dopplerFreqCoef;
    S16 category;
    U8 bformerlyAPartOfPriority;
    U8 priority;
    xVec3 actualPos;
    xVec3 playPos;
    const xVec3* pVelocity;
    xVec3 actualVelocity;
    F32 distToListener;
    F32 innerRadius;
    F32 outerRadius;
    iSndInfo ps;
    iSndFileInfo* pSndFileInfo;
};

enum xSndMode
{
    xSndMode_Mono,
    xSndMode_Stereo,
    xSndMode_Dolby,
    xSndMode_Count
};

enum xSndListener
{
    xSndListener_CAMERA,
    xSndListener_PLAYER,
    xSndListener_MAX_TYPES
};

// xSndGlobals::m_uSndMgrFlags
// GUESSED NAMES
#define k_XSNDMGR_INITED 0x1
#define k_XSNDMGR_DIALOG_PLAYING 0x2
#define k_XSNDMGR_PAUSED_GAME_3D 0x4
#define k_XSNDMGR_PAUSED_GAME_2D 0x8
#define k_XSNDMGR_PAUSED_DIALOG 0x10
#define k_XSNDMGR_PAUSED_MUSIC 0x20
#if IN_JUL19
// GUESSED NAMES
#define k_XSNDMGR_PAUSED_UI 0x40
#define k_XSNDMGR_PAUSED_ALL                    \
    (k_XSNDMGR_PAUSED_GAME_3D |                 \
     k_XSNDMGR_PAUSED_GAME_2D |                 \
     k_XSNDMGR_PAUSED_DIALOG |                  \
     k_XSNDMGR_PAUSED_MUSIC |                   \
     k_XSNDMGR_PAUSED_UI)
#else
// GUESSED NAMES
#define k_XSNDMGR_PAUSED_CUTSCENE 0x40
#define k_XSNDMGR_PAUSED_UI 0x80
#define k_XSNDMGR_PAUSED_ALL                    \
    (k_XSNDMGR_PAUSED_GAME_3D |                 \
     k_XSNDMGR_PAUSED_GAME_2D |                 \
     k_XSNDMGR_PAUSED_DIALOG |                  \
     k_XSNDMGR_PAUSED_MUSIC |                   \
     k_XSNDMGR_PAUSED_CUTSCENE |                \
     k_XSNDMGR_PAUSED_UI)
#endif
#define k_XSNDMGR_PAUSED_ALL_BUT_MUSIC (k_XSNDMGR_PAUSED_ALL & ~k_XSNDMGR_PAUSED_MUSIC) // GUESSED NAME

struct xSndGlobals
{
    static xTWEAKABLE F32 speedOfSound;

    xSndVoiceInfo voice[XSND_TOTAL_VOICES];
    xMat4x3 listenerMat[2];
    xVec3 listenerVel[2];
    xVec3 right;
    xVec3 up;
    xVec3 at;
    xVec3 pos;
    xVec3 velocity;
    U32 m_uSndMgrFlags;
    xSndMode sndMode;
    U32 SndCount;
    xSndListener listenerMode;
};

extern xSndGlobals gSnd;

inline void xSndSetListenerData(xSndListener listenerType, const xMat4x3* pMat, const xVec3& velocity)
{
    gSnd.listenerMat[listenerType] = *pMat;
    if (velocity.length2() >= xsqr(xSndGlobals::speedOfSound)) {
        gSnd.listenerVel[listenerType] = xVec3::m_Null;
    } else {
        gSnd.listenerVel[listenerType] = velocity;
    }
}

inline F32 xSndFreqFromXPitch(F32 xpitch, U32 sample_rate)
{
    F32 upitch = sample_rate * std::powf(2.0f, xpitch / 12.0f);
    return upitch;
}

inline void xSndSetMode(xSndMode mode)
{
    gSnd.sndMode = mode;
    iSndSetMode();
}

#endif
