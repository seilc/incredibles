#ifndef ZTEXTBOX_H
#define ZTEXTBOX_H

#include "xBase.h"
#include "xDynAsset.h"
#include "xFont.h"

struct xScene;

struct ztextbox : xBase
{
    struct asset_type : xDynAsset
    {
        struct color_type
        {
            U8 r, g, b, a;
        };

        U32 text;
        basic_rect<F32> bounds;
        U32 font;
        struct
        {
            F32 width;
            F32 height;
        } size;
        struct
        {
            F32 x;
            F32 y;
        } space;
        color_type color;
        struct
        {
            F32 left;
            F32 top;
            F32 right;
            F32 bottom;
        } inset;
        enum
        {
            XJ_LEFT,
            XJ_CENTER,
            XJ_RIGHT
        } xjustify;
        enum
        {
            YJ_TOP,
            YJ_CENTER,
            YJ_BOTTOM
        } yjustify;
        enum
        {
            EX_UP,
            EX_CENTER,
            EX_DOWN,
            MAX_EX
        } expand;
        F32 max_height;
        struct
        {
            U32 type;
            color_type color;
            U32 texture;
            F32 borderU;
            F32 borderV;
            F32 borderWidth;
            F32 borderHeight;
        } backdrop;
        color_type shadowColor;
        F32 shadowOffsetX;
        F32 shadowOffsetY;
    };

    enum { MAX_SEGMENTS = 16 };

    struct
    {
        bool active : 1;
        bool dirty : 1;
        bool show_backdrop : 1;
    } flag;
    const asset_type* asset;
    xtextbox tb;
    char* segments[MAX_SEGMENTS];
    size_t segments_size;
    ztextbox* next;
    ztextbox* prev;
    RwRaster* bgtex;

    static void init();
    static void load(xBase& data, xDynAsset& asset, size_t asset_size);
    static void update_all(xScene& s, F32 dt);
    static void render_all();
    void load(const asset_type& a);
    void update(xScene&, F32);
    void reset();
    void render();
    void render_backdrop();
    void activate();
    void deactivate();
    void set_text(const char* s);
    void set_text(U32 id);
    void add_text(const char* s);
    void add_text(U32 id);
    void clear_text();
    void refresh();
    void get_text(char* buffer, size_t buffer_size) const;
};

inline xColor convert(const ztextbox::asset_type::color_type& c)
{
    xColor oc;
    oc.r = c.r; oc.g = c.g; oc.b = c.b; oc.a = c.a;
    return oc;
}

#endif
