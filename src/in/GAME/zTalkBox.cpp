#include "xCommon.h"
#include "zTalkBox.h"

#include "containers.h"
#include "xDebugTweak.h"
#include "xDynAsset.h"
#include "xEvent.h"
#include "xFont.h"
#include "xGroup.h"
#include "xIni.h"
#include "xPad.h"
#include "xScene.h"
#include "xSndMgr.h"
#include "xString.h"
#include "xTextAsset.h"
#include "xstransvc.h"
#include "xutil.h"
#include "zBase.h"
#include "zGame.h"
#include "zGlobals.h"
#include "zMain.h"
#include "zMusic.h"
#include "zNPC.h"
#include "zOtherAsset.h"
#include "zPlayer.h"
#include "zScene.h"
#include "zTextBox.h"

struct ztalkbox::asset_type : xDynAsset
{
    enum { VERSION = 11 };

    U32 dialog_box;
    U32 prompt_box;
    U32 quit_box;
    U8 trap : 8;
    U8 pause : 8;
    U8 allow_quit : 8;
    U8 trigger_pads : 8;
    U8 page : 8;
    U8 show : 8;
    U8 hide : 8;
    U8 audio_effect : 8;
    U32 teleport;
    struct
    {
        struct
        {
            bool time : 8;
            bool prompt : 8;
            bool sound : 8;
            bool event : 8;
        } type;
        F32 delay;
        S32 which_event;
    } auto_wait;
    struct
    {
        U32 skip;
        U32 noskip;
        U32 quit;
        U32 noquit;
        U32 yesno;
    } prompt;

    static const char* type_name() { return "game_object:talk_box"; }
};

namespace {

enum trigger_pads_enum
{
    TP_NEVER,
    TP_TRAPPED,
    TP_ACTIVE,
    TP_FORCED_ACTIVE
};

enum state_enum
{
    STATE_INVALID = -1,
    BEGIN_STATE,
    STATE_START,
    STATE_NEXT,
    STATE_WAIT,
    STATE_STOP,
    END_STATE,
    MAX_STATE = END_STATE
};

enum query_enum
{
    Q_SKIP,
    Q_YESNO
};

struct wait_context
{
    struct
    {
        bool time : 1;
        bool prompt : 1;
        bool sound : 1;
        bool event : 1;
        U16 pad : 12;
    } type;
    U8 need;
    F32 delay;
    U32 event_mask;
    query_enum query;

    void reset_type() { *(U16*)&type = 0; }
};

struct trigger_pair
{
    ztalkbox* origin;
    U32 event;
};

struct signal_context
{
    U32 flags;
};

struct sound_context
{
    xSndGroupHandle soundgroup;
    enum
    {
        ACTION_SET,
        ACTION_PUSH,
        ACTION_POP
    } action : 16;
    enum
    {
        TYPE_INVALID,
        TYPE_VOLUME,
        TYPE_TARGET,
        TYPE_ORIGIN
    } type : 16;
    union
    {
        struct
        {
            F32 left;
            F32 right;
        } volume;
        U32 target;
        xVec3 origin;
    };
    U32 speaker;
    U8 anim;
    U8 pad[3];
};

struct teleport_context
{
    bool use_loc;
    bool use_yaw;
    xVec3 loc;
    F32 yaw;
};

struct TriggerPadsContext
{
    U32 triggerPadTalkBoxID;
    U8 triggerPads;
};

class state_type
{
public:
    state_enum type;

