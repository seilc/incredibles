#ifndef ZCOMBATEFFECTS_H
#define ZCOMBATEFFECTS_H

#include "xMath3.h"

struct zAttackTableState;
struct xEnt;
struct xFXRibbon;
struct xSurface;

namespace zCombatEffects {

void init_emitters();
void hit_effect(const zAttackTableState* runningAttack, xSurface* surface, const xVec3* hit_loc, const xVec3* hit_norm,
                const xVec3*, const xEnt* target, bool connect);
void update_hit_effects(F32 dt);
void init_slam_drop_ribbon();
void start_slam_drop_ribbon();
void update_slam_drop_ribbon(const xVec3& center, F32 dt);
void init_slam_land_ribbon();
void start_slam_land_ribbon();
void update_slam_land_ribbon(const xVec3& center, F32 dt);

class PunchEffect
{
public:
    static void Init();
    void Start(const zAttackTableState* runningAttack);
    void Continue(const zAttackTableState*);
    void Stop();
    void Update(const zAttackTableState* runningAttack, xEnt* attacker, F32 dt);
    void RenderModels();
    void RenderEffects();

private:
    xFXRibbon* up[2];
    xFXRibbon* right[2];
    F32 lastTime;
    F32 time;
    F32 distance[2];
    xVec3 averageWidth[2];
};

} // namespace zCombatEffects

#endif
