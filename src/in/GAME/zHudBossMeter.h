#ifndef ZHUDBOSSMETER_H
#define ZHUDBOSSMETER_H

#include "zHud.h"
#include "xHudImage.h"

namespace zHud
{
    class BossMeter : public hud_element
    {
    public:
        enum eBossHealthMeterLayer
        {
            HEALTH_BASE,
            HEALTH_DAMAGEHEALTH,
            HEALTH_HEALTH,
            HEALTH_OUTLINE,
            HEALTH_STATIC_DEST,
            HEALTH_STATIC,
            HEALTH_NUM_LAYERS
        };

        enum eBossStageMeterLayer
        {
            STAGE_BASE,
            STAGE_OUTLINE,
#if IN_JUL19
            STAGE_BG,
            STAGE_1,
            STAGE_2,
            STAGE_3,
            STAGE_4,
            STAGE_5,
            STAGE_6,
            STAGE_7,
            STAGE_CURRENT,
#else
            STAGE_PIE,
            STAGE_PIE_CENTER,
#endif
            STAGE_DAMAGE,
            STAGE_STATIC_DEST,
            STAGE_STATIC,
            STAGE_NUM_LAYERS
        };

    private:
        xhud::image_widget* m_pHealthMeter;
        xhud::image_widget* m_pStageMeter;
        F32 m_fHealthCurrent;
        F32 m_fDamageVelocity;
        F32 m_fDamageDeclineTimeCap;
        F32 m_fDamagePauseTimeRemaining;
        F32 m_fDamagePauseTimeTotal;
        RwTexCoords stage_on_up_left;
        RwTexCoords stage_on_low_right;
        RwTexCoords stage_off_up_left;
        RwTexCoords stage_off_low_right;
        F32 m_fAppearTime;
        F32 m_fAppearAlphaValue;
        F32 m_fAppearAlphaTimeLength;
        F32 m_fAppearStaticValue;
        F32 m_fAppearStaticTimeStart;
        F32 m_fAppearStaticTimeLength;
        F32 m_fDamageBlinkOnTime;
#if !IN_JUL19
        F32 m_fDamageBlinkFadeTime; // GUESSED NAME
#endif
        F32 m_fDamageBlinkOffTime;
        F32 m_fDamageBlinkTime;
        U8 m_nDamageBlinkCount;
        U8 m_StageLevelCount;
        U8 m_StagesCompleted;
        S8 m_bAppearModeOn;

    public:
        BossMeter();

        virtual void reset();
        void setup();
        void destroy();
        void update(F32 dt);
        void show();
        void hide();
        void enable(bool bEnable);
        void set_stage_count(U8 StageCount);
        void set_stage_completed(U8 LastCompletedStage);
        void set_health(F32 HealthPercent);
        void appear_on();
        void appear_update();
        void appear_off();
        void damaged_on();
        void damaged_update();
    };
} // namespace zHud

#endif