    state_type(state_enum type) : type(type) {}
    virtual void start() {}
    virtual void stop() {}
    virtual state_enum update(xScene& s, F32 dt) = 0;
};

struct shared_type
{
    S32 flags;
    U32 permit;
    ztalkbox* active;
    state_type* state;
    state_type* states[MAX_STATE];
    xtextbox::layout lt;
    S32 begin_jot;
    S32 end_jot;
    S32 page_end_jot;
    wait_context wait;
    wait_context auto_wait;
    U32 wait_event_mask;
    sound_queue<4> sounds;
    bool allow_quit;
    bool quitting;
    bool delay_events;
    ztalkbox::callback* cb;
    fixed_queue<trigger_pair, 32> triggered;
    F32 volume;
    zNPC::base* speak_npc;
    U32 speak_player;
};

shared_type shared;

inline U32& pad_pressed()
{
    if ((shared.permit & 0x2) && shared.active && shared.active->flag.visible) {
        return globals.pad0->pressed;
    }

    static U32 zero;
    zero = 0;
    return zero;
}

void speak_stop()
{
    if (shared.speak_npc) {
        zEntEvent(shared.speak_npc, eEventNPCSpeakStop);
        shared.speak_npc = NULL;
    }

    if (shared.speak_player) {
        ZPLAYER->SpeakStop();
        shared.speak_player = 0;
    }
}

void trigger(U32 event)
{
    if (shared.delay_events) {
        shared.triggered.push_back();
        trigger_pair& t = shared.triggered.back();
        t.origin = shared.active;
        t.event = event;
    } else
        zEntEvent(shared.active, shared.active, event);
}

void trigger_pads(U32 pressed)
{
    if (pressed & k_XPAD_UP) {
        trigger(eEventPadPressUp);
    }
    if (pressed & k_XPAD_DOWN) {
        trigger(eEventPadPressDown);
    }
    if (pressed & k_XPAD_LEFT) {
        trigger(eEventPadPressLeft);
    }
    if (pressed & k_XPAD_RIGHT) {
        trigger(eEventPadPressRight);
    }
    if (pressed & k_XPAD_START) {
        trigger(eEventPadPressStart);
    }
    if (pressed & k_XPAD_SELECT) {
        trigger(eEventPadPressSelect);
    }
    if (pressed & k_XPAD_R1) {
        trigger(eEventPadPressR1);
    }
    if (pressed & k_XPAD_R2) {
        trigger(eEventPadPressR2);
    }
    if (pressed & k_XPAD_L1) {
        trigger(eEventPadPressL1);
    }
    if (pressed & k_XPAD_L2) {
        trigger(eEventPadPressL2);
    }
    if (pressed & k_XPAD_A) {
        trigger(eEventPadPressX);
    }
    if (pressed & k_XPAD_B) {
        trigger(eEventPadPressO);
    }
    if (pressed & k_XPAD_C) {
        trigger(eEventPadPressTriangle);
    }
    if (pressed & k_XPAD_D) {
        trigger(eEventPadPressSquare);
    }
}

void flush_triggered()
{
    while (!shared.triggered.empty()) {
        trigger_pair t = shared.triggered.front();
        shared.triggered.pop_front();
        zEntEvent(t.origin, t.origin, t.event);
    }
}

bool read_bool(const substr& s, bool def)
{
    static const substr positive[] = {
        { "yes", 3 },
        { "y", 1 },
        { "1", 1 },
        { "true", 4 },
        { "t", 1 },
        { "on", 2 }
    };
    static const substr negative[] = {
        // BUG: size 3, not 2
        { "no", 3 },
        { "n", 1 },
        { "0", 1 },
        { "false", 5 },
        { "f", 1 },
        { "off", 3 }
    };

    if (def) {
        for (size_t i = 0; i < ARRAY_LENGTH(negative); i++)
            if (icompare(s, negative[i]) == 0) return false;
        return true;
    }

    for (size_t i = 0; i < ARRAY_LENGTH(positive); i++)
        if (icompare(s, positive[i]) == 0) return true;
    return false;
}

void reset_auto_wait()
{
    const ztalkbox::asset_type& a = *shared.active->asset;
    shared.auto_wait.type.time = a.auto_wait.type.time;
    shared.auto_wait.type.prompt = a.auto_wait.type.prompt;
    shared.auto_wait.type.sound = a.auto_wait.type.sound;
    shared.auto_wait.type.event = a.auto_wait.type.event;
    shared.auto_wait.delay = a.auto_wait.delay;
    shared.auto_wait.need = 0;
    if (a.auto_wait.which_event <= 0 || a.auto_wait.which_event >= 32)
        shared.auto_wait.event_mask = 0xffffffff;
    else shared.auto_wait.event_mask = 1 << a.auto_wait.which_event;
    shared.auto_wait.query = Q_SKIP;
}

void load_wait_context(wait_context& c, const xtextbox::tag_entry_list& el)
{
    c.reset_type();
    c.delay = 0.0f;

    const xtextbox::tag_entry* e = xtextbox::find_entry(el, substr::create("wait", 4));
    if (e && xtextbox::read_list(*e, &c.delay, 1) == 1) {
        c.type.time = true;
    }

    const xtextbox::tag_entry* prompt = xtextbox::find_entry(el, substr::create("prompt", 6));
    if (prompt) {
        c.type.prompt = true;
        if (prompt->op == '=' && prompt->args_size == 1 &&
            icompare(*prompt->args, substr::create("yesno", 5)) == 0)
            c.query = Q_YESNO;
        else c.query = Q_SKIP;
    }

    c.type.sound = xtextbox::find_entry(el, substr::create("sound", 5)) != NULL;

    e = xtextbox::find_entry(el, substr::create("event", 5));
    if (e) {
        c.type.event = true;
        static S32 v[32];
        size_t r = xtextbox::read_list(*e, v, 32);
        if (!r) c.event_mask = 0xffffffff;
        else if (e->op == '=') {
            for (size_t i = 0; i < r; i++) {
                if ((U32)v[i] < 32)
                    c.event_mask |= 1 << v[i];
            }
            if (c.event_mask & 0x1) c.event_mask = 0xffffffff;
        }
    }
}

void parse_tag_auto_wait(xtextbox::jot& j, const xtextbox&, const xtextbox& ctb, const xtextbox::split_tag& ti)
{
    if (!shared.active) return;
    if (&shared.active->dialog_box->tb != &ctb) return;

    wait_context& c = *(wait_context*)j.context;
    j.context_size = sizeof(wait_context);

    xtextbox::tag_entry_list el = xtextbox::read_tag(ti.tag);

    const xtextbox::tag_entry& e = el.entries[0];
    if (e.op == '=' && e.args_size && !read_bool(*e.args, true)) {
        c.reset_type();
        c.delay = 0.0f;
    } else {
        el.size--; el.entries++;
        load_wait_context(c, el);
    }

    shared.auto_wait = c;
}

void reset_tag_auto_wait(xtextbox::jot& j, const xtextbox&, const xtextbox& ctb, const xtextbox::split_tag&)
{
    if (!shared.active) return;
    if (&shared.active->dialog_box->tb != &ctb) return;

    wait_context& c = *(wait_context*)j.context;
    j.context_size = sizeof(wait_context);
    reset_auto_wait();
    c = shared.auto_wait;
}

bool trigger_auto_wait(const xtextbox::jot& j)
{
    shared.auto_wait = *(const wait_context*)j.context;
    return true;
}

void parse_tag_signal(xtextbox::jot& j, const xtextbox&, const xtextbox& ctb, const xtextbox::split_tag& ti)
{
    if (!shared.active) return;
    if (&shared.active->dialog_box->tb != &ctb)
        return;

    signal_context& c = *(signal_context*)&j.context;
    c.flags = 0;

    const xtextbox::tag_entry* e;
    xtextbox::tag_entry_list el = xtextbox::read_tag(ti.tag);

    e = &el.entries[0];
    if (e->op != ':')
        return;

    S32 v[20];
    size_t r = xtextbox::read_list(*e, v, 20);
    if (!r) c.flags = 0x7fffffff;
    else {
        for (size_t i = 0; i < r; i++) {
            if ((U32)v[i] < 20)
                c.flags |= 1 << v[i];
        }
    }

    el.entries++; el.size--;

    e = xtextbox::find_entry(el, substr::create("need", 4));
    if (e && !(e->op == '=' && e->args_size && read_bool(*e->args, true)))
        c.flags |= 0x80000000;
}

bool trigger_signal(const xtextbox::jot& j)
{
    static const U32 signals[] = {
        eEventTalkBox_OnSignal0,
        eEventTalkBox_OnSignal1,
        eEventTalkBox_OnSignal2,
        eEventTalkBox_OnSignal3,
        eEventTalkBox_OnSignal4,
        eEventTalkBox_OnSignal5,
        eEventTalkBox_OnSignal6,
        eEventTalkBox_OnSignal7,
        eEventTalkBox_OnSignal8,
        eEventTalkBox_OnSignal9,
        eEventTalkBox_OnSignal10,
        eEventTalkBox_OnSignal11,
        eEventTalkBox_OnSignal12,
        eEventTalkBox_OnSignal13,
        eEventTalkBox_OnSignal14,
        eEventTalkBox_OnSignal15,
        eEventTalkBox_OnSignal16,
        eEventTalkBox_OnSignal17,
        eEventTalkBox_OnSignal18,
        eEventTalkBox_OnSignal19
    };

    const signal_context& c = *(const signal_context*)&j.context;
    if (shared.quitting && !(c.flags & 0x80000000)) return true;

    for (size_t i = 0; i < ARRAY_LENGTH(signals); i++) {
        if (c.flags & (1 << i)) trigger(signals[i]);
    }

    if (shared.cb) shared.cb->on_signal(c.flags & 0x7fffffff);

    return true;
}

S32 load_sound_type(sound_context& c, const xtextbox::tag_entry_list& el)
{
    const xtextbox::tag_entry* e = xtextbox::find_entry(el, substr::create("volume", 6));
    if (e) {
        size_t r = xtextbox::read_list(*e, &c.volume.left, 2);
        if (r == 1) c.volume.right = c.volume.left;
        if (r) return c.type = sound_context::TYPE_VOLUME;
    }

    c.volume.right = c.volume.left = 1.0f;
    return c.type = sound_context::TYPE_VOLUME;
}

void parse_tag_sound(xtextbox::jot& j, const xtextbox&, const xtextbox& ctb, const xtextbox::split_tag& ti)
{
    if (!shared.active) return;
    if (&shared.active->dialog_box->tb != &ctb) return;

    sound_context& c = *(sound_context*)j.context;
    j.context_size = sizeof(sound_context);

    const xtextbox::tag_entry* e;
    xtextbox::tag_entry_list el = xtextbox::read_tag(ti.tag);

    c.action = sound_context::ACTION_SET;
    e = xtextbox::find_entry(el, substr::create("action", 6));
    if (e && e->args_size) {
        const substr& action = *e->args;
        if (icompare(action, substr::create("add", 3)) == 0)
            c.action = sound_context::ACTION_PUSH;
        else if (icompare(action, substr::create("remove", 6)) == 0)
            c.action = sound_context::ACTION_POP;
    }

    e = el.entries;
    if (c.action != sound_context::ACTION_POP && e->op == ':' && e->args_size)
        c.soundgroup = xSndMgrGetSoundGroup(xStrHash(e->args->text, e->args->size));
    else c.soundgroup = (xSndGroupHandle)-1;

    if (c.soundgroup != (xSndGroupHandle)-1 && c.action != sound_context::ACTION_POP) {
        load_sound_type(c, el);
    }

    c.speaker = 2;
    e = xtextbox::find_entry(el, substr::create("speaker", 7));
    if (e && e->args_size) {
        const substr& action = *e->args;
        if (icompare(action, substr::create("pc", 2)) == 0)
            c.speaker = 1;
        else if (icompare(action, substr::create("none", 4)) == 0)
            c.speaker = 0;
        else if (action.size)
            c.speaker = xStrHash(action.text, action.size);
    }

    c.anim = 0;
    e = xtextbox::find_entry(el, substr::create("anim", 4));
    if (e && e->args_size) {
        S32 anim = 0;
        xtextbox::read_list(*e, &anim, 1);
        c.anim = anim;
    }
}

void reset_tag_sound(xtextbox::jot& j, const xtextbox&, const xtextbox& ctb, const xtextbox::split_tag&)
{
    if (!shared.active) return;
    if (&shared.active->dialog_box->tb != &ctb) return;

    sound_context& c = *(sound_context*)j.context;
    j.context_size = sizeof(sound_context);
    c.soundgroup = (xSndGroupHandle)-1;
    c.action = sound_context::ACTION_SET;
}

bool trigger_sound(const xtextbox::jot& j)
{
    if (shared.quitting) {
        shared.sounds.clear();
        speak_stop();
        return true;
    }

    const sound_context& c = *(const sound_context*)j.context;

    switch (c.action) {
    case sound_context::ACTION_POP:
        if (shared.sounds.size() > 0) shared.sounds.pop();
        break;
    case sound_context::ACTION_SET:
        shared.sounds.clear();
        speak_stop();
    case sound_context::ACTION_PUSH:
    default:
        if (c.soundgroup == (xSndGroupHandle)-1) return true;

        F32 fVolume = shared.volume * MAX(c.volume.left, c.volume.right);
        shared.sounds.play(c.soundgroup, 0, NULL, NULL, NULL, &fVolume, NULL);

        ztalkbox& talk = *shared.active;
        zNPC::base* npc = NULL;
        xEnt* player = NULL;

        switch (c.speaker) {
        case 0:
            break;
        case 1:
            player = ZPLAYER;
            break;
        case 2:
            npc = talk.npc;
            break;
        default:
            xBase* obj = zSceneFindObject(c.speaker);
            if (obj) {
                if (obj->baseType == eBaseTypeNPC) npc = (zNPC::base*)obj;
                else if (obj->baseType == eBaseTypePlayer) player = ZPLAYER;
            }
            break;
        }

        if (npc) {
            F32 params[4] = { c.anim - 1.0f };
            zEntEvent(NULL, npc, eEventNPCSpeakStart, params, NULL, c.soundgroup);
            shared.speak_npc = npc;
        } else if (player) {
            ZPLAYER->SpeakStart(c.soundgroup, c.anim - 1);
            shared.speak_player = 1;
        }
        break;
    }

    return true;
}

void parse_tag_pause(xtextbox::jot&, const xtextbox&, const xtextbox&, const xtextbox::split_tag&)
{
}

void reset_tag_pause(xtextbox::jot&, const xtextbox&, const xtextbox&, const xtextbox::split_tag&)
{
}

bool trigger_pause(const xtextbox::jot&)
{
    return true;
}

void parse_tag_allow_quit(xtextbox::jot& j, const xtextbox&, const xtextbox&, const xtextbox::split_tag& ti)
{
    bool& c = *(bool*)&j.context;
    c = ti.action.size != 1 || ti.action.text[0] != '=' || read_bool(ti.value, true);
}

void reset_tag_allow_quit(xtextbox::jot& j, const xtextbox&, const xtextbox& ctb, const xtextbox::split_tag&)
{
    if (!shared.active) return;
    if (&shared.active->dialog_box->tb != &ctb) return;

    bool& c = *(bool*)&j.context;
    c = shared.active->asset->allow_quit != 0;
}

bool trigger_allow_quit(const xtextbox::jot& j)
{
    shared.allow_quit = j.context != 0;
    return true;
}

void parse_tag_teleport(xtextbox::jot& j, const xtextbox&, const xtextbox&, const xtextbox::split_tag& ti)
{
    if (!shared.active) return;

    teleport_context& c = *(teleport_context*)j.context;
    U32 id = shared.active->asset->teleport;
    bool value_used = (ti.action.size == 1 && ti.action.text[0] == ':') && ti.value.size;
    if (value_used) id = xStrHash(ti.value.text, ti.value.size);

    if (!id) return;

    c.use_loc = c.use_yaw = false;

    xDynAsset* a = (xDynAsset*)xSTFindAsset(id);
    if (!a) {
        return;
    }

    if (a->type == xStrHash(location_asset::type_name())) {
        location_asset& ta = *(location_asset*)a;
        c.use_loc = true;
        c.loc = ta.loc;
    }
    else if (a->type == xStrHash(pointer_asset::type_name())) {
        pointer_asset& ta = *(pointer_asset*)a;
        c.use_loc = c.use_yaw = true;
        c.loc = ta.loc;
        c.yaw = DEG2RAD(ta.yaw);
    }

    j.context_size = sizeof(teleport_context);
}

void move_player(const xVec3& loc)
{
    xVec3& oloc1 = *(xVec3*)&ZPLAYER->model->Mat->pos;
    xVec3& oloc2 = ZPLAYER->frame->mat.pos;
    oloc1 = oloc2 = loc;
}

void turn_player(F32 yaw)
{
    xMat4x3& mat = *(xMat4x3*)ZPLAYER->model->Mat;
    xVec3 ypr;
    xMat3x3GetEuler(&mat, &ypr);
    ypr.x = yaw;
    xMat3x3Euler(&mat, &ypr);
}

bool trigger_teleport(const xtextbox::jot& j)
{
    if (j.context_size != sizeof(teleport_context)) return true;

    const teleport_context& c = *(const teleport_context*)j.context;
    if (c.use_loc) move_player(c.loc);
    if (c.use_yaw) turn_player(c.yaw);
    return true;
}

void parse_tag_trap(xtextbox::jot& j, const xtextbox&, const xtextbox&, const xtextbox::split_tag& ti)
{
    bool& c = *(bool*)&j.context;
    c = ti.action.size != 1 || ti.action.text[0] != '=' || read_bool(ti.value, true);
}

void reset_tag_trap(xtextbox::jot& j, const xtextbox&, const xtextbox& ctb, const xtextbox::split_tag&)
{
    if (!shared.active) return;
    if (&shared.active->dialog_box->tb != &ctb) return;

    bool& c = *(bool*)&j.context;
    c = shared.active->asset->trap != 0;
}

bool trigger_trap(const xtextbox::jot& j)
{
    if (j.context) {
        zPlayerControlOff(CONTROL_OWNER_TALK_BOX);
    } else {
        zPlayerControlOn(CONTROL_OWNER_TALK_BOX);
    }
    return true;
}

void parse_tag_wait(xtextbox::jot& j, const xtextbox&, const xtextbox& ctb, const xtextbox::split_tag& ti)
{
    if (!shared.active) return;
    if (&shared.active->dialog_box->tb != &ctb) return;

    wait_context& c = *(wait_context*)j.context;
    j.context_size = sizeof(wait_context);

    xtextbox::tag_entry_list el = xtextbox::read_tag(ti.tag);

    if (el.size == 1 && el.entries[0].args_size == 0) c = shared.auto_wait;
    else load_wait_context(c, el);
}

bool trigger_wait(const xtextbox::jot& j)
{
    const wait_context& c = *(const wait_context*)j.context;
    if (shared.quitting && shared.allow_quit && !c.need) return true;

    shared.wait = c;
    return false;
}

bool triggerTagShow(const xtextbox::jot& j)
{
    U32* id = (U32*)j.context;
    ztalkbox* talkBoxToShow = (ztalkbox*)zSceneFindObject(*id);
    if (talkBoxToShow) {
        talkBoxToShow->show();
    }
    return true;
}

void parseTagShow(xtextbox::jot& j, const xtextbox&, const xtextbox&, const xtextbox::split_tag& splitTag)
{
    if (!shared.active) {
        return;
    }

    if (splitTag.action.size != 1 || splitTag.action.text[0] != ':' || splitTag.value.size == 0) {
        return;
    }

    U32* id = (U32*)j.context;
    *id = xStrHash(splitTag.value.text, splitTag.value.size);
    j.context_size = sizeof(U32);
}

bool triggerTagTriggerPads(const xtextbox::jot& j)
{
    TriggerPadsContext* context = (TriggerPadsContext*)j.context;
    ztalkbox* talkBoxTriggerPads = (ztalkbox*)zSceneFindObject(context->triggerPadTalkBoxID);
    if (talkBoxTriggerPads) {
        talkBoxTriggerPads->triggerPads = TP_FORCED_ACTIVE;
    }
    return true;
}

bool triggerTagResetHide(const xtextbox::jot& j)
{
    U32* id = (U32*)j.context;
    ztalkbox* talkBoxToResetHide = (ztalkbox*)zSceneFindObject(*id);
    if (talkBoxToResetHide) {
        talkBoxToResetHide->flag.visible = false;
        talkBoxToResetHide->prompt_box->deactivate();
        talkBoxToResetHide->quit_box->deactivate();
    }
    return true;
}

void parseTagTriggerPads(xtextbox::jot& j, const xtextbox&, const xtextbox&, const xtextbox::split_tag& splitTag)
{
    if (!shared.active) {
        return;
    }

    if (splitTag.action.size != 1 || splitTag.action.text[0] != ':' || splitTag.value.size == 0) {
        return;
    }

    char* c;
    bool forceActiveTag = false;
    for (c = (char*)splitTag.value.text; c < splitTag.value.text + splitTag.value.size; c++) {
        if (*c == '.') {
            const char* forceActiveKeyword = "ForceActive";
            U32 lengthToCompare = MIN(splitTag.value.size, strlen(forceActiveKeyword));
            forceActiveTag = imemcmp(c + 1, forceActiveKeyword, lengthToCompare) == 0;
            break;
        }
    }

    if (forceActiveTag) {
        TriggerPadsContext* context = (TriggerPadsContext*)j.context;
        j.context_size = sizeof(TriggerPadsContext);
        U32 talkBoxTriggerPadsIDSize = c - splitTag.value.text;
        U32 talkBoxTriggerPadsID = xStrHash(splitTag.value.text, talkBoxTriggerPadsIDSize);
        context->triggerPadTalkBoxID = talkBoxTriggerPadsID;
        context->triggerPads = forceActiveTag;
    }
}

void parseTagResetHide(xtextbox::jot& j, const xtextbox&, const xtextbox&, const xtextbox::split_tag& splitTag)
{
    if (!shared.active) {
        return;
    }

    if (splitTag.action.size != 1 || splitTag.action.text[0] != ':' || splitTag.value.size == 0) {
        return;
    }

    U32* id = (U32*)j.context;
    *id = xStrHash(splitTag.value.text, splitTag.value.size);
    j.context_size = sizeof(U32);
}

xtextbox::tag_type new_tags[] = {
    { { "allow_quit", 10 }, parse_tag_allow_quit, reset_tag_allow_quit, (void*)trigger_allow_quit },
    { { "aq", 2 }, parse_tag_allow_quit, reset_tag_allow_quit, (void*)trigger_allow_quit },
    { { "auto_wait", 9 }, parse_tag_auto_wait, reset_tag_auto_wait, (void*)trigger_auto_wait },
    { { "pause", 5 }, parse_tag_pause, reset_tag_pause, (void*)trigger_pause },
    { { "resethide", 9 }, parseTagResetHide, NULL, (void*)triggerTagResetHide },
    { { "show", 4 }, parseTagShow, NULL, (void*)triggerTagShow },
    { { "signal", 6 }, parse_tag_signal, NULL, (void*)trigger_signal },
    { { "sound", 5 }, parse_tag_sound, reset_tag_sound, (void*)trigger_sound },
    { { "teleport", 8 }, parse_tag_teleport, NULL, (void*)trigger_teleport },
    { { "trap", 4 }, parse_tag_trap, reset_tag_trap, (void*)trigger_trap },
    { { "triggerpads", 11 }, parseTagTriggerPads, NULL, (void*)triggerTagTriggerPads },
    { { "wait", 4 }, parse_tag_wait, NULL, (void*)trigger_wait }
};

size_t new_tags_size = ARRAY_LENGTH(new_tags);

#if IN_JUL19
F32 music_fade = 0.3f;
#else
F32 music_fade = gDialogueMusicLevel;
#endif
F32 music_fade_delay = 0.5f;

void start_audio_effect(ztalkbox& e)
{
    static bool registered = false;
    if (!registered) {
        registered = true;
        xTWEAK("Temp|Talk Music Fade", &music_fade, 0.0f, 1.0f, NULL, NULL, 0);
        xTWEAK("Temp|Talk Music Fade Delay", &music_fade_delay, 0.0f, 10.0f, NULL, NULL, 0);
    }

    switch (e.asset->audio_effect) {
    case 0: break;
    case 1:
        zMusicSetVolume(music_fade, music_fade_delay);
        break;
    }
}

void stop_audio_effect()
{
    if (shared.active) {
        switch (shared.active->asset->audio_effect) {
        case 0: break;
        case 1:
            zMusicSetVolume(1.0f, music_fade_delay);
            break;
        }
    }
}

void deactivate()
{
    stop_audio_effect();
    if (!shared.active) return;

    ztalkbox& e = *shared.active;
    if (e.prompt_box) e.prompt_box->deactivate();
    shared.active = NULL;
}

void activate(ztalkbox& e)
{
    deactivate();
    shared.active = &e;
    if (e.dialog_box->flag.active)
        e.dialog_box->deactivate();
    if (e.prompt_box && e.flag.visible)
        e.prompt_box->activate();
    start_audio_effect(e);
}

inline bool is_wait_jot(const xtextbox::jot& j)
{
    return j.tag && j.tag->parse_tag == parse_tag_wait;
}

// UNUSED: needed to match (speculative code)
inline bool is_wait_jot(S32 index)
{
    return is_wait_jot(shared.lt.jots()[index]);
}

// UNUSED: needed to match (speculative code)
void update_page()
{
    const xtextbox& tb = shared.active->dialog_box->tb;
    S32 size;
    S32 jots_size = shared.lt.jots_size();
    shared.begin_jot = shared.end_jot;
    tb.yextent(tb.bounds.h, size, shared.lt, shared.begin_jot, -1);
    if (size == 0 && jots_size > shared.begin_jot) {
        size = 1;
    }

    shared.page_end_jot = shared.begin_jot + size;
    if (!is_wait_jot(shared.page_end_jot - 1)) {
        shared.wait = shared.auto_wait;
    }
}

void update_prompts()
{
    ztalkbox& active = *shared.active;

    if (active.prompt_box) {
        const char* message;
        if (shared.wait.type.prompt) {
            char* queries[2] = {
                (char*)active.prompt.skip,
                (char*)active.prompt.yesno
            };
            message = queries[shared.wait.query];
        } else
            message = active.prompt.noskip;

        if (message) {
            active.prompt_box->set_text(message);
            if (active.flag.visible)
                active.prompt_box->activate();
        } else {
            active.prompt_box->deactivate();
        }
    }

    if (active.quit_box) {
        if (shared.allow_quit && active.prompt.quit) {
            active.quit_box->set_text(active.prompt.quit);
            if (active.flag.visible)
                active.quit_box->activate();
        }
        else if (!shared.allow_quit && active.prompt.noquit) {
            active.quit_box->set_text(active.prompt.noquit);
            if (active.flag.visible)
                active.quit_box->activate();
        } else
            active.quit_box->deactivate();
    }
}

void hide_prompts()
{
    ztalkbox& active = *shared.active;
    if (active.prompt_box) active.prompt_box->deactivate();
    if (active.quit_box) active.quit_box->deactivate();
}

typedef bool(*trigger_callback)(const xtextbox::jot&);

inline bool trigger_jot(const xtextbox::jot& j)
{
    if (!j.tag) return true;

    trigger_callback trigger = (trigger_callback)j.tag->context;
    if (trigger) return trigger(j);
    return true;
}

inline bool trigger_jot(S32 index)
{
    return trigger_jot(shared.lt.jots()[index]);
}

class start_state_type : public state_type
{
public:
    start_state_type() : state_type(STATE_START) {}

