#ifndef ZNPCBOSSOMNIDROID_H
#define ZNPCBOSSOMNIDROID_H

#include "xVec3.h"

struct xEnt;
struct zCombatDamageInfo;

void hack_ni03_mine_damage_player(const xVec3& pos);
bool hack_omnidroid_check_hit_connect(xEnt&, zCombatDamageInfo&);

#endif
