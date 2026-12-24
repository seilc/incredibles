#ifndef ZASSETTYPES_H
#define ZASSETTYPES_H

#include "types.h"
#include "xBaseAsset.h"
#include "xVec3.h"
#include "zNPCTypes.h"

namespace x
{
    struct NURBS;

    void* Spline_Read(void*, U32, void* indata, U32 insize, U32* outsize);
} // namespace x

namespace zAsset
{
    struct spline_path : xBaseAsset
    {
        U8 exclusive;
        U8 used;
        U8 has_hover;
        U16 forwards_count;
        U16 backwards_count;
        F32 speed;
        F32 hover_time;
        xVec3 hover_point;
        union
        {
            struct
            {
                U32 spline_id;
                U32* forward_ids;
                U32* backward_ids;
            };
            struct
            {
                x::NURBS* spline;
                spline_path** forward_paths;
                spline_path** backward_paths;
            };
        };

        static void* init(void*, U32, void* indata, U32 insize, U32* outsize);
    };
} // namespace zAsset

void zAssetStartup();
void zAssetShutdown();
void* RWTX_Read(void*, U32, void* indata, U32 insize, U32* outsize);
void TextureRW3_Unload(void* userdata, U32);

en_npctyp GetBrainID(U32 brainNameHash, U32 assetid);

#endif
