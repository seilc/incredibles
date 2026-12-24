#ifndef ISND_H
#define ISND_H

#include "xMath.h"

struct xSndVoiceInfo;

#define ISND_MAX_VOICES (96) // GUESSED NAME

enum iSndHandle
{
};

enum iSndGroupHandle
{
};

// GUESSED NAMES
#define ISNDHANDLE_INVALID ((iSndHandle)-1)
#define ISND_INVALID_SND_GROUP_HANDLE ((iSndGroupHandle)0xFFFFFFFF)

struct iSndVol
{
    S16 volL;
    S16 volR;
};

struct iSndInfo
{
    U32 flags;
    iSndVol vol;
    S32 lastStreamBuffer;
};

struct iSndFileInfo
{
    iSndHandle ID;
    U32 assetID;
    U16 sample_rate;
    U8 is_streamed;
    U8 is_looped;
    union
    {
        struct
        {
            U32 address;
            U32 size;
        } nonstream;
        struct
        {
            S32 file_index;
            U32 lsn;
            U32 data_size;
            U16 stream_interleave_size;
            U16 stream_interleave_count;
        } stream;
    };

    bool isStreamed() { return is_streamed; }
    bool isLooping() { return is_looped; }
};

typedef void (*iSndExternalCallback)(iSndHandle, bool); // GUESSED NAME

void iSndInit();
void iSndLoadFasterer();
void iSndInitSceneLoaded();
iSndFileInfo* iSndLookup(U32 id);
void iSndSuspendCD(U32);
void iSndSetEnvironmentalEffect(S32 effectType);
iSndVol iSndCalcVol(xSndVoiceInfo* vp);
void iSndUpdate();
bool iSndPlay(xSndVoiceInfo* vp);
bool iSndIsReady(iSndHandle id);
void iSndStartStereo(iSndHandle id1, iSndHandle id2);
xSndVoiceInfo* iSndGetFreeVoiceInfo(U32 priority, U32 flags);
void iSndPause(xSndVoiceInfo* vp, U32 pause);
void iSndStop(xSndVoiceInfo* vp);
void iSndSetVol(xSndVoiceInfo* vp, F32 vol);
void iSndSetPitch(xSndVoiceInfo* vp, F32);
void iSndLoadExternalData(iSndHandle snd, const void* data, S32 forceBuffer);
void iSndSetExternalCallback(iSndExternalCallback callback);
void iSndSetMode();

#endif
