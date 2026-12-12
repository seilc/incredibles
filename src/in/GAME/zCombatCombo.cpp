#include "xCommon.h"
#include "zCombatCombo.h"

#if IN_JUL19
#include "zBulletTime.h"

namespace
{
bool use_bullet_time_camera = true;
} // namespace
#endif

F32 zCOMBAT_COMBO_THRESHOLD = 0.18f;
#if IN_JUL19
S32 zCOMBAT_COMBO_BULLETTIME_THRESHOLD = 2;
#endif
zCombatCombo zccombo;

void zCombatCombo::setEnabled(bool value)
{
    enabled = value;
}

bool zCombatCombo::getEnabled()
{
    return enabled;
}

void zCombatCombo::init()
{
    enabled = false;
    elapsed = 0.0f;
    timer = 0.0f;
    combo_time = zCOMBAT_COMBO_THRESHOLD;
    clear_queue();
}

void zCombatCombo::update(F32 dt)
{
    if (timer) {
        timer -= dt;
        if (timer < 0.0f) {
            init();
        }

        for (S32 i = get_size_queue() - 1; i >= 0; i--) {
            zHitStruct* hit = fetch_queue_ptr(i);
            hit->elapsed += dt;
            if (hit->elapsed > zCOMBAT_COMBO_THRESHOLD) {
                get_queue(*hit);
            }
        }

#if IN_JUL19
        if (get_size_queue() >= zCOMBAT_COMBO_BULLETTIME_THRESHOLD) {
            if (!zBulletTime_IsActive()) {
                zBulletTime_Activate(use_bullet_time_camera);
                zBulletTime_SetTimer(zBulletTime_GetOriginalTimer());
                zBulletTime_SetCameraFlags(en_BULLET_TIME_CAM_FOLLOW_PLAYER);
            }
            clear_queue();
        }
#endif
    }
}

void zCombatCombo::add(en_HIT_TYPE type)
{
    timer = combo_time;

    zHitStruct hit;
    hit.type = type;
    hit.elapsed = 0.0f;
    add_queue(hit);
}
