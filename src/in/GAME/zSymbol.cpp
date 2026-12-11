#include "xCommon.h"
#include "zSymbol.h"

#include "xCam.h"
#if IN_JUL19
#include "xModelAsset.h"
#include "xstransvc.h"
#include "xString.h"
#include "zEnt.h"
#include "zGlobals.h"
#endif

namespace z
{
    namespace symbol
    {
        symbol_map* map = NULL;

        void init()
        {
            map = NULL;
        }

#if IN_JUL19
        xModelInstance* find_model_for_symbol(U32 symbol_id)
        {
            for (symbol_map* symbol_node = map; symbol_node; symbol_node = symbol_node->next) {
                if (symbol_node->id == symbol_id) {
                    return symbol_node->model;
                }
            }
            return NULL;
        }

        void register_symbol(const char* name, const char* model_name)
        {
            if (find_model_for_symbol(xStrHash(name))) {
                return;
            }

            symbol_map* node = (symbol_map*)xMEMALLOC(sizeof(symbol_map), 0);
            node->next = map;
            node->id = xStrHash(name);

            xModelAssetInfo* minf = (xModelAssetInfo*)xSTFindAsset(xStrHashCat(xStrHash(model_name), ".minf"));
            if (minf) {
                node->model = zEntRecurseModelInfo(minf, NULL);
            } else {
                RpAtomic* imodel = (RpAtomic*)xSTFindAsset(xStrHash(model_name));
                if (!imodel) {
                    imodel = (RpAtomic*)xSTFindAsset(xStrHashCat(xStrHash(model_name), ".dff"));
                }
                node->model = xModelInstanceAlloc(imodel, NULL, 0, 0, NULL);
            }

            map = node;
        }

        void render(xVec3 position, const char* symbol_name)
        {
            xModelInstance* model = find_model_for_symbol(xStrHash(symbol_name));
            if (!model) {
                return;
            }

            xVec3 delta = position - globals.cam->mat.pos;
            if (delta.length() < 0.1f) {
                return;
            }

            delta.y = 0.0f;
            F32 ds2 = delta.x * delta.x + delta.z * delta.z;
            if (ds2 < 0.1f) {
                return;
            }

            delta.normalize();
            xMat4x3* frame = xModelGetFrame(model);
            frame->pos = position;
            frame->up = g_Y3;
            frame->right = delta;
            xVec3Cross(&frame->at, &frame->right, &g_Y3);
            xModelRender(model);
        }
#endif
    } // namespace symbol
} // namespace z