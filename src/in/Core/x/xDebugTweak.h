#ifndef XDEBUGTWEAK_H
#define XDEBUGTWEAK_H

#include "xString.h"

struct tweak_info;

struct tweak_callback
{
    // GUESSED NAMES
    typedef void(*event_callback)(const tweak_info&);
    typedef void(*convert_callback)(const tweak_info&, void*);

    event_callback on_change;
    event_callback on_select;
    event_callback on_unselect;
    event_callback on_start_edit;
    event_callback on_stop_edit;
    event_callback on_expand;
    event_callback on_collapse;
    event_callback on_update;
    convert_callback convert_mem_to_tweak;
    convert_callback convert_tweak_to_mem;

    static tweak_callback create(event_callback on_change, event_callback on_select = NULL, event_callback on_unselect = NULL, event_callback on_start_edit = NULL, event_callback on_stop_edit = NULL, event_callback on_expand = NULL, event_callback on_collapse = NULL, event_callback on_update = NULL, convert_callback convert_mem_to_tweak = NULL, convert_callback convert_tweak_to_mem = NULL)
    {
        tweak_callback cb = { on_change, on_select, on_unselect, on_start_edit, on_stop_edit,
                              on_expand, on_collapse, on_update,
                              convert_mem_to_tweak, convert_tweak_to_mem };
        return cb;
    }
};

struct tweak_info
{
    substr name;
    void* value;
    const tweak_callback* cb;
    void* context;
    U8 type;
    U8 value_size;
    U16 flags;
    union
    {
        struct
        {
            S32 value_def;
            S32 value_min;
            S32 value_max;
        } int_context;
        struct
        {
            U32 value_def;
            U32 value_min;
            U32 value_max;
        } uint_context;
        struct
        {
            F32 value_def;
            F32 value_min;
            F32 value_max;
        } float_context;
        struct
        {
            bool value_def;
        } bool_context;
        struct
        {
            U32 value_def;
            U32 labels_size;
            const char** labels;
            void* values;
        } select_context;
        struct
        {
            U32 value_def;
            U32 mask;
        } flag_context;
        struct
        {
            U8 pad[16];
        } all_context;
    };
};

typedef bool(*xDebugRemoveTweaksCallback)(const tweak_info&, void*); // GUESSED NAME

inline void xDebugAddTweak(const char*, const S32*, S32, S32, const tweak_callback*, void*, U32) {}
inline void xDebugAddTweak(const char*, const U8*, U8, U8, const tweak_callback*, void*, U32) {}
inline void xDebugAddTweak(const char*, const F32*, F32, F32, const tweak_callback*, void*, U32) {}
inline void xDebugAddTweak(const char*, const bool*, const tweak_callback*, void*, U32) {}

inline void xDebugRemoveTweak(const char*) {}
inline void xDebugRemoveTweaks(const char*, xDebugRemoveTweaksCallback = NULL, void* = NULL) {}

// GUESSED NAMES
#define xTWEAK(name, v, vmin, vmax, cb, context, flags) xDebugAddTweak(name, v, vmin, vmax, cb, context, flags)
#define xTWEAK_BOOL(name, v, cb, context, flags) xDebugAddTweak(name, v, cb, context, flags)
#define xTWEAK_REMOVE(name) xDebugRemoveTweak(name)

#endif
