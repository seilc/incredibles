#include "xCommon.h"
#include "zHud.h"

#include "containers.h"
#include "xCam.h"
#include "xHud.h"
#include "zGame.h"
#include "zGlobals.h"

namespace {

void EventHandlerFunc(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                      U32 toParamWidgetID)
{
    zHud::hud_element* element = (zHud::hud_element*)to;
    element->handle_event(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

} // namespace

namespace zHud {

RwCamera* HudCamera;
RpWorld* HudWorld;

void hud_element::init()
{
    eventFunc = EventHandlerFunc;
    xBaseEnable(this);
}

void hud_system::startup()
{
}

void hud_system::shutdown()
{
}

void hud_system::init()
{
    last_paused = false;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    hide_count = 0;
#endif
    xhud::init();

    for (hud_element* element = elements; element; element = element->next()) {
        element->init();
    }
}

void hud_system::update(F32 dt)
{
    if (!last_paused && zGameIsPaused()) {
        hide();
        last_paused = true;
    }
    else if (last_paused && !zGameIsPaused()) {
        show();
        last_paused = false;
    }
    for (hud_element* element = elements; element; element = element->next()) {
        element->update(dt);
    }

    xhud::update(dt);
}

void hud_system::render()
{
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    if (globals.cmgr) {
        return;
    }
#endif

    xhud::render();
}

void hud_system::show()
{
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    hide_count--;
    if (hide_count < 0) {
        hide_count = 0;
    }
    if (hide_count == 0) {
#endif
        for (hud_element* element = elements; element; element = element->next()) {
            element->show();
        }
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    }
#endif
}

void hud_system::hide()
{
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    hide_count++;
    if (hide_count == 1) {
#endif
        for (hud_element* element = elements; element; element = element->next()) {
            element->hide();
        }
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    }
#endif
}

void hud_system::add(hud_element* element)
{
    element->setup();
    element->_next = elements;
    elements = element;
}

void hud_system::destroy()
{
    for (hud_element* element = elements; element; element = element->next()) {
        element->destroy();
    }
    elements = NULL;
    xhud::destroy();
}

hud_system& hud_system::instance()
{
    static hud_system _instance;
    return _instance;
}

} // namespace zHud
