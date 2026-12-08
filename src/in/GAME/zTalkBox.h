#ifndef ZTALKBOX_H
#define ZTALKBOX_H

#include "xBase.h"

struct xDynAsset;
struct xIniFile;
struct xScene;

namespace zNPC {
struct base;
}

struct ztextbox;

struct ztalkbox : xBase
{
    struct asset_type;

    enum answer_enum
    {
        ANSWER_CONTINUE,
        ANSWER_YES,
        ANSWER_NO
    };

    struct callback
    {
        virtual void on_signal(U32) {}
        virtual void on_start() {}
        virtual void on_stop() {}
        virtual void on_answer(answer_enum) {}
    };

    struct
    {
        bool visible : 1;
    } flag;
    const asset_type* asset;
    ztextbox* dialog_box;
    ztextbox* prompt_box;
    ztextbox* quit_box;
    struct
    {
        const char* skip;
        const char* noskip;
        const char* quit;
        const char* noquit;
        const char* yesno;
    } prompt;
    U32 triggerPads;
    zNPC::base* npc;

    static void load_settings(xIniFile& ini);
    static void init();
    static void load(xBase& data, xDynAsset& asset, size_t asset_size);
    static void update_all(xScene& s, F32 dt);
    static void render_all();
    static void reset_all();
    static ztalkbox* get_active();
    static void end_conversation_all();

    void load(const asset_type& a);
    void reset();
    void set_text(const char* s);
    void set_text(U32 id);
    void add_text(const char* s);
    void add_text(U32 id);
    void clear_text();
    void start_talk(const char* s, callback* cb, zNPC::base* npc);
    void start_talk(U32 text_id, callback* cb, zNPC::base* npc);
    void stop_talk();
    void stop_wait(U32 mask);
    void show();
    void hide();
    void MasterTellSlaves(S32 isBeginning);
    void MasterLoveSlave(const xBase* slave, S32 starting);
};

#endif