    virtual void start()
    {
        shared.begin_jot = shared.end_jot = shared.page_end_jot = 0;
        shared.wait.reset_type();
        shared.wait.type.time = true;
        shared.wait.delay = 0.0f;
    }

    virtual void stop() {}

    virtual state_enum update(xScene&, F32)
    {
        return STATE_NEXT;
    }
};

class next_state_type : public state_type
{
public:
    next_state_type() : state_type(STATE_NEXT) {}

    virtual void start()
    {
        if (shared.end_jot == shared.page_end_jot) {
            const xtextbox& tb = shared.active->dialog_box->tb;
            S32 size, jots_size = shared.lt.jots_size();

            shared.begin_jot = shared.end_jot;
            tb.yextent(tb.bounds.h, size, shared.lt, shared.begin_jot, -1);
            if (size == 0 && jots_size > shared.begin_jot) size = 1;

            shared.page_end_jot = shared.begin_jot + size;
        }

        while (shared.end_jot < shared.page_end_jot)
            if (!trigger_jot(shared.end_jot++)) break;

        if (shared.end_jot == shared.page_end_jot) {
            const xtextbox::jot* prev = shared.lt.jots() + shared.end_jot - 1;
            if (prev->flag.page_break && shared.end_jot - 1 > shared.begin_jot) {
                prev--;
            }
            if (!is_wait_jot(*prev)) shared.wait = shared.auto_wait;
        }
    }

