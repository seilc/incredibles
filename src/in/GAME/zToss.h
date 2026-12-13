#ifndef ZTOSS_H
#define ZTOSS_H

#include "zlightweight.h"
#include "xMath3.h"

struct xBase;
struct xEnt;
struct pointer_asset;

#define MAX_TOSSES 10 // GUESSED NAME

namespace z {
class toss : public lightweight<toss, MAX_TOSSES>
{
    xEnt* ent;
    pointer_asset* dest_pointer;
    F32 arc_height;
    F32 speed;
    xBase* toss_event_sender;
    F32 peakDist;
    F32 totalDist;
    F32 parabola_scale;
    xVec3 toDest;
    xQuat startQuat;
    xQuat destQuat;
    F32 dist;

public:
    toss() : lightweight<toss, MAX_TOSSES>(false) {}
    toss(xEnt* ent, pointer_asset* dest_pointer, F32 arc_height, F32 speed, F32, xBase* toss_event_sender);

    static void setup();
    static toss* find(xEnt* ent);

    void update(F32 dt);
};
} // namespace z

#endif
