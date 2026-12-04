#include "xCommon.h"
#include "zNPCTypes.h"

#include "xEntMotion.h"
#include "xPad.h"
#include "xPtankPool.h"
#include "zNPCBehavior.h"
#include "zNPCBehaviorFX.h"
#include "zNPCBossBombChopper.h"
#include "zNPCBotLeap.h"
#include "zNPCHelibot.h"
#include "zNPCInvisAware.h"
#include "zNPCMeleeBot.h"
#include "zNPCMine.h"
#include "zNPCShooter.h"
#include "zNPCTank.h"
#include "zNPCTurret.h"
#include "zNPCVelocipod.h"
#include "zNPCWeapon.h"

static void human_setup()
{
    zNPC::Weapon::initial_scene_setup();
    zNPC::setup_teeth();
}

static void shielded_setup()
{
    zNPC::ElectricitySystem::setup();
    zNPC::setup_teeth();
}

static void lobber_setup()
{
    zNPC::ElectricitySystem::setup();
    zNPC::Weapon::initial_scene_setup();
    zNPC::setup_teeth();
}

const zNPCTypeInfo* zNPCTypesGetInfo()
{
    static const zNPCTypeInfo info[] = {
        { NPC_TYPE_MELEE, NULL, human_setup, NULL, NULL },
        { NPC_TYPE_MELEE_BOT, NULL, zNPC::melee_bot::type_scene_enter, zNPC::melee_bot::type_setup, zNPC::melee_bot::type_reset },
        { NPC_TYPE_TURRET, NULL, zNPC::turret::static_scene_setup, NULL, NULL },
        { NPC_TYPE_SPIN_TURRET, NULL, zNPC::spin_turret::static_scene_setup, NULL, NULL },
        { NPC_TYPE_MISSILE, NULL, zNPC::missile::static_scene_setup, NULL, NULL },
        { NPC_TYPE_MINE, NULL, NULL, zNPC::mine::type_setup, NULL },
        { NPC_TYPE_ORACLE, NULL, NULL, NULL, NULL },
        { NPC_TYPE_SHOOTER, NULL, zNPC::shooter::static_scene_setup, NULL, NULL },
        { NPC_TYPE_VIOLET_GUN, NULL, zNPC::violet_gun::static_scene_setup, NULL, NULL },
        { NPC_TYPE_SECURITY_BIRD, NULL, NULL, NULL, NULL },
        { NPC_TYPE_FIRE_STREAMER, NULL, human_setup, NULL, NULL },
        { NPC_TYPE_WATER_STREAMER, NULL, human_setup, NULL, NULL },
        { NPC_TYPE_CAR, NULL, NULL, NULL, NULL },
        { NPC_TYPE_FRIENDLY, NULL, NULL, NULL, NULL },
        { NPC_TYPE_MONOPOD, NULL, NULL, NULL, NULL },
        { NPC_TYPE_MELEE_SHIELDED, NULL, shielded_setup, NULL, NULL },
        { NPC_TYPE_TANK, NULL, zNPC::tank::static_scene_setup, NULL, NULL },
        { NPC_TYPE_LOBBER, NULL, lobber_setup, NULL, NULL },
        { NPC_TYPE_FLY_LOBBER, NULL, lobber_setup, NULL, NULL },
        { NPC_TYPE_VELOCIPOD, zNPC::muzzel_flash::setup, NULL, NULL, NULL },
        { NPC_TYPE_BOT_LOB_WATER, NULL, NULL, NULL, NULL },
        { NPC_TYPE_BOT_LEAP, NULL, zNPC::bot_leap::static_scene_setup, NULL, NULL },
        { NPC_TYPE_HELIBOT, NULL, zNPC::helibot::static_scene_setup, NULL, NULL },
        { NPC_TYPE_BOSS_OMNIDROID, NULL, NULL, NULL, NULL },
        { NPC_TYPE_BOSS_OMNIDROID10, NULL, NULL, NULL, NULL },
        { NPC_TYPE_BOSS_BOMB_CHOPPER, zNPC::boss_bomb_chopper::static_scene_init, NULL, NULL, NULL },
        {}
    };

    return info;
}
