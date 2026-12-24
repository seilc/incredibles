#ifndef XHUD_H
#define XHUD_H

#include "xBase.h"
#include "xFont.h"
#include "xDynAsset.h"
#include "xModel.h"

namespace xhud {

struct motive;
struct motive_node;
struct asset;
class widget;

struct holder;

class block_allocator
{
public:
    void create(S32 block_size, S32 max_blocks);
    void* alloc();
    void free(void* mem);
    void reset();

private:
    S32 block_size;
    S32 max_blocks;
    holder* head;
    void* buffer;
};

struct render_context
{
    xVec3 loc;
    xVec3 size;
    xVec3 rot;
    F32 r;
    F32 g;
    F32 b;
    F32 a;
};

struct font_context
{
    U32 id;
    S32 justify;
    F32 w;
    F32 h;
    F32 space;
    F32 drop_x;
    F32 drop_y;
    xColor c;
    xColor drop_c;
};

// GUESSED NAMES
typedef bool(*motive_update_callback)(widget&, motive&, F32);
typedef bool(*motive_finish_callback)(widget&, motive&);

struct motive
{
#if IN_JUL19
    F32* value;
    F32 delta;
    F32 start_delta;
    F32 max_offset;
    F32 offset;
    F32 accel;
    motive_update_callback fp_update;
    void* context;
    F32 elapsed;
    F32 period;
    bool hold;
    bool inverse;

    motive(F32* value, F32 delta, F32 max_offset, F32 accel, motive_update_callback fp_update, void* context,
           F32 _period, bool _hold, bool _inverse)
        : value(value)
        , delta(delta)
        , start_delta(delta)
        , max_offset(max_offset)
        , offset(0.0f)
        , accel(accel)
        , fp_update(fp_update)
        , context(context)
        , elapsed(0.0f)
        , period(_period)
        , hold(_hold)
        , inverse(_inverse)
    {}
    motive(const motive& c)
        : value(c.value)
        , delta(c.delta)
        , start_delta(c.start_delta)
        , max_offset(c.max_offset)
        , offset(c.offset)
        , accel(c.accel)
        , fp_update(c.fp_update)
        , context(c.context)
        , elapsed(c.elapsed)
        , period(c.period)
        , hold(c.hold)
        , inverse(c.inverse)
    {}
#else
#if IN_AUG05 || IN_AUG10
    union
    {
        F32* value;
        xColor* value_color;
    };
    union
    {
        F32 delta;
        F32 on_time;
    };
    union
    {
        F32 max_offset;
        F32 total_time;
        F32 begin_scale;
    };
    union
    {
        F32 accel;
        F32 fade_time;
        F32 final_scale;
    };
    union
    {
        void* context;
        xColor on_color;
        F32 begin_alpha;
    };
    union
    {
        F32 period;
        xColor off_color;
        F32 end_alpha;
    };
    union
    {
        F32 elapsed;
        F32 orig_width;
    };
    union
    {
        F32 offset;
        F32 current_scale;
    };
#else
    union
    {
        F32* value;
        F32 time_to_blink;
    };
    union
    {
        F32 delta;
        F32 start_blink_period;
    };
    union
    {
        F32 max_offset;
        F32 begin_scale;
        F32 end_blink_period;
    };
    union
    {
        F32 accel;
        F32 final_scale;
        F32 fade_blink_time;
    };
    union
    {
        void* context;
        F32 begin_alpha;
        xColor on_blink_color;
    };
    union
    {
        F32 period;
        F32 end_alpha;
        xColor off_blink_color;
    };
    union
    {
        F32 elapsed;
        F32 orig_width;
    };
    union
    {
        F32 offset;
        F32 current_scale;
        F32 current_blink_time;
    };
#endif
    motive_update_callback fp_update;
    motive_finish_callback fp_finish;
    union
    {
        F32 start_delta;
        F32 orig_height;
#if !IN_AUG05 && !IN_AUG10
        F32 period_blink_time;
#endif
    };
    bool hold;
    bool inverse;

    motive(F32* value, F32 delta, F32 max_offset, F32 accel, motive_update_callback fp_update, void* context,
           F32 _period, bool _hold, bool _inverse, motive_finish_callback finish = NULL)
        : value(value)
        , delta(delta)
        , max_offset(max_offset)
        , accel(accel)
        , context(context)
        , period(_period)
        , elapsed(0.0f)
        , offset(0.0f)
        , fp_update(fp_update)
        , fp_finish(finish)
        , start_delta(delta)
        , hold(_hold)
        , inverse(_inverse)
    {}
    motive(const motive& c)
        : value(c.value)
        , delta(c.delta)
        , max_offset(c.max_offset)
        , accel(c.accel)
        , context(c.context)
        , period(c.period)
        , elapsed(c.elapsed)
        , offset(c.offset)
        , fp_update(c.fp_update)
        , fp_finish(c.fp_finish)
        , start_delta(c.start_delta)
        , hold(c.hold)
        , inverse(c.inverse)
    {}

