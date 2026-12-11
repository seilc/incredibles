#ifndef ZSYMBOL_H
#define ZSYMBOL_H

#include "types.h"

struct xModelInstance;
#if IN_JUL19
struct xVec3;
#endif

namespace z
{
    namespace symbol
    {
        struct symbol_map
        {
            symbol_map* next;
            U32 id;
            xModelInstance* model;
        };

        extern symbol_map* map;

        void init();
#if IN_JUL19
        xModelInstance* find_model_for_symbol(U32 symbol_id);
        void register_symbol(const char* name, const char* model_name);
        void render(xVec3 position, const char* symbol_name);
#endif
    } // namespace symbol
} // namespace z

#endif