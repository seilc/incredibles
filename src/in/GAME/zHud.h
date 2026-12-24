#ifndef ZHUD_H
#define ZHUD_H

#include "xBase.h"

namespace zHud {

class hud_element : public xBase
{
    friend class hud_system;

    hud_element* _next;

public:
    virtual void init();
    virtual void setup() {}
    virtual void update(F32) {}
    virtual void destroy() {}
    virtual void show() = 0;
    virtual void hide() = 0;
    virtual void handle_event(xBase*, U32, const F32*, xBase*, U32) {}
#if !IN_AUG05 && !IN_AUG10
    virtual void reset() = 0;
#endif

    hud_element* next()
    {
        return _next;
    }
};

class hud_system
{
    hud_element* elements;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    S8 hide_count;
#endif
    bool last_paused;

    hud_system() {}

public:
    static void startup();
    static void shutdown();
    void init();
    void update(F32 dt);
    void render();
    void show();
    void hide();
    void add(hud_element* element);
    void destroy();
    static hud_system& instance();
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    bool is_shown() { return hide_count == 0; }
#endif
};

} // namespace zHud

#endif
