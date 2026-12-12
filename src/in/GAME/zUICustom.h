#ifndef ZUICUSTOM_H
#define ZUICUSTOM_H

#include "types.h"

class zUI;
struct xBase;
struct zUIMotionFrame;

class zUICustom
{
public:
    zUICustom(zUI* ui) : ui(ui) {}

    virtual void Init();
    virtual void Setup();
    virtual void Reset();
    virtual void ResetMotion();
    virtual bool HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual void PreUpdate(F32 dt);
    virtual void PostUpdate(F32 dt);
    virtual bool PreRender();
    virtual void PostRender();
    virtual void Exit();
#if !IN_JUL19
    virtual bool PreAutoMenu();
#endif
    virtual void PreInitMotion();
    virtual void PostInitMotion();
    virtual void PreApplyMotionFrame(zUIMotionFrame* frame);
    virtual void PostApplyMotionFrame(zUIMotionFrame* frame);
    virtual bool IsSystem(zUI*) { return false; }
#if !IN_JUL19
    virtual bool IsSignalAllowed(U32) { return true; }
    virtual bool IsForcePreUpdate() { return false; }
#endif

    zUI* GetUI() const { return ui; }

    static void* operator new(size_t size);

protected:
    zUI* ui;
};

class zUICustomStatBox : public zUICustom
{
public:
    zUICustomStatBox(zUI* ui);

    virtual void Reset();
    virtual void Setup();
    virtual void PreUpdate(F32 dt);

    static void collect_data();

    bool create_text_buffer(F32 dt);
    void start_autosave();
    void end_autosave();

    static void collect_stat_strings();

    virtual bool HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual void Exit();

    bool create_stats_buffer(F32 dt);
    void create_stat(F32 value, F32 rate, char* temp, S32 index, F32 dt);
    void create_stat(const char* stat_string, F32 rate, char* temp, S32 index, F32 dt);
    void create_time(const char* stat_string, char* temp, S32 index, F32 dt);
    void create_combo_name(char* temp, S32 index, F32 dt);
    void create_hit_percentage(char* temp, S32 index, F32 dt);
    void throw_hit_percentage(char* temp, S32 index, F32 dt);
    void create_mr_i_stat(S32 index, F32 dt);
    void add_string_to_buffer(S32 index, char* temp);
    void create_elasti_girl_stat(S32 index, F32 dt);
    void create_dash_stat(S32 index, F32 dt);
    void create_violet_stat(S32 index, F32 dt);
    void create_incrediball_stat(S32 index, F32 dt);

    static S32 brain_id;
    static S32 stat_strings_count;
    static char stat_strings[100][128];
    static S32 line_size[100];
    static S32 last_stat;
    static bool saved;

private:
    char* buffer;
    F32 time;
    F32 current;
    F32 count;
    bool cont;
    U32 length;
};

extern zUICustom* pBattleSceneManager;

zUICustom* zUICustomAllocate(U32 hashID, zUI* ui);

#endif
