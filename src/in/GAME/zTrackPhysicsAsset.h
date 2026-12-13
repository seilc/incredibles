#ifndef ZTRACKPHYSICSASSET_H
#define ZTRACKPHYSICSASSET_H

#include "types.h"

// GUESSED NAMES
struct zTrackPhysicsAsset
{
    U32 flags;
    F32 SlideAccelVelMin;
    F32 SlideAccelVelMax;
    F32 SlideAccelStart;
    F32 SlideAccelEnd;
    F32 SlideAccelPlayerFwd;
    F32 SlideAccelPlayerSide;
    F32 SlideVelMaxStart;
    F32 SlideVelMaxEnd;
    F32 SlideVelMaxIncTime;
    F32 SlideAirHoldTime;
    F32 SlideAirSlowTime;
    F32 SlideAirDblHoldTime;
    F32 SlideAirDblSlowTime;
    F32 SlideVelMaxIncAccel;
};

#endif
