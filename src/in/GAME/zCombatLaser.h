#ifndef ZCOMBATLASER_H
#define ZCOMBATLASER_H

#include "iSnd.h"
#include "xCollide.h"
#include "xColor.h"
#include "xDecal.h"
#include "xVec3.h"
#include "zLightWeight.h"

struct xBase;
struct xEnt;

#define MAX_LASERS 40 // GUESSED NAME

namespace z
{
    class laser : public lightweight<laser, MAX_LASERS>
    {
    public:
        bool have_reached_hit;
        bool have_returned_hit;
        bool has_emit_splash;
        bool has_emit_hit_fx;
        bool hit_character;
        F32 max_length;
        F32 current_length;
        F32 speed;
        F32 thickness;
        F32 total_lifetime;
        F32 time_till_ray_check;
        F32 shake;
        F32 knockback_speed;
        S32 damage;
        S32 glare_id;
#if !IN_JUL19
        S32 explosion_id;
#endif
        xVec3 start;
        xVec3 direction;
        xVec3 velocity;
        xBase* firing_entity;
        xEnt* hit_entity;
        xVec3 impact_point;
        iSndHandle flyby_sound;
        iSndHandle impact_sound;
        xCollis collision_record;
        U32 hitmarktextureid;
        xColor color;

        static S32 splash;
        static S32 laser_count;
        static RwRaster* laser_raster;
        static RwIm3DVertex* vert;
        static xDecal::emit_context context;

        static void setup();
        laser();
        laser(xBase* firing_entity, const xVec3& start, const xVec3& direction, F32 speed, F32 length, F32 thickness,
              S32 damage, F32 shake, F32 max_laser_distance, F32 knockback_speed, U32 markID, bool use_glare,
              const xColor& color);
        void calc_predicted_lifetime(F32 max_laser_distance);
        void ground_effects(F32);
        void entity_hit_effects();
#if !IN_JUL19
        void destroy();
#endif

#if !IN_JUL19
        void make_explosive(S32 type)
        {
            explosion_id = type;
        }
#endif

        void update(F32 dt);
        static void post_render_start();
        void post_render_2d() const;
        static void post_render_end();
    };
} // namespace z

#endif