    virtual void stop() {}

    virtual state_enum update(xScene&, F32)
    {
        if (shared.begin_jot == shared.page_end_jot) return STATE_STOP;
        return STATE_WAIT;
    }

    S32 prev_wait_jot;
};

class wait_state_type : public state_type
{
public:
    wait_state_type() : state_type(STATE_WAIT) {}

    virtual void start()
    {
        answer_yes = false;
        update_prompts();
    }

    virtual void stop()
    {
        if (shared.wait.type.prompt && shared.wait.query == Q_YESNO) {
            trigger(answer_yes ? eEventTalkBox_OnYes : eEventTalkBox_OnNo);
        }
        shared.wait.reset_type();
        shared.wait.type.time = true;
        shared.wait.delay = 0.0f;
        shared.wait.need = 0;
    }

    virtual state_enum update(xScene&, F32 dt)
    {
        U32& pressed = pad_pressed();

        if (shared.quitting) {
            if (shared.allow_quit && !shared.wait.need) return STATE_NEXT;
            shared.quitting = false;
        }

        if (shared.wait.type.time) {
            shared.wait.delay -= dt;
            if (shared.wait.delay <= 0.0f) return STATE_NEXT;
        }

        if (shared.wait.type.prompt) {
            switch (shared.wait.query) {
            case Q_YESNO:
                if (pressed & k_XPAD_A) {
                    pressed &= ~k_XPAD_A;
                    answer_yes = true;
                    return STATE_NEXT;
                }
                if (pressed & k_XPAD_C) {
                    pressed &= ~k_XPAD_C;
                    return STATE_NEXT;
                }
                break;
            case Q_SKIP:
            default:
                if (pressed & k_XPAD_A) {
                    pressed &= ~k_XPAD_A;
                    return STATE_NEXT;
                }
            }
        }

        if (shared.allow_quit && (pressed & k_XPAD_D)) {
            shared.quitting = true;
            pressed &= ~k_XPAD_D;
            return STATE_NEXT;
        }

        if (shared.wait.type.sound && !shared.sounds.playing(-1, true)) {
            return STATE_NEXT;
        }

        if (shared.wait.type.event && (shared.wait_event_mask & shared.wait.event_mask)) {
            shared.wait_event_mask &= ~shared.wait.event_mask;
            return STATE_NEXT;
        }

        return STATE_WAIT;
    }

