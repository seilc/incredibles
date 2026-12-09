#ifndef ZDASHPLAYER_H
#define ZDASHPLAYER_H

#include "xBase.h"
#include "xSnd.h"
#include "zPlayer.h"
#include "zBehavior.h"
#include "zDashCam.h"

struct xDynAsset;
struct zTimedSplashAsset;

namespace zDash
{
    struct blur_data;

    class player : public zPlayer
    {
    public:
        enum track_cast
        {
            LEFT,
            RIGHT,
            NONE
        };

        bool dead;
        bool cheating;
        bool upside_down_air;
        iSndHandle wind_sound;
        F32 DASH_SETTLE_RATE;
        F32 speed;
        F32 friction;
        F32 dpos_diff;
        F32 last_floor_height;
        F32 floor_height_v;
        F32 scale;
        xVec3 velocity;
        xVec3 impulse;
        xVec3 floor_position;
        camera cam;
        behavior_manager manager;
        xSndGroupHandle dash_dead_soundgroup;
        blur_data* blur;
        bool arrived;
        track_cast track_cast_clamp;

        const F32& get_speed() const { return speed; }
        const xVec3& get_impulse() const { return impulse; }
    };
} // namespace zDash

class zTimedSplash : private xBase
{
public:
    S32 splash;
    xSndGroupHandle soundgroup;
    zTimedSplashAsset* asset;

    static void Init(xBase& data, xDynAsset& asset, size_t);
};

extern U8 DASH_LEVEL;

xVec3 calculate_normal(xVec3* vertex, xVec3* normal, const xVec3& point);

#endif
