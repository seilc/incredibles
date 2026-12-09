#ifndef ZNPCBOSSOMNIDROID_H
#define ZNPCBOSSOMNIDROID_H

#include "xVec3.h"

struct xEnt;
struct xSurface;
struct zCombatDamageInfo;

void hack_ni03_mine_damage_player(const xVec3& pos);
bool hack_omnidroid_check_hit_connect(xEnt&, zCombatDamageInfo&);
void hack_nj03_lava_damage_player(const xSurface& surface, const zCombatDamageInfo& info);

#endif
