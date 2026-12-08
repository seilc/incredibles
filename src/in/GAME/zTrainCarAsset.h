#ifndef ZTRAINCARASSET_H
#define ZTRAINCARASSET_H

#include "xDynAsset.h"
#include "xEntAsset.h"

class zTrainCarAsset : public xDynAsset
{
public:
    xEntAsset ent_asset;
    U32 parent_car;
    U32 start_spline;
    F32 initial_u;
    F32 front_axle_dist;
    F32 rear_axle_dist;
    F32 front_hitch_dist;
    F32 rear_hitch_dist;
    F32 axle_width;
    U8 have_sparks;
    U8 destructible;
    U32 nav_mesh;
    U8 nav_mesh_group_index;
};

#endif