    bool answer_yes;
};

class stop_state_type : public state_type
{
public:
    stop_state_type() : state_type(STATE_STOP) {}

    virtual void start() {}
    virtual void stop() {}

    virtual state_enum update(xScene&, F32)
    {
        return STATE_INVALID;
    }
};

inline void stop()
{
    if (!shared.state) return;

    shared.state->stop();
    hide_prompts();
    shared.active->MasterTellSlaves(0);
    zPlayerControlOn(CONTROL_OWNER_TALK_BOX);
    trigger(eEventTalkBox_OnStop);
    if (shared.cb) shared.cb->on_stop();
    shared.state = NULL;
    deactivate();
    shared.sounds.clear();
    speak_stop();
}

void stop_wait(ztalkbox& e, const F32* args, size_t args_size)
{
    if (shared.active != &e) return;

    U32 mask = 0;
    for (size_t i = 0; i < args_size; i++) {
        U32 v = (U32)args[i];
        if (v && v < 32)
            mask |= 1 << v;
    }

    if (!mask) mask = 0xffffffff;
    e.stop_wait(mask);
}

void cb_dispatch(xBase*, xBase* to, U32 event, const F32* argf, xBase*, U32)
{
    ztalkbox& e = *(ztalkbox*)to;

    shared.delay_events = true;

    switch (event) {
    case eEventReset:
    case eEventSceneEnd:
        e.reset();
        break;
    case eEventInvisible:
    case eEventFastInvisible:
        e.hide();
        break;
    case eEventVisible:
    case eEventFastVisible:
        e.show();
        break;
    case eEventStartConversation:
        e.start_talk(argf == NULL ? 0 : *(U32*)argf, NULL, NULL);
        flush_triggered();
        break;
    case eEventEndConversation:
        e.stop_talk();
        flush_triggered();
        break;
    case eEventTalkBox_StopWait:
        if (!argf) stop_wait(e, NULL, 0);
        else stop_wait(e, argf, 4);
        flush_triggered();
        break;
    case eEventSetText:
        if (argf) e.set_text(*(U32*)argf);
        break;
    case eEventAddText:
        if (argf) e.add_text(*(U32*)argf);
        break;
    case eEventClearText:
        e.clear_text();
        break;
    case eEventPadPressRight:
    case eEventPadPressLeft:
    case eEventOpenTBox:
    case eEventCloseTBox:
    case eEventTalkBox_OnSignal18:
    case eEventTalkBox_OnSignal19:
    case eEventTalkBox_OnStart:
    case eEventTalkBox_OnYes:
    case eEventTalkBox_OnNo:
        break;
    }

    shared.delay_events = false;
}

const char* load_text(U32 id)
{
    if (!id) return NULL;

    const char* text = xTextFindString(id);
    if (text == NULL) return NULL;

    return text;
}

} // namespace

