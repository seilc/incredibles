#include "xCommon.h"
#include "xRMemData.h"

#include <string.h>

static U32 g_total_alloc = 0;

void* RyzMemData::operator new(size_t amt, S32, RyzMemGrow* growCtxt)
{
    void* mem;

    S32 dogrow = TRUE;

    if (!growCtxt) {
        dogrow = FALSE;
    } else if (!growCtxt->IsEnabled()) {
        dogrow = FALSE;
    }

    if (dogrow) {
        mem = xMEMGROWALLOC(amt);
    } else {
        mem = xMEMALLOC(amt, 0);
    }

    memset(mem, 0, 4);

    return mem;
}

void RyzMemData::operator delete(void*)
{
    return;
}
