#ifndef ZTRAINCAR_H
#define ZTRAINCAR_H

#include "xEnt.h"
#include "zTrainCarAsset.h"

namespace zNPC
{
    struct navigation_mesh_driven;
}

struct zDestructible;
class zFollowPath;
class zPathWalker;

void IntersectLineWithCircle(const xVec3& line_origin, const xVec3& line_dir, const xVec3& circle_center,
                             F32 circle_radius_squ, xVec3& intersection, F32& line_dist);

class zTrainCar : public xEnt
{
    class front_car_data;

    front_car_data* front_car;
    zTrainCarAsset* train_asset;
    zTrainCar* parent_car;
    zTrainCar* child_car;
    xVec3 front_axle_pos;
    xVec3 rear_axle_pos;
    bool have_positions;
    zTrainCar* global_car_list_next;
    zDestructible* destructible;
    F32 cur_pos_curviness;
    F32 leftover_sparks[4];
    zNPC::navigation_mesh_driven* driven_nav_mesh;

public:
    static zPathWalker* walker;
    static zTrainCar* first_train_car;
    static S32 spark_particle_batch_id;

    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    void Init(zTrainCarAsset* asset);
    void Setup();
    static void Event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                      U32 toParamWidgetID);
    void Event(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    static void MapCarPointers();
    static void Update(xEnt* ent, xScene* scene, F32 dt);
    void Update(xScene* scene, F32 dt);
    void Save(xSerial* s);
    static void Move(xEnt* _this, xScene* scene, F32 dt, xEntFrame* frame);
    void Move(xScene* scene, F32 dt, xEntFrame* frame);
    void MoveAsFront(xScene*, F32 dt, xEntFrame* frame);
    void MoveFollowParent(xScene*, F32 dt, xEntFrame* frame);
    void PositionCar(const xVec3& front_axle, const xVec3& rear_axle);
    void FrontCarUpdateFrontAxle(F32 dt, xVec3& front_axle_pos);
    bool FrontCarJumpCurve(xVec3& front_axle_pos, bool going_increasing_u_old);
    void ChangeSpeed(F32 new_speed, F32 speedup_time);
    zTrainCar* GetLeadCar();
    void Detach();
    void Explode();
    static void InitParticles();
    void UpdateSparks(F32, const xVec3&, const xVec3&, const xVec3&, F32, F32&, F32);
    void ComputeCurviness(const xVec3& center_point_on_track);
    static void Reset();
};

#endif
