#ifndef XENV_H
#define XENV_H

#include "xLightKit.h"

#include "iEnv.h"

struct xEnv
{
    iEnv* geom;
    iEnv ienv;
    xLightKit* lightKit;
};

extern xEnv* gCurXEnv;

void xEnvLoadJSPList(xEnv* env, S32 dataType);
void xEnvSetup(xEnv* env);
void xEnvFree(xEnv* env);
void xEnvRender(xEnv* env, bool alpha);

inline bool xEnvIsJSPActive(const xEnv* env, S32 which)
{
    return iEnvIsJSPActive(env->geom, which);
}

inline xBox* const xEnvGetBBox(xEnv* env)
{
    return (xBox*)iEnvGetBBox(env->geom);
}

#endif
