#ifndef ZSLIDETRACK_H
#define ZSLIDETRACK_H

#include "xEnt.h"

struct xAnimSingle;
struct xAnimTransition;

namespace zSlideCallbacks
{
    U32 zSlideDownCheck(xAnimTransition*, xAnimSingle*, void*);
    U32 zSlideCheck(xAnimTransition*, xAnimSingle*, void*);
    U32 zSlideCB(xAnimTransition*, xAnimSingle*, void*);
} // namespace zSlideCallbacks

struct zSlideTrack
{
    // GUESSED NAMES
    F32 SlideAccelVelMin;
    F32 SlideAccelVelMax;
    F32 SlideAccelStart;
    F32 SlideAccelEnd;
    F32 SlideAccelPlayerFwd;
    F32 SlideAccelPlayerSide;
    F32 SlideVelMaxStart;
    F32 SlideVelMaxEnd;
    F32 SlideVelMaxIncTime;
    F32 SlideVelMaxIncAccel;
    F32 SlideAirHoldTime;
    F32 SlideAirSlowTime;
    F32 SlideAirDblHoldTime;
    F32 SlideAirDblSlowTime;
    F32 tslide_inair_tmr;
    F32 SlideTrackLean;
    xVec3 SlideTrackDir;
    xVec3 SlideTrackVel;
    F32 tslide_maxspd;
    F32 tslide_maxspd_tmr;

    bool Update(xEnt* p);
    static void ResetSlideTracks();
    void Move(xEnt* ent, F32 dt, F32 angle, F32 mag, U32 flags, F32&, F32&, F32* velx, F32* velz);
};

extern zSlideTrack slidetrack;
extern bool SLIDE_JUMP_ON_TRACK;
extern bool SLIDE_TRACK;

#endif
