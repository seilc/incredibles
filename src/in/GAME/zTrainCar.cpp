#include "xCommon.h"
#include "zTrainCar.h"

#include "xCollide.h"
#include "xEvent.h"
#include "xSplineAsset.h"
#include "xString.h"
#include "xstransvc.h"
#include "zBase.h"
#include "zDestructible.h"
#include "zEnt.h"
#include "zNPCNavigationMeshDriven.h"
#include "zTrainPath.h"

#include <string.h>

class zFollowPath
{
public:
    class segment
    {
    public:
        xVec3 pos;
        xVec3 dir;
        x::NURBS* curve;
        F32 forward_u;
        F32 back_u;
        segment* next;
        bool traveling_positive_u;

        static segment* Alloc(segment*& free_segments);
    };

    segment* front;
    segment* free_segments;

    segment* AllocSegment();
    void Init(x::NURBS* curve, F32 u, bool traveling_positive_u);
    void Init(zPathWalker& walker);
    void JumpToCurve(x::NURBS* curve, F32 u, bool traveling_positive_u, xVec3&, xVec3& dir, F32& dir_mag);
    void GetFrontPoint(xVec3& pos, bool& traveling_positive_u);
    void GetPathFront(xVec3& pos, xVec3& dir, F32& dir_mag);
    void ExtendSameCurve(F32 front_u, xVec3& pos, xVec3& dir, F32& dir_mag);
};

class zPathWalker
{
    zFollowPath::segment* segment;
    F32 last_used_u;

public:
    zPathWalker();
    void Start(zFollowPath* path);
    void FindPoint(const xVec3& from_point, F32 distance, xVec3& found_pos);
    void FreeUnusedRearSegments(zFollowPath* path);
    bool CanSplitPath();
    void SplitPath(zFollowPath* new_path);
    void CurrentSpline(x::NURBS*& spline, F32& spline_u);
};

class zTrainCar::front_car_data
{
public:
    x::NURBS* current_path;
    F32 front_u;
    xVec3 spline_dir;
    F32 spline_dir_mag;
    zFollowPath* follow_path;
    F32 velocity;
    F32 dest_velocity;
    F32 acceleration_time_remain;
};

zPathWalker* zTrainCar::walker;
zTrainCar* zTrainCar::first_train_car;
S32 zTrainCar::spark_particle_batch_id = -1;

zFollowPath::segment* zFollowPath::segment::Alloc(segment*& free_segments)
{
    segment* seg;

    if (free_segments) {
        seg = free_segments;
        free_segments = seg->next;
    } else {
        seg = (segment*)xMEMALLOC(sizeof(segment), 0);
    }

    memset(seg, 0, sizeof(segment));
    return seg;
}

zFollowPath::segment* zFollowPath::AllocSegment()
{
    return segment::Alloc(free_segments);
}

void zFollowPath::Init(x::NURBS* curve, F32 u, bool traveling_positive_u)
{
    xVec3 start_pos, start_dir;
    F32 start_dir_mag;

    front = free_segments = NULL;
    JumpToCurve(curve, u, traveling_positive_u, start_pos, start_dir, start_dir_mag);
}

void zFollowPath::Init(zPathWalker& walker)
{
    front = free_segments = NULL;
    walker.SplitPath(this);
}

inline F32 normalize(xVec3& vec)
{
    F32 len = vec.length2();

    if (len < 0.000001f) {
        len = 1.0f;
    }

    len = xsqrt(len);
    vec *= 1.0f / len;
    return len;
}

void zFollowPath::JumpToCurve(x::NURBS* curve, F32 u, bool traveling_positive_u, xVec3&, xVec3& dir, F32& dir_mag)
{
    segment* first = segment::Alloc(free_segments);
    segment* second = segment::Alloc(free_segments);

    second->next = first;
    first->next = front;
    first->curve = NULL;
    second->curve = curve;
    first->forward_u = first->back_u = u;
    second->forward_u = second->back_u = u;
    first->traveling_positive_u = traveling_positive_u;
    second->traveling_positive_u = traveling_positive_u;

    curve->evaluate(u, first->pos);
    second->pos = first->pos;
    curve->evaluate(u, 1, second->dir);

    if (!traveling_positive_u) {
        xVec3Inv(second->dir);
    }

    dir_mag = normalize(second->dir);
    dir = second->dir;

    if (!front) {
        first->dir = dir;
    } else {
        xVec3Sub(first->dir, first->pos, front->pos);
        normalize(first->dir);
    }

    front = second;
}

