#ifndef XHUDASSET_H
#define XHUDASSET_H

#include "xHud.h"
#include "xDynAsset.h"
#include "xLinkAsset.h"

namespace xhud {

struct asset : xDynAsset
{
    xVec3 loc;
    xVec3 size;

    static const char* type_name() { return "hud"; }
};

struct model_asset : asset
{
    U32 model;

    static const char* type_name() { return "hud:model"; }
};

struct image_asset : asset
{
    U32 image;

    static const char* type_name() { return "hud:image"; }
};

struct text_asset : asset
{
    U32 text_box;
    U32 text;

    static const char* type_name() { return "hud:text"; }
};

struct meter_asset : asset
{
    F32 start_value;
    F32 min_value;
    F32 max_value;
    F32 increment_time;
    F32 decrement_time;
    struct
    {
        U32 start_increment;
        U32 increment;
        U32 start_decrement;
        U32 decrement;
    } sound;

    static const char* type_name() { return "hud:meter"; }
};

struct font_meter_asset : meter_asset
{
    font_context font;

    static const char* type_name() { return "hud:meter:font"; }
};

struct model_info
{
    U32 id;
    xVec3 loc;
    xVec3 size;
};

#define NUM_METER_MODELS 2 // GUESSED NAME

struct unit_meter_asset : meter_asset
{
    model_info model[NUM_METER_MODELS];
    xVec3 offset;
    U32 fill_forward;

    static const char* type_name() { return "hud:meter:unit"; }
};

}

#endif
