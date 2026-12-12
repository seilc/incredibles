#ifndef ZUIINCREDIBLES_H
#define ZUIINCREDIBLES_H

#include "zUICustom.h"
#include "xCounter.h"
#if IN_JUL19
#include "xFont.h"
#endif
#include "xSnd.h"

class zUIImage;
class zUIText;
struct RwTexture;
struct xIniFile;
struct xSerial;
struct zWireframeAsset;

namespace stats
{
    void reset();
    void add(const char* name, F32 value);
    void set(const char* name, F32 value);
    F32 get(const char* name);
    S32 get_index_by_name(const char* name);
}

class zUICustomNumberScroller : public zUICustom
{
public:
    zUICustomNumberScroller(zUI* ui);

    virtual void Reset();
    virtual void PreUpdate(F32 dt);

private:
    char buffer[128];
    S32 current;
    F32 timeLeft;
};

class zUICustomSceneImage : public zUICustom
{
public:
    zUICustomSceneImage(zUI* ui);

    virtual void Reset();
    virtual bool HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);

    void UpdateTexture();

private:
    xCounter* counter;
};

class zUICustomCheckpoints : public zUICustom
{
public:
    zUICustomCheckpoints(zUI* ui);

    virtual void Reset();
    virtual bool PreRender();

private:
    RwTexture* texture;
};

class zUICustomLevelManager : public zUICustom
{
public:
    zUICustomLevelManager(zUI* ui);

    virtual void Init();
    virtual bool HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);

private:
    void UpdateText();

    S32 numItems;
    zUIText** items;
    xCounter* counter;
    S32* sceneList;
    S32 sceneListCount;
    S32 sceneListDisplay;
    S32 activeItem;
    char levelBuffer[384];
};

class zUICustomMapScroller : public zUICustom
{
public:
    zUICustomMapScroller(zUI* ui);

    virtual void Reset();
    virtual bool HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual void PreUpdate(F32 dt);
    virtual void PreApplyMotionFrame(zUIMotionFrame* frame);

    void SignalEffect();

private:
    xCounter* counter;
    F32 currentX;
    F32 currentY;
    F32 destX;
    F32 destY;
    F32 currentSpeed;
    bool lastRunning;
};

class zUICustomDescriptionScroller : public zUICustom
{
public:
    zUICustomDescriptionScroller(zUI* ui);

    virtual void Reset();
    virtual bool HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual void PreUpdate(F32 dt);

private:
    xCounter* counter;
    const char* baseText;
    char buffer[384];
    F32 currentTime;
    bool running;
};

class zUICustomVolume : public zUICustom
{
public:
    zUICustomVolume(zUI* ui, S16 category);

    virtual bool PreRender();
    virtual bool HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);

    F32 GetVolume() const;
    void SetVolume(F32 volume);

private:
    S16 category;
};

class zUICustomSoundMode : public zUICustom
{
public:
    zUICustomSoundMode(zUI* ui);

    virtual void Reset();
    virtual bool HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual void PreUpdate(F32 dt);

private:
    const char* names[xSndMode_Count];
};

class zUICustomStatic : public zUICustom
{
public:
    zUICustomStatic(zUI* ui);

    virtual void Reset();
    virtual void PreUpdate(F32 dt);
    virtual void PreApplyMotionFrame(zUIMotionFrame* frame);

private:
    enum Stage
    {
        Stage_Off,
        Stage_FadeIn,
        Stage_On,
        Stage_FadeOut
    };

    Stage stage;
    F32 timer;
};

class zUICustomPowerEffect : public zUICustom
{
public:
    zUICustomPowerEffect(zUI* ui);

    virtual void Reset();
    virtual void PreUpdate(F32 dt);
    virtual bool PreRender();
    virtual void PostRender();
    virtual void PreApplyMotionFrame(zUIMotionFrame* frame);

private:
    F32 scrollTime;
    F32 scrollTotal;
    F32 waitTime;
};

class zUICustomWireframe : public zUICustom
{
public:
    zUICustomWireframe(zUI* ui);

    virtual void Init();
    virtual bool PreRender();
    virtual void PreUpdate(F32 dt);
    virtual void Exit();

private:
    zWireframeAsset* wireframeAsset;
    RwIm2DVertex* vertices;
    F32 dX;
    F32 dY;
    F32 rotation;
    F32 scale;
};

