#include "xCommon.h"
#include "zTaskBox.h"

#include "xDynAsset.h"
#include "xEvent.h"
#include "xGroup.h"
#include "xserializer.h"
#include "xTextAsset.h"
#include "zBase.h"
#include "zScene.h"

struct ztaskbox::asset_type : xDynAsset
{
    U8 persistent : 8;
    U8 loop : 8;
    U8 enable : 8;
    U8 retry : 8;
    U32 talk_box;
    U32 next_task;
    U32 stages[MAX_STATE];
};

ztaskbox::talk_callback* ztaskbox::tcb;

namespace {

struct
{
    ztaskbox* active;
} shared;

} // namespace

class ztaskbox::talk_callback : public ztalkbox::callback
{
public:
    void reset(ztaskbox& task)
    {
        this->task = &task;
        answer = ztalkbox::ANSWER_CONTINUE;
    }

    virtual void on_start()
    {
        task->on_talk_start();
    }

    virtual void on_stop()
    {
        task->on_talk_stop(answer);
    }

    virtual void on_answer(ztalkbox::answer_enum answer)
    {
        this->answer = answer;
    }

    ztaskbox* task;
    ztalkbox::answer_enum answer;
};

void ztaskbox::load(const asset_type& a)
{
    xBaseInit(this, &a);
    baseType = eBaseTypeTaskBox;
    asset = &a;
    eventFunc = cb_dispatch;
    if (linkCount) link = (xLinkAsset*)(&a + 1);
    state = STATE_INVALID;
    if (a.enable) {
        flag.enabled = 1;
        set_state(STATE_BEGIN);
        current = this;
    } else {
        flag.enabled = 0;
        current = NULL;
    }
    flag.running = 0;
    if (a.persistent) baseFlags |= k_XBASE_IS_PERSISTENT;
}

void ztaskbox::read(xSerial& s)
{
    U8 state = this->state;
    s.Read(&state);
    set_state((state_enum)state);
}

void ztaskbox::write(xSerial& s)
{
    s.Write((U8)state);
}

void ztaskbox::start_talk(zNPC::base* npc)
{
    if (!current) return;
    if (current != this) {
        current->set_callback(cb);
        current->start_talk(NULL);
        return;
    }

    if (!flag.enabled || state == STATE_INVALID) return;
    if (shared.active && shared.active != this)
        shared.active->stop_talk();

    ztalkbox* talk = (ztalkbox*)zSceneFindObject(asset->talk_box);
    if (!talk) return;

    const char* s = get_text(asset->stages[state]);
    if (!s) return;

    shared.active = this;

    tcb->reset(*this);
    talk->start_talk(s, tcb, npc);
}

void ztaskbox::stop_talk()
{
    if (!current) return;
    if (current != this) { current->stop_talk(); return; }
    if (!flag.enabled || state == STATE_INVALID) return;
    if (shared.active != this) return;

    ztalkbox* talk = (ztalkbox*)zSceneFindObject(asset->talk_box);
    if (!talk) return;

    talk->stop_talk();

    shared.active = NULL;
}

void ztaskbox::enable()
{
    if (flag.enabled) return;
    flag.enabled = 1;
    set_state(STATE_BEGIN);
}

void ztaskbox::disable()
{
    if (!flag.enabled) return;
    stop_talk();
    flag.enabled = 0;
    set_state(STATE_INVALID);
}

#if IN_JUL19
bool ztaskbox::enabled()
{
    if (!current) return false;
    if (current == this && flag.enabled) return true;
    return current->enabled();
}
#endif

void ztaskbox::reset()
{
    disable();
    if (asset->enable) enable();
}

void ztaskbox::initiate()
{
    if (state == STATE_BEGIN)
        set_state(STATE_DESCRIPTION);
}

void ztaskbox::succeed()
{
    if (state == STATE_BEGIN || state == STATE_DESCRIPTION ||
        state == STATE_REMINDER)
        set_state(STATE_SUCCESS);
}

void ztaskbox::fail()
{
    if (state == STATE_BEGIN || state == STATE_DESCRIPTION ||
        state == STATE_REMINDER)
        set_state(STATE_FAILURE);
}

void ztaskbox::complete()
{
    if (!flag.enabled) return;
    state = STATE_INVALID;
    flag.enabled = 0;
    zEntEvent(this, this, eEventTaskBox_OnComplete);

    current = (ztaskbox*)zSceneFindObject(asset->next_task);
    if (!current) return;
}

void ztaskbox::set_callback(callback* cb)
{
    this->cb = cb;
}

void ztaskbox::init()
{
    shared.active = NULL;
    static talk_callback tcb;
    ztaskbox::tcb = &tcb;
}

void ztaskbox::load(xBase& data, xDynAsset& asset, size_t asset_size)
{
    ((ztaskbox&)data).load((const asset_type&)asset);
}

bool ztaskbox::exists(state_enum state)
{
    U32 id = asset->stages[state];
    return id && xSTFindAsset(id);
}

void ztaskbox::set_state(state_enum state)
{
    this->state = state;
    current = this;

    switch (state) {
    case STATE_BEGIN:
        if (!exists(state))
            set_state(STATE_DESCRIPTION);
        break;
    case STATE_DESCRIPTION:
        if (!exists(state))
            set_state(STATE_REMINDER);
        break;
    case STATE_REMINDER:
    case STATE_SUCCESS:
    case STATE_FAILURE:
        if (!exists(state))
            set_state(STATE_END);
        break;
    case STATE_END:
        if (!exists(state))
            set_state(STATE_INVALID);
        break;
    default:
        complete();
        break;
    }
}

void ztaskbox::on_talk_start()
{
    flag.running = 1;
    if (cb)
        cb->on_talk_start();
}

void ztaskbox::on_talk_stop(ztalkbox::answer_enum)
{
    flag.running = 0;

    switch (state) {
    case STATE_DESCRIPTION:
        set_state(STATE_REMINDER);
        break;
    case STATE_SUCCESS:
        set_state(STATE_END);
        break;
    case STATE_FAILURE:
        if (asset->retry) set_state(STATE_DESCRIPTION);
        else set_state(STATE_END);
        break;
    case STATE_BEGIN:
    case STATE_REMINDER:
    case STATE_END:
        break;
    default:
        if (asset->loop) set_state(STATE_BEGIN);
        break;
    }

    if (cb) cb->on_talk_stop();
}

const char* ztaskbox::get_text(U32 id)
{
    xGroup* text_group = (xGroup*)zSceneFindObject(id);
    if (text_group) {
        if (text_group->baseType != eBaseTypeGroup) return NULL;
        id = text_group->get_any();
    }

    if (!id) return NULL;
    const char* text = xTextFindString(id);
    if (text == NULL) return NULL;
    else return text;
}

void ztaskbox::cb_dispatch(xBase*, xBase* to, U32 event, const F32*, xBase*, U32)
{
    ztaskbox& e = *(ztaskbox*)to;

    switch (event) {
    case eEventReset:
        e.reset();
        break;
    case eEventStartConversation:
        e.start_talk(NULL);
        break;
    case eEventEndConversation:
        e.stop_talk();
        break;
    case eEventTaskBox_Initiate:
        e.initiate();
        break;
    case eEventTaskBox_SetSuccess:
        e.succeed();
        break;
    case eEventTaskBox_SetFailure:
        e.fail();
        break;
    case eEventTaskBox_OnAccept:
    case eEventTaskBox_OnDecline:
    case eEventTaskBox_OnComplete:
        break;
    }
}