void zFollowPath::GetFrontPoint(xVec3& pos, bool& traveling_positive_u)
{
    pos = front->pos;
    traveling_positive_u = front->traveling_positive_u;
}

void zFollowPath::GetPathFront(xVec3& pos, xVec3& dir, F32& dir_mag)
{
    pos = front->pos;
    front->curve->evaluate(front->forward_u, 1, dir);
    dir_mag = normalize(dir);

    if (!front->traveling_positive_u) {
        xVec3Inv(dir);
    }
}

void zFollowPath::ExtendSameCurve(F32 front_u, xVec3& pos, xVec3& dir, F32& dir_mag)
{
    front->forward_u = front_u;
    front->curve->evaluate(front_u, front->pos);
    front->curve->evaluate(front_u, 1, front->dir);
    dir_mag = normalize(front->dir);

    if (!front->traveling_positive_u) {
        xVec3Inv(front->dir);
    }

    pos = front->pos;
    dir = front->dir;

    F32 span = xabs(front->forward_u - front->back_u);

    if (span > 10.0f) {
        segment* new_seg = segment::Alloc(free_segments);

        new_seg->pos = front->pos;
        new_seg->dir = front->dir;
        new_seg->curve = front->curve;
        new_seg->forward_u = new_seg->back_u = front->forward_u;
        new_seg->traveling_positive_u = front->traveling_positive_u;
        new_seg->next = front;
        front = new_seg;
    }
}

zPathWalker::zPathWalker()
{
    segment = NULL;
}

void zPathWalker::Start(zFollowPath* path)
{
    segment = path->front;
    last_used_u = segment->forward_u;
}

void IntersectLineWithCircle(const xVec3& line_origin, const xVec3& line_dir, const xVec3& circle_center,
                             F32 circle_radius_squ, xVec3& intersection, F32& line_dist)
{
    F32 a = line_dir.length2();
    F32 b = 2.0f * line_origin.dot(line_dir) - 2.0f * circle_center.dot(line_dir);
    F32 c = line_origin.length2() - 2.0f * line_origin.dot(circle_center) + circle_center.length2() -
            circle_radius_squ;
    F32 under_sqrt_term = b * b - 4.0f * a * c;

    if (under_sqrt_term < 0.0f) {
        xVec3AddScaled(intersection, line_origin, line_dir, 1.0f);
    } else {
        F32 temp1 = xsqrt(under_sqrt_term);
        F32 temp2 = 2.0f * a;
        F32 int_t1 = (-b + temp1) / temp2;
        F32 int_t2 = (-b - temp1) / temp2;

        line_dist = xmin(int_t1, int_t2);
        xVec3AddScaled(intersection, line_origin, line_dir, line_dist);
    }
}

void zPathWalker::FindPoint(const xVec3& from_point, F32 distance, xVec3& found_pos)
{
    F32 dist_squ = distance * distance;

    while (true) {
        if (!segment->next) {
            F32 line_t;
            IntersectLineWithCircle(segment->pos, segment->dir, from_point, dist_squ, found_pos, line_t);
            return;
        }

        xVec3 to_next_pos;
        xVec3Sub(to_next_pos, segment->next->pos, from_point);
        F32 to_next_squ = to_next_pos.length2();

        if (to_next_squ < dist_squ) {
            segment = segment->next;
            last_used_u = segment->forward_u;
            continue;
        }

        if (segment->curve) {
            F32 intersect_u;

            if (segment->curve->circle_intersect(intersect_u, found_pos, last_used_u, segment->back_u, from_point,
                                                 distance) == 1) {
                last_used_u = intersect_u;
            } else {
                return;
            }
        } else {
            F32 line_t;
            IntersectLineWithCircle(segment->pos, segment->dir, from_point, dist_squ, found_pos, line_t);
        }

        return;
    }
}

