#ifndef ZASYNC_H
#define ZASYNC_H

#include "types.h"

namespace zAsync {

class Screen
{
public:
    virtual void Init() = 0;
    virtual void Update(F32 dt) = 0;
    virtual void Render() = 0;
    virtual void Exit() = 0;
};

void Init(Screen* scr);
void Allocate();
void Free();
#if PS2
void RenderThread(void*);
#else
void* RenderThread(void*);
#endif

} // namespace zAsync

#endif
