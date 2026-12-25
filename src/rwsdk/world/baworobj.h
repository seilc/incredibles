#ifndef BAWOROBJ_H
#define BAWOROBJ_H

#include "rpworld.h"

#ifdef __cplusplus
extern "C" {
#endif

RwBool _rpLightTieDestroy(RpLightTie* tie);
RwBool _rpTieDestroy(RpTie* tie);
RwBool _rpWorldObjRegisterExtensions(void);
#ifdef RWDEBUG
void _rwCameraAssertWorld(RwCamera* camera, RpWorld* world);
#endif

#ifdef __cplusplus
}
#endif

#ifndef RWDEBUG
#define _rwCameraAssertWorld(_camera, _world)
#endif

#endif