void zPathWalker::FreeUnusedRearSegments(zFollowPath* path)
{
    if (!segment || !segment->next) {
        return;
    }

    zFollowPath::segment* unneeded_segment = segment->next->next;
    segment->next->next = NULL;

    while (unneeded_segment) {
        zFollowPath::segment* next = unneeded_segment->next;
        unneeded_segment->next = path->free_segments;
        path->free_segments = unneeded_segment;
        unneeded_segment = next;
    }
}

bool zPathWalker::CanSplitPath()
{
    return segment->curve != NULL;
}

void zPathWalker::SplitPath(zFollowPath* new_path)
{
    new_path->front = new_path->AllocSegment();
    new_path->front->back_u = segment->back_u;
    new_path->front->curve = segment->curve;
    new_path->front->traveling_positive_u = segment->traveling_positive_u;
    new_path->front->next = segment->next;
    segment->next = NULL;
    new_path->front->forward_u = last_used_u;
    new_path->front->curve->evaluate(new_path->front->forward_u, new_path->front->pos);
    new_path->front->curve->evaluate(new_path->front->forward_u, 1, new_path->front->dir);
    normalize(new_path->front->dir);

    if (!new_path->front->traveling_positive_u) {
        xVec3Inv(new_path->front->dir);
    }
}

void zPathWalker::CurrentSpline(x::NURBS*& spline, F32& spline_u)
{
    spline = segment->curve;
    spline_u = last_used_u;
}

void zTrainCar::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    ((zTrainCar&)data).Init((zTrainCarAsset*)&asset);
}

void zTrainCar::Init(zTrainCarAsset* asset)
{
    train_asset = asset;
    parent_car = child_car = NULL;

    train_asset->ent_asset.baseType = eBaseTypeTrainCar;
    train_asset->ent_asset.id = train_asset->id;
    train_asset->ent_asset.linkCount = train_asset->linkCount;
    train_asset->ent_asset.baseType = train_asset->baseType;
    xEntInit(this, &train_asset->ent_asset);

    if (linkCount) {
        link = (xLinkAsset*)(train_asset + 1);
    }

    U32 assetID = train_asset->ent_asset.modelInfoID;

    if (!xSTFindAsset(assetID)) {
        assetID = xStrHashCat(assetID, ".dff");
    }

    zEntParseModelInfo(this, assetID);

    chkby = k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC;
    penby |= k_XENT_COLLTYPE_PC;
    collType = k_XENT_COLLTYPE_DYN;
    collLev = k_XENT_COLLLEV_MODEL;
    bound.type = k_XBOUNDTYPE_OBB;
    bound.mat = (xMat4x3*)model->Mat;
#if IN_JUL19
    xBoxForModel(bound.box.box, model, false);
#else
    xBoxForModel(bound.box.box, model, true);
#endif

    xEntInitForType(this);
    xEntEnable(this);

    update = Update;
    move = Move;

    global_car_list_next = first_train_car;
    first_train_car = this;
    eventFunc = Event;
    spark_particle_batch_id = -1;
    have_positions = false;
    leftover_sparks[0] = leftover_sparks[1] = leftover_sparks[2] = leftover_sparks[3] = 0.0f;

#if !IN_JUL19
    if (!front_car) {
        front_car = (front_car_data*)xMEMALLOC(sizeof(front_car_data), 0);
        front_car->velocity = 0.0f;
        front_car->current_path = (x::NURBS*)xSTFindAsset(train_asset->start_spline);
        front_car->front_u = train_asset->initial_u;
        front_car->follow_path = (zFollowPath*)xMEMALLOC(sizeof(zFollowPath), 0);
        front_car->follow_path->Init(front_car->current_path, front_car->front_u, true);
        front_car->current_path->evaluate(front_car->front_u, 0, frame->mat.pos);
        front_car->current_path->evaluate(front_car->front_u, 1, front_car->spline_dir);
        front_car->spline_dir_mag = normalize(front_car->spline_dir);
    }
#endif

    destructible = NULL;

    U32 size = 0;
    U32 newid = xStrHashCat(model->modelID, "_destruct");
    xDestructibleAsset* destruct = (xDestructibleAsset*)xSTFindAsset(newid, &size);

    if (destruct) {
        zDestructibleAsset_Init(newid, destructible, this, this->asset->modelInfoID);
    }

    if (destructible) {
        destructible->base_model = model;
        destructible->base_collision = collModel;
        destructible->has_animation = false;
    }
}

