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
        { 3, NULL, human_setup, NULL, NULL },
        { 4, NULL, zNPC::melee_bot::type_scene_enter, zNPC::melee_bot::type_setup, zNPC::melee_bot::type_reset },
        { 7, NULL, zNPC::turret::static_scene_setup, NULL, NULL },
        { 8, NULL, zNPC::spin_turret::static_scene_setup, NULL, NULL },
        { 24, NULL, zNPC::missile::static_scene_setup, NULL, NULL },
        { 5, NULL, NULL, zNPC::mine::type_setup, NULL },
        { 6, NULL, NULL, NULL, NULL },
        { 9, NULL, zNPC::shooter::static_scene_setup, NULL, NULL },
        { 10, NULL, zNPC::violet_gun::static_scene_setup, NULL, NULL },
        { 11, NULL, NULL, NULL, NULL },
        { 12, NULL, human_setup, NULL, NULL },
        { 13, NULL, human_setup, NULL, NULL },
        { 14, NULL, NULL, NULL, NULL },
        { 15, NULL, NULL, NULL, NULL },
        { 29, NULL, NULL, NULL, NULL },
        { 17, NULL, shielded_setup, NULL, NULL },
        { 16, NULL, zNPC::tank::static_scene_setup, NULL, NULL },
        { 18, NULL, lobber_setup, NULL, NULL },
        { 21, NULL, lobber_setup, NULL, NULL },
        { 22, zNPC::muzzel_flash::setup, NULL, NULL, NULL },
        { 27, NULL, NULL, NULL, NULL },
        { 28, NULL, zNPC::bot_leap::static_scene_setup, NULL, NULL },
        { 25, NULL, zNPC::helibot::static_scene_setup, NULL, NULL },
        { 32, NULL, NULL, NULL, NULL },
        { 33, NULL, NULL, NULL, NULL },
        { 34, zNPC::boss_bomb_chopper::static_scene_init, NULL, NULL, NULL },
        {}
    };

    return info;
}