    motive(F32* value, F32 delta, F32 begin_scale, F32 final_scale, F32 begin_alpha, F32 end_alpha,
           motive_update_callback fp_update, motive_finish_callback finish)
        : value(value)
        , delta(delta)
        , begin_scale(begin_scale)
        , final_scale(final_scale)
        , begin_alpha(begin_alpha)
        , end_alpha(end_alpha)
        , elapsed(0.0f)
        , current_scale(0.0f)
        , fp_update(fp_update)
        , fp_finish(finish)
        , start_delta(0.0f)
        , hold(false)
        , inverse(false)
    {}

#if IN_AUG05 || IN_AUG10
    motive(xColor* value_color, F32 on_time, F32 total_time, F32 fade_time, xColor on_color, xColor off_color,
           motive_update_callback fp_update, motive_finish_callback finish)
        : value_color(value_color)
        , on_time(on_time)
        , total_time(total_time)
        , fade_time(fade_time)
        , on_color(on_color)
        , off_color(off_color)
        , elapsed(0.0f)
        , offset(0.0f)
        , fp_update(fp_update)
        , fp_finish(finish)
        , start_delta(0.0f)
        , hold(false)
        , inverse(false)
    {}
#else
    motive(F32 time_to_blink, F32 start_blink_period, F32 end_blink_period, F32 fade_blink_time,
           xColor on_blink_color, xColor off_blink_color, bool _hold, motive_update_callback fp_update,
           motive_finish_callback finish)
        : time_to_blink(time_to_blink)
        , start_blink_period(start_blink_period)
        , end_blink_period(end_blink_period)
        , fade_blink_time(fade_blink_time)
        , on_blink_color(on_blink_color)
        , off_blink_color(off_blink_color)
        , elapsed(0.0f)
        , current_blink_time(0.0f)
        , fp_update(fp_update)
        , fp_finish(finish)
        , period_blink_time(0.0f)
        , hold(_hold)
        , inverse(false)
    {}
#endif
#endif

    bool update(widget& w, F32 dt)
    {
        return fp_update(w, *this, dt);
    }

#if IN_JUL19
    void finish()
    {
        if (value)
            *value += max_offset - offset;
        offset = max_offset;
    }
#else
    void finish(widget& w)
    {
        bool finish = true;
        if (fp_finish)
            finish = fp_finish(w, *this);
        if (finish) {
            if (value)
                *value += max_offset - offset;
            offset = max_offset;
        }
    }
#endif

    bool active() { return elapsed > 0.0f; }

    bool update_time(F32 dt)
    {
        if (!period) {
            return true;
        }
        elapsed += dt;
        if (elapsed > period) {
            elapsed = 0.0f;
            return false;
        }
        return true;
    }
};

class widget
{
public:
    enum move_direction
    {
        LEFT,
        RIGHT,
        TOP,
        BOTTOM
    };

    struct
    {
        bool visible;
        bool enabled;
        bool active;
        F32 timer;
    } flag;
    render_context rc;
    render_context start_rc;
    const asset* a;
    enum
    {
        ACT_NONE,
        ACT_SHOW,
        ACT_HIDE,
        MAX_ACT
    } activity;

    static block_allocator motive_allocator;

    widget(const asset& a);

    // UNUSED (reconstruction)
    ~widget() {}

    static void init_base(xBase& data, const xBaseAsset& asset, size_t chunk_size);
    static void scene_enter();
    static void disable_all(bool destroy_widgets);
    static void setup_all(); // UNUSED
    static void update_all(F32 dt);
    static void render_all();
    static void cb_dispatch(xBase* from, xBase* to, U32 event, const F32* argf, xBase* argw, U32 argwi);

    void enable();
    void disable();
    void set_timer(F32 value);
    F32 get_timer() const;
    void destruct();
    void presetup();
    void updater(F32 dt);
    void dispatcher(xBase*, U32 event, const F32*, xBase*, U32);
    void show(move_direction dir, bool clearmotives, bool bSkipShowMotive);
    void hide(move_direction d, bool clearmotives, bool bSkipHideMotive);
    void add_motive(const motive& m);
    void clear_motives();
    void clear_motives(motive_update_callback fp_update, void* context);
    bool active();
    bool enabled() const { return flag.enabled; }
    bool visible() const { return flag.visible && enabled(); }

    virtual void destroy() {}
    virtual U32 type() const;
    virtual bool is(U32 id) const;
    virtual void init() {}
    virtual void setup() { presetup(); }
    virtual void update(F32 dt) { updater(dt); }
    virtual void render() {}
    virtual void dispatch(xBase* from, U32 event, const F32* argf, xBase* argw, U32 argwi) { dispatcher(from, event, argf, argw, argwi); }

    void add_tweaks() {}

private:
    motive_node* _motive_top;
    motive_node* _motive_temp;
    motive_node** _motive_temp_tail;
};

struct widget_chunk : xBase
{
    widget w;
};

void init();
void destroy();
void update(F32 dt);
void render();

xModelInstance* load_model(U32 id);
void render_model(xModelInstance& m, const render_context& rc);
bool linear_motive_update(widget& w, motive& m, F32 dt);
bool accelerate_motive_update(widget&, motive& m, F32 dt);
void top_hide_widget(widget& w, motive&); // UNUSED
void bottom_hide_widget(widget& w, motive&); // UNUSED
void left_hide_widget(widget& w, motive&); // UNUSED
void right_hide_widget(widget& w, motive&); // UNUSED
bool delay_motive_update(widget& w, motive& m, F32 dt); // UNUSED

inline F32 widget::get_timer() const { return flag.timer; }
inline void widget::set_timer(F32 value) { flag.timer = value; }
inline void widget::enable() { flag.enabled = true; }
inline void widget::disable() { flag.enabled = false; }

}

#endif
