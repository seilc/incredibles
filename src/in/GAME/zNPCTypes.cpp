#include "xCommon.h"
#include "zNPCTypes.h"

#include "xEntMotion.h"
#include "xPad.h"
#include "xPtankPool.h"
#include "zNPCBehavior.h"
#include "zNPCBehaviorFX.h"
#include "zNPCBossBombChopper.h"
#include "zNPCBossOmnidroid.h"
#include "zNPCBossOmnidroid10.h"
#include "zNPCBotLeap.h"
#include "zNPCBotLob.h"
#include "zNPCCar.h"
#include "zNPCFlyShooter.h"
#include "zNPCFriendly.h"
#include "zNPCHelibot.h"
#include "zNPCInvisAware.h"
#include "zNPCLobber.h"
#include "zNPCMelee.h"
#include "zNPCMeleeBot.h"
#include "zNPCMeleeShielded.h"
#include "zNPCMine.h"
#include "zNPCOracle.h"
#include "zNPCPlayers.h"
#include "zNPCShooter.h"
#include "zNPCStreamer.h"
#include "zNPCTank.h"
#include "zNPCTurret.h"
#include "zNPCVelocipod.h"
#include "zNPCWaterhose.h"
#include "zNPCWeapon.h"

void zNPCTypes_StartupTypes()
{
}

void zNPCTypes_ShutdownTypes()
{
}

void zNPCTypes_RegisterTypes(xFactory* fac)
{
    XGOFTypeInfo typelist[] = {
        { NPC_TYPE_MELEE, zNPC::create_npc<zNPC::melee>, zNPC::destroy_npc },
        { NPC_TYPE_MELEE_BOT, zNPC::create_npc<zNPC::melee_bot>, zNPC::destroy_npc },
        { NPC_TYPE_TURRET, zNPC::create_npc<zNPC::turret>, zNPC::destroy_npc },
        { NPC_TYPE_SPIN_TURRET, zNPC::create_npc<zNPC::spin_turret>, zNPC::destroy_npc },
        { NPC_TYPE_MINE, zNPC::create_npc<zNPC::mine>, zNPC::destroy_npc },
        { NPC_TYPE_ORACLE, zNPC::create_npc<zNPC::oracle>, zNPC::destroy_npc },
        { NPC_TYPE_FLY_ROCKET, zNPC::create_npc<zNPC::flying_rocket>, zNPC::destroy_npc },
        { NPC_TYPE_FLY_SHOOTER, zNPC::create_npc<zNPC::flying_shooter>, zNPC::destroy_npc },
        { NPC_TYPE_FLY_LOBBER, zNPC::create_npc<zNPC::flying_lobber>, zNPC::destroy_npc },
        { NPC_TYPE_SHOOTER, zNPC::create_npc<zNPC::shooter>, zNPC::destroy_npc },
        { NPC_TYPE_MONOPOD, zNPC::create_npc<zNPC::monopod>, zNPC::destroy_npc },
        { NPC_TYPE_INCREDIBALL, zNPC::create_npc<zNPC::incrediball>, zNPC::destroy_npc },
#if IN_JUL19
        { NPC_TYPE_ELASTIGIRL, zNPC::create_npc<zNPC::elastigirl>, zNPC::destroy_npc },
#endif
        { NPC_TYPE_FROZONE, zNPC::create_npc<zNPC::frozone>, zNPC::destroy_npc },
        { NPC_TYPE_VIOLET_GUN, zNPC::create_npc<zNPC::violet_gun>, zNPC::destroy_npc },
        { NPC_TYPE_SECURITY_BIRD, zNPC::create_npc<zNPC::security_bird>, zNPC::destroy_npc },
        { NPC_TYPE_FIRE_STREAMER, zNPC::create_npc<zNPC::streamer<zNPC::flame_bone> >, zNPC::destroy_npc },
        { NPC_TYPE_WATER_STREAMER, zNPC::create_npc<zNPC::streamer<zNPC::water_bone> >, zNPC::destroy_npc },
        { NPC_TYPE_CAR, zNPC::create_npc<zNPC::car>, zNPC::destroy_npc },
        { NPC_TYPE_FRIENDLY, zNPC::create_npc<zNPC::friendly>, zNPC::destroy_npc },
        { NPC_TYPE_MELEE_SHIELDED, zNPC::create_npc<zNPC::melee_shielded>, zNPC::destroy_npc },
        { NPC_TYPE_TANK, zNPC::create_npc<zNPC::tank>, zNPC::destroy_npc },
        { NPC_TYPE_LOBBER, zNPC::create_npc<zNPC::lobber>, zNPC::destroy_npc },
        { NPC_TYPE_VELOCIPOD, zNPC::create_npc<zNPC::velocipod>, zNPC::destroy_npc },
        { NPC_TYPE_VELOCIPOD_DASH, zNPC::create_npc<zNPC::dash_velocipod>, zNPC::destroy_npc },
        { NPC_TYPE_MISSILE, zNPC::create_npc<zNPC::missile>, zNPC::destroy_npc },
        { NPC_TYPE_VIPER, zNPC::create_npc<zNPC::viper>, zNPC::destroy_npc },
        { NPC_TYPE_HELIBOT, zNPC::create_npc<zNPC::helibot>, zNPC::destroy_npc },
        { NPC_TYPE_BOT_LOB_WATER, zNPC::create_npc<zNPC::bot_lob_water>, zNPC::destroy_npc },
        { NPC_TYPE_BOT_LEAP, zNPC::create_npc<zNPC::bot_leap>, zNPC::destroy_npc },
        { NPC_TYPE_BOSS_OMNIDROID, zNPC::create_npc<zNPCBossOmnidroid>, zNPC::destroy_npc },
        { NPC_TYPE_BOSS_OMNIDROID10, zNPC::create_npc<zNPC::Om10>, zNPC::destroy_npc },
        { NPC_TYPE_BOSS_BOMB_CHOPPER, zNPC::boss_bomb_chopper::create, zNPC::destroy_npc },
        {}
    };

    fac->RegItemType(typelist);
}

static void human_setup()
{
    zNPC::Weapon::initial_scene_setup();
    zNPC::setup_teeth();
}

static void shielded_setup()
{
#if IN_JUL19
    zNPC::ElectricitySystem::scene_setup();
#else
    zNPC::ElectricitySystem::setup();
#endif
    zNPC::setup_teeth();
}

static void lobber_setup()
{
#if IN_JUL19
    zNPC::ElectricitySystem::scene_setup();
#else
    zNPC::ElectricitySystem::setup();
#endif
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
#if IN_JUL19
        { NPC_TYPE_MINE, NULL, NULL, NULL, NULL },
#else
        { NPC_TYPE_MINE, NULL, NULL, zNPC::mine::type_setup, NULL },
#endif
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
