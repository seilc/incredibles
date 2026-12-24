#ifndef ZHUDINCREDIMETER_H
#define ZHUDINCREDIMETER_H

#include "zHud.h"
#include "zHudTextureFlasher.h"
#include "xHudImage.h"
#include "xSnd.h"

#define NUM_INCREDIPOINTS 6 // GUESSED NAME

namespace zHud
{
    class Incredimeter : public hud_element
    {
        xhud::image_widget* m_pImageWidget;
        F32 m_fDamageVelocity;
        F32 m_fDamageDeclineTimeCap;
        F32 m_fDamagePauseTimeRemaining;
        F32 m_fDamagePauseTimeTotal;
        F32 m_fPowerDownVelocity;
        F32 m_fPowerDownTimeCap;
        F32 m_fPowerDownPauseTimeRemaining;
        F32 m_fPowerDownPauseTimeTotal;
        F32 m_fLineTimeRemaining;
        F32 m_fLineTimeTotal;
        F32 m_fTwistTimeRemaining;
        F32 m_fTwistTimeTotal;
        F32 m_fSparkleTimeRemaining;
        F32 m_fSparkleTimeTotal;
        F32 m_fSparkleScale;
        F32 m_fSparkleFinalScale;
        F32 m_fSparkleRotation;
        F32 m_fSparkleRotInitVel;
        F32 m_fSparkleRotVel;
        F32 m_fSparkleRotAccel;
        F32 m_fGleamTimeRemaining;
        F32 m_fGleamTimeTotal;
        F32 m_fGleamScale;
        F32 m_fGleamFinalScale;
        F32 m_fGleamRotation;
        F32 m_fGleamRotInitVel;
        F32 m_fGleamRotVel;
        F32 m_fGleamRotAccel;
        F32 m_fStrobeHeight;
        F32 m_fStrobeFreq;
        F32 m_fSpecialStrobeHeight;
        F32 m_fSpecialStrobeFreq;
        F32 m_fLastHealth;
        F32 m_fLastPower;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        F32 m_fPowerPercent; // GUESSED NAME
#endif
        F32 m_fBingAlphaInitial;
        F32 m_fBingAlphaInitialVel;
        F32 m_fBingAlphaVelocity;
        F32 m_fBingAlphaAccel;
        F32 m_fBingScale;
        F32 m_fBingInitialSpeed;
        F32 m_fBingSpeed;
        F32 m_fBingAccel;
        F32 m_fBingFinalScale;
        F32 m_fLastI;
        F32 m_fTheIPersistTimeTotal;
        F32 m_fTheIPersistTime;
        F32 m_fTheIGleamOffsetY;
        F32 m_fTheIGleamVelocity;
        F32 m_fTheIGleamMaxScale;
        F32 m_fIncredipointTime[NUM_INCREDIPOINTS];
        F32 m_fIpointTimeGrowing;
        F32 m_fIpointTimeShrinking;
        F32 m_fIpointMaxScale;
        F32 m_fIpointMinScale;
        F32 m_fIpointFinalAlpha;
#if !IN_JUL19 && !IN_AUG05
        xSndGroupHandle full_incredimeter;
        xSndGroupHandle i_charge_up;
#if !IN_AUG10
        xSndGroupHandle i_charge_down; // GUESSED NAME
#endif
        xSndGroupHandle i_charge_used;
        iSndHandle i_charge_up_sound;
#endif
        bool m_bTwistOn;
        bool m_bBingOn;
        bool m_bFullMeterOn;

    public:
        TextureFlasher m_DotFlasher;
        TextureFlasher m_HealthFlasher;

        Incredimeter();

        virtual void reset();
        void setup();
        void destroy();
        void set(F32 outerScroller, F32 bgScroller, F32 iScroller, bool effects_off);
        void blueIncredipower(bool bBlue);
        void twist_on();
        void twist_off();
        void health_update();
        void power_update();
        void update(F32 dt);
        void twist_update();
        void show();
        void hide();
        void bing_on();
        void bing_update();
        void bing_off();
        void incredipoint_fire();
        void incredipoint_update();
        void strobe_on();
        void blur_strobe_on();
        void meter_full_on();
        void meter_full_update();
        void meter_full_off();
    };
} // namespace zHud

#endif