void zTrainCar::Setup()
{
    if (train_asset->nav_mesh) {
        U32 asset_size;
        void* navmesh_asset_ptr = xSTFindAsset(train_asset->nav_mesh, &asset_size);

        driven_nav_mesh = zNPC::navigation_mesh_driven::Get((zNPC::navigation_mesh*)navmesh_asset_ptr, 0);

        if (driven_nav_mesh) {
            if (train_asset->nav_mesh_group_index >= driven_nav_mesh->NumGroups()) {
                driven_nav_mesh = NULL;
            } else {
                xMat4x3 mesh_local_origin;

                xMat3x3Euler(&mesh_local_origin, train_asset->ent_asset.ang.x, train_asset->ent_asset.ang.y,
                             train_asset->ent_asset.ang.z);
                xVec3Copy(&mesh_local_origin.pos, &train_asset->ent_asset.pos);
                driven_nav_mesh->Init(train_asset->nav_mesh_group_index, mesh_local_origin);
            }
        }
    }
}

void zTrainCar::Event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                      U32 toParamWidgetID)
{
    ((zTrainCar*)to)->Event(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zTrainCar::Event(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    bool send_event_to_destructible = false;

    switch (toEvent) {
    case eEventTrainSetSpeed:
        if (toParam) {
            ChangeSpeed(toParam[0], toParam[1]);
        }
        break;
    case eEventTrainCarDetach:
        Detach();
        break;
    case eEventTrainCarExplode:
        Explode();
        send_event_to_destructible = false;
        break;
    case eEventHit:
        send_event_to_destructible = false;
        break;
    }

    if (send_event_to_destructible == true && destructible && from != this) {
        zDestructibleAsset_EventCB(this, from, destructible, toEvent, toParam, toParamWidget, toParamWidgetID);
    }
}

void zTrainCar::MapCarPointers()
{
    for (zTrainCar* current_car = first_train_car; current_car; current_car = current_car->global_car_list_next) {
        if (current_car->train_asset->parent_car) {
            zTrainCarAsset* search_for_asset = (zTrainCarAsset*)xSTFindAsset(current_car->train_asset->parent_car);
            zTrainCar* found_car = first_train_car;

            while (found_car && found_car->train_asset != search_for_asset) {
                found_car = found_car->global_car_list_next;
            }

            if (found_car == current_car) {
                current_car->parent_car = NULL;
            } else {
                current_car->parent_car = found_car;
                found_car->child_car = current_car;
            }
        }
    }

    first_train_car = NULL;
}

void zTrainCar::Update(xEnt* ent, xScene* scene, F32 dt)
{
    zTrainCar* _this = (zTrainCar*)ent;

    if (_this->destructible) {
        zDestructibleAsset_Update(_this, _this->destructible, scene, dt);
    }

    if (first_train_car) {
        MapCarPointers();
        zTrainPathJunction::InitDone();
        InitParticles();
    }

    if (!_this->parent_car) {
#if IN_JUL19
        if (!_this->front_car) {
            _this->front_car = (front_car_data*)xMEMALLOC(sizeof(front_car_data), 0);
            _this->front_car->velocity = 0.0f;
            _this->front_car->current_path = (x::NURBS*)xSTFindAsset(_this->train_asset->start_spline);
            _this->front_car->front_u = _this->train_asset->initial_u;
            _this->front_car->follow_path = (zFollowPath*)xMEMALLOC(sizeof(zFollowPath), 0);
            _this->front_car->follow_path->Init(_this->front_car->current_path, _this->front_car->front_u, true);
            _this->front_car->current_path->evaluate(_this->front_car->front_u, 0, _this->frame->mat.pos);
            _this->front_car->current_path->evaluate(_this->front_car->front_u, 1, _this->front_car->spline_dir);
            _this->front_car->spline_dir_mag = normalize(_this->front_car->spline_dir);
        }
#endif

        zPathWalker walker;

        zTrainCar::walker = &walker;
        _this->Update(scene, dt);
        walker.FreeUnusedRearSegments(_this->front_car->follow_path);
        zTrainCar::walker = NULL;
    }
}

void zTrainCar::Update(xScene* scene, F32 dt)
{
    xVec3 prev_front_axle_pos = front_axle_pos;
    xVec3 prev_rear_axle_pos = rear_axle_pos;

    xEntUpdate(this, scene, dt);

    zTrainCar* front = GetLeadCar();

    if (train_asset->have_sparks == 1 && have_positions == true) {
        UpdateSparks(dt, prev_front_axle_pos, front_axle_pos, frame->mat.right, train_asset->axle_width,
                     leftover_sparks[0], front->front_car->velocity);
        UpdateSparks(dt, prev_front_axle_pos, front_axle_pos, frame->mat.right, -train_asset->axle_width,
                     leftover_sparks[1], front->front_car->velocity);
        UpdateSparks(dt, prev_rear_axle_pos, rear_axle_pos, frame->mat.right, train_asset->axle_width,
                     leftover_sparks[2], front->front_car->velocity);
        UpdateSparks(dt, prev_rear_axle_pos, rear_axle_pos, frame->mat.right, -train_asset->axle_width,
                     leftover_sparks[3], front->front_car->velocity);
    }

    have_positions = true;

    if (driven_nav_mesh) {
        driven_nav_mesh->UpdateGroup(train_asset->nav_mesh_group_index, &frame->mat);
    }

    if (child_car) {
        child_car->Update(scene, dt);
    }
}

void zTrainCar::Save(xSerial* s)
{
    xEntSave(this, s);
}

void zTrainCar::Move(xEnt* _this, xScene* scene, F32 dt, xEntFrame* frame)
{
    ((zTrainCar*)_this)->Move(scene, dt, frame);
}

void zTrainCar::Move(xScene* scene, F32 dt, xEntFrame* frame)
{
    if (dt < 0.001f) {
        return;
    }

    if (!parent_car) {
        MoveAsFront(scene, dt, frame);
    } else {
        MoveFollowParent(scene, dt, frame);
    }
}

void zTrainCar::MoveAsFront(xScene*, F32 dt, xEntFrame* frame)
{
    if (front_car->acceleration_time_remain <= dt) {
        front_car->velocity = front_car->dest_velocity;
        front_car->acceleration_time_remain = 0.0f;
    } else {
        front_car->velocity +=
            (front_car->dest_velocity - front_car->velocity) * (dt / front_car->acceleration_time_remain);
        front_car->acceleration_time_remain -= dt;
    }

    FrontCarUpdateFrontAxle(dt, front_axle_pos);
    walker->Start(front_car->follow_path);

    xVec3 center_track_loc;
    walker->FindPoint(front_axle_pos, train_asset->front_axle_dist, center_track_loc);
    walker->FindPoint(front_axle_pos, train_asset->front_axle_dist + train_asset->rear_axle_dist, rear_axle_pos);

    xVec3 old_pos = frame->mat.pos;
    PositionCar(front_axle_pos, rear_axle_pos);
    ComputeCurviness(center_track_loc);

    xVec3 pos_change;
    xVec3Sub(pos_change, frame->mat.pos, old_pos);
    xVec3SMul(frame->vel, pos_change, 1.0f / dt);
}

void zTrainCar::MoveFollowParent(xScene*, F32 dt, xEntFrame* frame)
{
    walker->FindPoint(parent_car->rear_axle_pos,
                      parent_car->train_asset->rear_hitch_dist + train_asset->front_hitch_dist, front_axle_pos);

    xVec3 center_track_loc;
    walker->FindPoint(front_axle_pos, train_asset->front_axle_dist, center_track_loc);
    walker->FindPoint(front_axle_pos, train_asset->front_axle_dist + train_asset->rear_axle_dist, rear_axle_pos);

    xVec3 old_pos = frame->mat.pos;
    PositionCar(front_axle_pos, rear_axle_pos);
    ComputeCurviness(center_track_loc);

    xVec3 pos_change;
    xVec3Sub(pos_change, frame->mat.pos, old_pos);
    xVec3SMul(frame->vel, pos_change, 1.0f / dt);
}

void zTrainCar::PositionCar(const xVec3& front_axle, const xVec3& rear_axle)
{
    xVec3Sub(frame->mat.at, front_axle, rear_axle);
    frame->mat.at.safe_normalize(xVec3::m_UnitAxisZ);
    xVec3AddScaled(frame->mat.pos, rear_axle, frame->mat.at, train_asset->rear_axle_dist);
    v3cross(frame->mat.right., xVec3::m_UnitAxisY., frame->mat.at.);
    frame->mat.right.normalize();
    v3cross(frame->mat.up., frame->mat.at., frame->mat.right.);
}

void zTrainCar::FrontCarUpdateFrontAxle(F32 dt, xVec3& front_axle_pos)
{
    F32 distance = dt * front_car->velocity;

    if (distance <= 0.0f) {
        bool traveling_positive_u;
        front_car->follow_path->GetFrontPoint(front_axle_pos, traveling_positive_u);
    } else {
        while (distance > 0.0f) {
            bool traveling_positive_u;
            front_car->follow_path->GetFrontPoint(front_axle_pos, traveling_positive_u);

            if (traveling_positive_u == true) {
                F32 new_u = front_car->front_u + distance / front_car->spline_dir_mag;
                F32 end = front_car->current_path->end();

                if (new_u > end) {
                    front_car->follow_path->ExtendSameCurve(end, front_axle_pos, front_car->spline_dir,
                                                            front_car->spline_dir_mag);
                    distance *= (end - front_car->front_u) / (new_u - front_car->front_u);

                    if (!FrontCarJumpCurve(front_axle_pos, true)) {
                        break;
                    }

                    continue;
                }

                front_car->front_u = new_u;
                distance = 0.0f;
            } else {
                F32 new_u = front_car->front_u - distance / front_car->spline_dir_mag;
                F32 start = front_car->current_path->start();

                if (new_u < start) {
                    front_car->follow_path->ExtendSameCurve(start, front_axle_pos, front_car->spline_dir,
                                                            front_car->spline_dir_mag);
                    distance *= (start - front_car->front_u) / (new_u - front_car->front_u);

                    if (!FrontCarJumpCurve(front_axle_pos, false)) {
                        break;
                    }

                    continue;
                }

                front_car->front_u = new_u;
                distance = 0.0f;
            }

            front_car->follow_path->ExtendSameCurve(front_car->front_u, front_axle_pos, front_car->spline_dir,
                                                    front_car->spline_dir_mag);
        }
    }
}

bool zTrainCar::FrontCarJumpCurve(xVec3& front_axle_pos, bool going_increasing_u_old)
{
    zTrainPathJunction* junct = zTrainPathJunction::GetPathEnd(front_car->current_path, going_increasing_u_old);

    if (!junct) {
        return false;
    }

    zEntEvent(junct, eEventTrainJunctPassed);

    bool going_increasing_u_new;
    junct->GetCurrentOut(front_car->current_path, going_increasing_u_new);

    if (going_increasing_u_new == true) {
        front_car->front_u = front_car->current_path->start();
    } else {
        front_car->front_u = front_car->current_path->end();
    }

    front_car->follow_path->JumpToCurve(front_car->current_path, front_car->front_u, going_increasing_u_new,
                                        front_axle_pos, front_car->spline_dir, front_car->spline_dir_mag);
    return true;
}

void zTrainCar::ChangeSpeed(F32 new_speed, F32 speedup_time)
{
    if (parent_car) {
        return;
    }

    if (new_speed < 0.0f) {
        new_speed = 0.0f;
    }

    if (new_speed > 400.0f) {
        new_speed = 400.0f;
    }

    if (speedup_time < 0.0f) {
        speedup_time = 0.0f;
    }

    if (speedup_time > 10000.0f) {
        speedup_time = 10000.0f;
    }

    front_car->dest_velocity = new_speed;
    front_car->acceleration_time_remain = speedup_time;

    if (front_car->acceleration_time_remain <= 0.0f) {
        front_car->velocity = front_car->dest_velocity;
        front_car->acceleration_time_remain = 0.0f;
    }
}

zTrainCar* zTrainCar::GetLeadCar()
{
    zTrainCar* front = this;

    while (front->parent_car) {
        front = front->parent_car;
    }

    return front;
}

void zTrainCar::Detach()
{
    zTrainCar* lead_car = GetLeadCar();

    if (lead_car == this) {
        return;
    }

    zPathWalker walker;
    walker.Start(lead_car->front_car->follow_path);

    xVec3 front_axle_pos;
    bool traveling_positive_u;
    lead_car->front_car->follow_path->GetFrontPoint(front_axle_pos, traveling_positive_u);

    xVec3 rear_axle_pos;
    walker.FindPoint(front_axle_pos, lead_car->train_asset->front_axle_dist + lead_car->train_asset->rear_axle_dist,
                     rear_axle_pos);

    zTrainCar* ahead_car = lead_car;
    zTrainCar* this_car = lead_car->child_car;

    while (true) {
        if (!this_car) {
            break;
        }

        walker.FindPoint(rear_axle_pos,
                         ahead_car->train_asset->rear_hitch_dist + this_car->train_asset->front_hitch_dist,
                         front_axle_pos);

        if (this_car == this) {
            if (!walker.CanSplitPath()) {
                return;
            }

            front_car = (front_car_data*)xMEMALLOC(sizeof(front_car_data), 0);
            front_car->follow_path = (zFollowPath*)xMEMALLOC(sizeof(zFollowPath), 0);
            front_car->follow_path->Init(walker);
            walker.CurrentSpline(front_car->current_path, front_car->front_u);
            front_car->follow_path->GetPathFront(front_axle_pos, front_car->spline_dir, front_car->spline_dir_mag);
            front_car->velocity = lead_car->front_car->velocity;
            front_car->dest_velocity = lead_car->front_car->dest_velocity;
            front_car->acceleration_time_remain = lead_car->front_car->acceleration_time_remain;
            ahead_car->child_car = NULL;
            this_car->parent_car = NULL;
            return;
        }

        walker.FindPoint(front_axle_pos,
                         this_car->train_asset->front_axle_dist + this_car->train_asset->rear_axle_dist,
                         rear_axle_pos);
        ahead_car = this_car;
        this_car = this_car->child_car;
    }
}

void zTrainCar::Explode()
{
    if (destructible) {
        F32 uber_damage = 1000.0f;
        zDestructibleAsset_EventCB(this, NULL, destructible, eEventHit, &uber_damage, NULL, 0);
    }

    if (child_car) {
        child_car->Detach();
    }

    if (parent_car) {
        parent_car->child_car = NULL;
        parent_car = NULL;
    }

    if (front_car) {
        front_car->velocity = 0.0f;
        front_car->dest_velocity = 0.0f;
    }

    chkby = k_XENT_COLLTYPE_NONE;
    penby = k_XENT_COLLTYPE_NONE;
    collType = k_XENT_COLLTYPE_NONE;
    collLev = k_XENT_COLLLEV_FASTEST;
    bound.type = k_XBOUNDTYPE_NONE;
    xEntDisable(this);
}

void zTrainCar::InitParticles()
{
}

void zTrainCar::UpdateSparks(F32, const xVec3&, const xVec3&, const xVec3&, F32, F32&, F32)
{
}

void zTrainCar::ComputeCurviness(const xVec3& center_point_on_track)
{
    xVec3 center_off_track;
    xVec3Sub(center_off_track, center_point_on_track, frame->mat.pos);

    F32 center_offset = xabs(frame->mat.right.dot(center_off_track));
    F32 car_length = train_asset->front_axle_dist + train_asset->rear_axle_dist;

    if (car_length < 2.0f) {
        car_length = 2.0f;
    }

    cur_pos_curviness = center_offset / car_length;

    if (cur_pos_curviness < 0.0f) {
        cur_pos_curviness = 0.0f;
    } else if (cur_pos_curviness > 0.01f) {
        cur_pos_curviness = 0.01f;
    }
}

void zTrainCar::Reset()
{
    first_train_car = NULL;
    walker = NULL;
    spark_particle_batch_id = -1;
}