void ztalkbox::load(const asset_type& a)
{
    xBaseInit(this, &a);
    baseType = eBaseTypeTalkBox;
    asset = &a;
    eventFunc = cb_dispatch;
    if (linkCount) link = (xLinkAsset*)(&a + 1);

    dialog_box = (ztextbox*)zSceneFindObject(a.dialog_box);

    if (!a.prompt_box) prompt_box = NULL;
    else {
        prompt_box = (ztextbox*)zSceneFindObject(a.prompt_box);
    }

    if (!a.quit_box) quit_box = NULL;
    else {
        quit_box = (ztextbox*)zSceneFindObject(a.quit_box);
    }

    prompt.skip = load_text(a.prompt.skip);
    prompt.noskip = load_text(a.prompt.noskip);
    prompt.quit = load_text(a.prompt.quit);
    prompt.noquit = load_text(a.prompt.noquit);
    prompt.yesno = load_text(a.prompt.yesno);
    reset();
}

void ztalkbox::reset()
{
    if (asset->hide != 4) {
        flag.visible = true;
        if (shared.active == this)
            deactivate();
    } else {
        flag.visible = false;
        if (shared.active == this)
            deactivate();
    }
    triggerPads = asset->trigger_pads;
}

void ztalkbox::set_text(const char* s)
{
    ztextbox& d = *dialog_box;
    if (s) d.set_text(s);
    else d.clear_text();
    d.refresh();

    if (shared.active == this) {
        if (shared.state) { shared.state->stop(); shared.state = NULL; }
        shared.lt.refresh(d.tb, false);
        shared.state = shared.states[STATE_START];
        shared.state->start();
    }
}

