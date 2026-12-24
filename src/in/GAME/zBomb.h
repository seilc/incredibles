#ifndef ZBOMB_H
#define ZBOMB_H

#include "xBallPhysics.h"
#include "xEnt.h"
#include "xModelBlur.h"
#include "xSnd.h"
#include "zLightWeight.h"
#include "zNPCBotLeap.h"
#include "zRocket.h"

#if IN_JUL19 || IN_AUG05 || IN_AUG10
void bound_damage(xBound& bound, xEnt* fromEnt, S32 player_damage, S32 npc_damage, F32 awayKnockback, F32 upKnockback);
#else
void bound_damage(xBound& bound, xEnt* fromEnt, S32 player_damage, S32 obj_damage, S32 npc_damage, F32 awayKnockback, F32 upKnockback);
#endif
void cylinder_damage(xEnt* fromEnt, const xVec3& epicenter, F32 blastRadius, F32 blastHeight_2, S32 player_damage, S32 npc_damage, F32 awayKnockback, F32 upKnockback);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
void sphere_damage(xEnt* fromEnt, const xVec3& epicenter, F32 blastRadius, S32 player_damage, S32 npc_damage, F32 awayKnockback, F32 upKnockback);
#else
void sphere_damage(xEnt* fromEnt, const xVec3& epicenter, F32 blastRadius, S32 player_damage, S32 obj_damage, S32 npc_damage, F32 awayKnockback, F32 upKnockback);

inline void bound_damage(xBound& bound, xEnt* fromEnt, S32 player_damage, S32 npc_damage, F32 awayKnockback, F32 upKnockback)
{
    bound_damage(bound, fromEnt, player_damage, npc_damage, npc_damage, awayKnockback, upKnockback);
}
#endif

inline void cylinder_damage(xEnt* fromEnt, const xVec3& epicenter, F32 blastRadius, F32 blastHeight_2, S32 damage, F32 awayKnockback, F32 upKnockback)
{
    cylinder_damage(fromEnt, epicenter, blastRadius, blastHeight_2, damage, damage, awayKnockback, upKnockback);
}

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
inline void sphere_damage(xEnt* fromEnt, const xVec3& epicenter, F32 blastRadius, S32 player_damage, S32 npc_damage, F32 awayKnockback, F32 upKnockback)
{
    sphere_damage(fromEnt, epicenter, blastRadius, player_damage, npc_damage, npc_damage, awayKnockback, upKnockback);
}
#endif

inline void sphere_damage(xEnt* fromEnt, const xVec3& epicenter, F32 blastRadius, S32 damage, F32 awayKnockback, F32 upKnockback)
{
    sphere_damage(fromEnt, epicenter, blastRadius, damage, damage, awayKnockback, upKnockback);
}

namespace z
{
    class bomb : public xEnt, public xBallPhysics, public lightweight<bomb, 20>
    {
    public:
        bool thrown;
        bool alert_on;
        bool collided_last_frame;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        bool is_carried; // GUESSED NAME
#endif
        F32 dust_emit_time;
        F32 dust_emit_remaining;
        F32 alert_time;
        F32 max_timer;
        F32 time;
        F32 blur_time;
        F32 emit_remaining;
        xModelInstance* glow;
        xVec3 position;
        xVec3 collide_point;
        xVec3 collide_normal;
        xModelBlur blur;
        iSndHandle warning_sound;

        static const xBallPhysicsProperties default_physics_properties;
        static zNPC::light_dust::config dust_config;
        static xModelBlur::config_data blur_config;
        static smoke_trail::smoke_config smoke_config;
        static xEntAsset ent_asset;
        static zShrapnelAsset* shrapnel;
        static xSndGroupHandle bounce_group;
        static xSndGroupHandle tick_group;
        static xSndGroupHandle warning_group;
        static F32 speed;
        static bool weak_bombs;

        static void scene_setup();
        static void setup();

        bomb();
        bomb(const xVec3& position, const xVec3& velocity, F32 time, const xBallPhysicsProperties& physics_properties);
        bomb& operator=(const bomb& b);

        void update_bounds();
        void update_alert(F32 dt);
        void handle_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
        void detonate();
        void defuse();
        void set_model_matrix() const;

        void update(F32 dt);
        void render() const;
        void post_render_3d() const;
        void destroy();
        void reset();
        bool collided(const xSweptSphere& sws);

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        bool carried()
        {
            return is_carried;
        }
#endif
    };
} // namespace z

#endif