class zUICustomControlOverlay : public zUICustom
{
public:
    zUICustomControlOverlay(zUI* ui);

    virtual void Init();
    virtual void PreUpdate(F32 dt);
    virtual bool PreRender();

    void UpdatePlayerText();
    void RenderLines();
#if IN_JUL19
    void RenderText();
#endif

private:
    U32 controlCount;
    U32 currPlayer;
#if IN_JUL19
    xtextbox tbs[10];
#endif
};

class zUICustomSecretsScreenControl : public zUICustom
{
public:
    zUICustomSecretsScreenControl(zUI* ui);

    virtual void Init();
    virtual void Setup();
#if !IN_JUL19
    virtual void PostUpdate(F32 dt);
#endif
    virtual bool PreRender();
    virtual bool HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual void Reset();

private:
    void changeFocusX(S32 dir);
    void changeFocusY(S32 dir);

    xBase* input;
    U16 currFocus;
    S8 currRow;
    S8 currCol;
};

class zUICustomMovieManager : public zUICustom
{
public:
    zUICustomMovieManager(zUI* ui);

    virtual void Init();
    virtual bool HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);

private:
    void UpdateText();
    void UpdateMovie();

    S32 numItems;
    zUIText** items;
    char nameBuffer[384];
    xBase* dispatcher;
    zUIImage* control;
    U32* movies;
    S32 maxMovies;
    S32 activeItem;
    S32 selectedMovie;
    S32 displayIndex;
};

class zUICustomArtworkManager : public zUICustom
{
public:
    zUICustomArtworkManager(zUI* ui);

    virtual void Init();
    virtual bool HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual void PreUpdate(F32 dt);

private:
    void UpdateImages();
#if !IN_JUL19
    void AddArtworkIndex(char* buffer, S32 index);
#endif

    S32 numItems;
    zUIImage** items;
    zUIImage* control;
#if !IN_JUL19
    zUIImage* bigControl;
    zUIText* bigTextControl;
    const char* nextDescription;
#endif
    S32 activeItem;
    S32 selectedArtwork;
    S32 displayIndex;
    F32 timeBeforeScroll;
    bool lastScrollUp;
    bool delayScroll;
#if !IN_JUL19
    bool lastDescriptionValid;
#endif
};

enum ePauseType
{
    PAUSE_NORMAL,
    PAUSE_STATS,
    PAUSE_JOIN,
    PAUSE_UPGRADE,
    PAUSE_MAINMENU
};

enum UnlockFeature
{
    Unlock_Scenes
};

extern char sceneBaseName[32];
extern char sceneBaseDescription[256];
extern U32 loadSceneID;
extern char* allsoaklevels[];

void zUIIncrediblesUnlock(UnlockFeature feature);
void zUIIncrediblesAdvanceStage();
void zUIIncrediblesInitINI(xIniFile* ini);
void zUIIncrediblesStartup();
void zUIIncrediblesInit();
void zUIIncrediblesResetGame();
void zUIIncrediblesSceneSetup();
U32 zUIIncrediblesGetTotalCheckpoints();
U32 zUIIncrediblesGetHitCheckpoints();
void zUIIncrediblesWarp(xCounter* counter);
void zUIIncrediblesWarpDirect(U32 sceneIndex);
void zUIIncrediblesWarp(U32 sceneCode);
void zUIIncrediblesHitCheckPoint();
void zUIIncrediblesPlayedMovie(S32 index);
void zUIIncrediblesOpenBonus(S32 index);
void zUIIncrediblesFlagLevel();
void zUIIncrediblesSave(xSerial* serial);
#if IN_JUL19
S32 zUIIncrediblesGetPauseType();
void zUIIncrediblesSetPauseType(S32 type);
#else
ePauseType zUIIncrediblesGetPauseType();
void zUIIncrediblesSetPauseType(ePauseType type);
#endif
void zUIIncrediblesLoad(xSerial* serial);
#if IN_JUL19
void zUIIncrediblesSetLatestSceneToCur();
#endif
void zUIIncrediblesSetUpdateUnlock();
void zUIIncrediblesSetLatestSceneFromSave();
U32 zUIIncrediblesGetGameProgress();
bool zUIIncrediblesSceneIsCompleted(const char* level);
U32 zUIIncrediblesGetAutoSaveStage();

#endif