void ztalkbox::set_text(U32 id)
{
    if (!id) return;

    const char* text = xTextFindString(id);
    if (!text) clear_text();
    else set_text(text);
}

void ztalkbox::add_text(const char* s)
{
    dialog_box->add_text(s);
    if (shared.active == this) shared.lt.refresh_end(dialog_box->tb);
}

void ztalkbox::add_text(U32 id)
{
    if (!id) return;

    const char* text = xTextFindString(id);
    if (text)
        add_text(text);
}

void ztalkbox::clear_text()
{
    set_text((const char*)NULL);
}

void ztalkbox::start_talk(const char* s, callback* cb, zNPC::base* npc)
{
    this->npc = npc;

    stop_talk();
#if IN_JUL19
    xSndMgrStopSounds(2);
#else
    xSndMgrStopSounds(2, false);
#endif
    activate(*this);

    shared.cb = cb;
    shared.wait_event_mask = 0;
    reset_auto_wait();
    shared.allow_quit = asset->allow_quit != 0;
    shared.quitting = false;

    if (asset->trap) {
        zPlayerControlOff(CONTROL_OWNER_TALK_BOX);
    } else {
        zPlayerControlOn(CONTROL_OWNER_TALK_BOX);
    }

    MasterTellSlaves(1);
    update_prompts();

    ztextbox& d = *dialog_box;
    if (d.flag.active) d.deactivate();
    if (s) d.set_text(s);
    d.refresh();
    shared.lt.refresh(d.tb, false);

    shared.state = shared.states[STATE_START];
    trigger(eEventTalkBox_OnStart);
    if (cb) cb->on_start();
    shared.state->start();
}

