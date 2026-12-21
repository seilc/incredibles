#include "xCommon.h"
#include "xCamFollow.h"

#include "xCollideFast.h"
#include "xCollideSweptSphere.h"
#include "xEnt.h"
#include "xScene.h"

#include "decomp.h"

extern xGrid colls_grid;
extern xGrid colls_oso_grid;

DECOMP_FORCEFLOAT(0.0f)
DECOMP_FORCEBLOCK((xVec2* v, const xVec3* t) {
    v->assign(t->x, t->z);
})

DECOMP_FORCEBLOCK((xVec3* v) {
    v->negate();
})

DECOMP_FORCEBLOCK((xCamConfigFollow::zone_data& o, const xCamConfigFollow::zone_data& i, F32 s) {
    xCam::blend3(o, i, i, i, s);
})

DECOMP_FORCEBLOCK((F32& s, F32& v, F32 dt, F32 k) {
    F32 e = xDampSpringCoeff(dt, k);
    xCam::spring_interp(s, v, s, s, dt, k, e);
    xCam::spring_interp(s, v, s, s, dt, k);
    xDampSpring(s, v, dt, k);
})

DECOMP_FORCEBLOCK((xVec3* v, xVec2* o) {
    xVec3Length(v);
    o->length();
})

DECOMP_FORCEBLOCK((xVec2* a, const xVec2& b, F32 f) {
    *a = b;
    *a /= f;
    *a *= f;
    *a -= b;
    a->dot(b);
})

DECOMP_FORCEBLOCK((xEnt* ent) {
    xEntIsVisible(ent);
})