void ztalkbox::start_talk(U32 text_id, callback* cb, zNPC::base* npc)
{
    if (!text_id) {
        start_talk((const char*)NULL, cb, npc);
    } else {
        const char* text = xTextFindString(text_id);
        if (text)
            start_talk(text, cb, npc);
    }
}

void ztalkbox::stop_talk()
{
    if (shared.active == this)
        stop();
}

void ztalkbox::stop_wait(U32 mask)
{
    if (shared.active != this) return;
    shared.wait_event_mask |= mask;
}

void ztalkbox::show()
{
    flag.visible = true;
    if (shared.active == this) {
        if (prompt_box)
            prompt_box->activate();
        if (shared.allow_quit && prompt.quit && quit_box)
            quit_box->activate();
    }
}

void ztalkbox::hide()
{
    flag.visible = false;
    if (prompt_box) prompt_box->deactivate();
    if (quit_box) quit_box->deactivate();
}

void ztalkbox::MasterTellSlaves(S32 isBeginning)
{
    for (S32 i = 0; i < linkCount; i++) {
        const xLinkAsset* link = &this->link[i];

        if (link->dstEvent != eEventConnectToChild) continue;

        xBase* mychild = zSceneFindObject(link->dstAssetID);
        if (mychild) {
            MasterLoveSlave(mychild, isBeginning);
        }
    }
}

void ztalkbox::MasterLoveSlave(const xBase* slave, S32 starting)
{
    switch (slave->baseType) {
    case eBaseTypeGroup:
    {
        xGroup* grp = (xGroup*)slave;
        U32 cnt = xGroupGetCount(grp);
        for (U32 i = 0; i < cnt; i++) {
            xBase* grpitem = xGroupGetItemPtr(grp, i);
            if (grpitem)
                MasterLoveSlave(grpitem, starting);
        }
        break;
    }
    case eBaseTypeNPC:
        break;
    }
}

void ztalkbox::load_settings(xIniFile& ini)
{
    shared.volume = xIniGetFloat(&ini, "talk_box.volume", 1.0f); xTWEAK("Talk Box|\001Globals|volume", &shared.volume, 0.0f, 10.0f, NULL, NULL, 0);
}

void ztalkbox::init()
{
    xtextbox::register_tags(new_tags, new_tags_size);
    static start_state_type start_state;
    shared.states[STATE_START] = &start_state;
    static next_state_type next_state;
    shared.states[STATE_NEXT] = &next_state;
    static wait_state_type wait_state;
    shared.states[STATE_WAIT] = &wait_state;
    static stop_state_type stop_state;
    shared.states[STATE_STOP] = &stop_state;
    reset_all();
}

void ztalkbox::load(xBase& data, xDynAsset& asset, size_t asset_size)
{
    ((ztalkbox&)data).load((asset_type&)asset);
}

void ztalkbox::update_all(xScene& s, F32 dt)
{
    if (zGameIsPaused()) return;

    while (shared.state) {
        shared.delay_events = true;
        state_enum newtype = shared.state->update(s, dt);
        if (newtype == shared.state->type) break;

        shared.state->stop();
        if (newtype == STATE_INVALID) { stop(); break; }

        shared.state = shared.states[newtype];
        shared.state->start();
        shared.delay_events = false;
        flush_triggered();
    }

    if (shared.state && shared.active) {
        ztalkbox& talk = *shared.active;
        trigger_pads_enum tp = (trigger_pads_enum)talk.triggerPads;
        if ((tp == TP_ACTIVE && !globals.player.ControlOff) ||
            (tp == TP_TRAPPED && globals.player.ControlOff) ||
            tp == TP_FORCED_ACTIVE) {
            trigger_pads(pad_pressed());
        }
    }

    shared.delay_events = false;
    flush_triggered();
}

void ztalkbox::render_all()
{
    if (!(shared.permit & 0x1)) return;
    if (!shared.state) return;

    if (shared.active->flag.visible) {
        ztextbox& d = *shared.active->dialog_box;
        if (d.flag.active) d.deactivate();
        if (d.flag.show_backdrop) d.render_backdrop();
        d.tb.render(shared.lt, shared.begin_jot, shared.end_jot);
    }
}

void ztalkbox::reset_all()
{
    shared.flags = 0;
    shared.permit = 0xffffffff;
    shared.active = NULL;
    shared.state = NULL;
    shared.cb = NULL;
    shared.delay_events = false;
    shared.triggered.reset();
    shared.lt.clear();
    shared.speak_npc = NULL;
    shared.speak_player = 0;
}

ztalkbox* ztalkbox::get_active()
{
    return shared.active;
}

static xBase* end_conversation_callback(ztalkbox* box, zScene*, void*)
{
    zEntEvent(box, eEventEndConversation);
    return box;
}

void ztalkbox::end_conversation_all()
{
    zSceneForAllBase((zSceneCallback)end_conversation_callback, eBaseTypeTalkBox);
}
