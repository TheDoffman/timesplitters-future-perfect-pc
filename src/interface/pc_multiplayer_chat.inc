/* Shared presentation-thread chat, composed over lobby and gameplay frames. */
#include "pc_online_chat.h"
#include "pc_settings.h"
#include "graphics/pc_developer_font.h"
static PcChatState chat_view;
static ULONGLONG chat_read_at,chat_arrived[32],chat_seen_at[64];
static uint32_t chat_seen_serial[64],chat_time_session;
static unsigned chat_seen_count,chat_seen_next;
/* Arrival belongs to a message, not to the whole refreshed snapshot. */
static void chat_arrivals(const PcChatState *next,ULONGLONG now)
{
    int same=chat_time_session==next->session;
    if(!same) {chat_seen_count=chat_seen_next=0;chat_time_session=next->session;}
    ULONGLONG arrived[32]={0};
    for(unsigned i=0;i<next->count;i++) {
        const PcChatRow *row=next->rows+i;arrived[i]=now;int known=0;
        if(!row->serial) {
            if(same)for(unsigned j=0;j<chat_view.count;j++)if(!memcmp(row,chat_view.rows+j,sizeof *row)) {arrived[i]=chat_arrived[j];break;}
            continue;
        }
        for(unsigned j=0;j<chat_seen_count;j++)if(chat_seen_serial[j]==row->serial) {arrived[i]=chat_seen_at[j];known=1;break;}
        if(!known) {
            unsigned slot=chat_seen_next++%64;chat_seen_serial[slot]=row->serial;chat_seen_at[slot]=now;
            if(chat_seen_count<64)chat_seen_count++;
        }
    }
    memcpy(chat_arrived,arrived,sizeof chat_arrived);
}
static unsigned chat_message_alpha(unsigned message,ULONGLONG now,unsigned seconds)
{
    ULONGLONG age=now>=chat_arrived[message]?now-chat_arrived[message]:0;
    unsigned duration=seconds*1000;
    return age>=duration?0:duration-age<2000?(unsigned)((duration-age)*255/2000):255;
}
static char chat_draft[128],chat_feedback[128];
static unsigned chat_caret,chat_length,chat_hotkey_down[2],chat_channel,chat_scroll,chat_selected;
struct ChatLine {char label[96],text[160];float indent;unsigned channel,message;};
static struct ChatLine chat_wrapped[256];
static PcChatRow chat_wrap_source[32];
static unsigned chat_wrap_count,chat_wrap_session,chat_wrap_messages;
static float chat_wrap_width,chat_wrap_font;
static void chat_close(void)
{
    if(InterlockedExchange(&chat_typing,0)) {
        pc_controls_text_release(PC_TEXT_CHAT_OWNER);
        pc_controls_developer_release();
    }
    chat_draft[0]=0;chat_length=chat_caret=chat_scroll=chat_selected=0;
}
static int multiplayer_chat_frame(const unsigned char keys[256],int focused)
{
    ULONGLONG now=GetTickCount64();
    if(now-chat_read_at>=100 || !chat_read_at) {
        PcChatState next={0};chat_read_at=now;
        if(pc_online_chat_read(&next)) {
            if(next.session!=chat_view.session) {chat_close();chat_feedback[0]=0;}
            chat_arrivals(&next,now);chat_view=next;
        } else {chat_close();memset(&chat_view,0,sizeof chat_view);}
    }
    int edge[2]={0};
    for(unsigned channel=0;channel<2;channel++) {
        int bound[PC_BINDING_SLOTS],down=0;pc_settings_action_keys(PC_CHAT_ALL_ACTION+(int)channel,bound);
        for(unsigned slot=0;slot<PC_BINDING_SLOTS;slot++)if(bound[slot]>0 && bound[slot]<256 && keys[bound[slot]])down=1;
        edge[channel]=down&&!chat_hotkey_down[channel];chat_hotkey_down[channel]=(unsigned)down;
    }
    if(!focused || pc_developer_open() || pc_settings_capture_blocked()) {chat_close();return 0;}
    if(!InterlockedCompareExchange(&chat_typing,0,0)) {
        if((!edge[0]&&!edge[1]) || !chat_view.session || pc_controls_text_owner())return 0;
        chat_channel=edge[1]?1u:0u;chat_feedback[0]=0;chat_scroll=0;
        InterlockedExchange(&chat_typing,1);pc_controls_developer_release();pc_controls_text_mode(PC_TEXT_CHAT_OWNER);return 1;
    }
    if(pc_controls_text_owner()!=PC_TEXT_CHAT_OWNER) {chat_close();return 1;}
    unsigned event;
    while((event=pc_controls_text_event(PC_TEXT_CHAT_OWNER))) {
        if(event==PC_TEXT_SWITCH_CHANNEL) {
            if(!chat_channel && !chat_view.team)snprintf(chat_feedback,sizeof chat_feedback,"Team chat unavailable until teams are confirmed.");
            else {chat_channel^=1u;chat_feedback[0]=0;}
            continue;
        }
        if(event==PC_TEXT_CANCEL) {chat_close();return 1;}
        if(event==PC_TEXT_ACCEPT) {
            if(chat_length && chat_channel && !chat_view.team && chat_draft[0]!='/') {snprintf(chat_feedback,sizeof chat_feedback,"Team chat unavailable until teams are confirmed.");continue;}
            if(chat_length && !pc_online_chat_send(chat_view.session,chat_channel,chat_draft)) {
                snprintf(chat_feedback,sizeof chat_feedback,"Still sending or disconnected. Try again.");continue;
            }
            chat_close();return 1;
        }
        if(chat_selected && (event==PC_TEXT_BACKSPACE || event==PC_TEXT_DELETE || (event>=32 && event<=255))) {
            chat_draft[0]=0;chat_length=chat_caret=chat_selected=0;
            if(event==PC_TEXT_BACKSPACE || event==PC_TEXT_DELETE)continue;
        }
        if(event==PC_TEXT_SELECT_ALL){chat_selected=1;chat_caret=chat_length;continue;}
        if(event==PC_TEXT_LEFT && chat_selected){chat_caret=0;chat_selected=0;continue;}
        if(event==PC_TEXT_RIGHT && chat_selected){chat_caret=chat_length;chat_selected=0;continue;}
        if(event==PC_TEXT_HOME || event==PC_TEXT_END)chat_selected=0;
        if(event==PC_TEXT_PAGE_UP)chat_scroll=chat_scroll<250?chat_scroll+6:256;
        else if(event==PC_TEXT_PAGE_DOWN)chat_scroll=chat_scroll>6?chat_scroll-6:0;
        else if(event==PC_TEXT_LEFT && chat_caret)--chat_caret;
        else if(event==PC_TEXT_RIGHT && chat_caret<chat_length)++chat_caret;
        else if(event==PC_TEXT_HOME)chat_caret=0;
        else if(event==PC_TEXT_END)chat_caret=chat_length;
        else if(event==PC_TEXT_BACKSPACE && chat_caret){memmove(chat_draft+chat_caret-1,chat_draft+chat_caret,chat_length-chat_caret+1);--chat_caret;--chat_length;}
        else if(event==PC_TEXT_DELETE && chat_caret<chat_length){memmove(chat_draft+chat_caret,chat_draft+chat_caret+1,chat_length-chat_caret);--chat_length;}
        else if(event>=32 && event<=255 && !(event>=127 && event<160) && chat_length<120){
            memmove(chat_draft+chat_caret+1,chat_draft+chat_caret,chat_length-chat_caret+1);chat_draft[chat_caret++]=(char)event;++chat_length;
        }
    }
    return 1;
}
static void chat_utf8(char *out,size_t capacity,const char *text)
{
    size_t n=0;
    for(const unsigned char *p=(const unsigned char *)text;*p && n+2<capacity;p++) {
        if(*p<128)out[n++]=(char)*p;else{out[n++]=(char)(0xc0u|(*p>>6));out[n++]=(char)(0x80u|(*p&63));}
    }
    out[n]=0;
}
static void chat_key_label(unsigned channel,char *out,size_t bytes)
{
    int keys[PC_BINDING_SLOTS];pc_settings_action_keys(PC_CHAT_ALL_ACTION+(int)channel,keys);
    if(keys[0])pc_settings_key_name(keys[0],out,bytes);else if(keys[1])pc_settings_key_name(keys[1],out,bytes);else snprintf(out,bytes,"Unbound");
}
static unsigned multiplayer_chat_lines(unsigned width,unsigned height,PcDeveloperLine *out,unsigned capacity)
{
    const int typing=InterlockedCompareExchange(&chat_typing,0,0)!=0;const ULONGLONG now=GetTickCount64();
    if(!chat_view.session || capacity<48 || width<100 || height<100)return 0;
    PcChatSettings appearance;pc_settings_chat_read(&appearance);
    if(!pc_chat_valid(&appearance))appearance=pc_chat_defaults();
    float scale=fminf(fminf(2.f,fmaxf(.75f,pc_controls_developer_ui_scale())),fminf(width/640.f,height/420.f));
    float text_scale=appearance.text_size/100.f;
    float x=18*scale,w=500*scale,font=14*scale*text_scale,line=19*scale*text_scale;
    struct ChatLine *rows=chat_wrapped;
    if(chat_wrap_session!=chat_view.session || chat_wrap_messages!=chat_view.count || chat_wrap_width!=w || chat_wrap_font!=font ||
       memcmp(chat_wrap_source,chat_view.rows,sizeof chat_wrap_source)) {
      unsigned count=0;
      for(unsigned i=0;i<chat_view.count && count<256;i++) {
        const PcChatRow *r=chat_view.rows+i;char label[72],utf[160];
        if(r->peer)snprintf(label,sizeof label,"(%s) %.16s [%u]: ",r->channel?"TEAM":"ALL",r->name[0]?r->name:"Player",r->peer);else label[0]=0;
        chat_utf8(utf,sizeof utf,label);float indent=fminf(w*.6f,pc_developer_font_measure_spaced(utf,font,700,PC_FONT_UI,0).advance);
        unsigned offset=0,length=(unsigned)strlen(r->text);
        do {
            unsigned take=(unsigned)((w-indent)/(font*.75f));if(take<1)take=1;if(take>70)take=70;if(take>length-offset)take=length-offset;
            struct ChatLine *row=rows+count++;memset(row,0,sizeof *row);row->channel=r->channel;row->message=i;row->indent=indent;
            if(!offset)chat_utf8(row->label,sizeof row->label,label);
            char raw[128];snprintf(raw,sizeof raw,"%.*s",(int)take,r->text+offset);chat_utf8(row->text,sizeof row->text,raw);
            while(take>1 && pc_developer_font_measure_spaced(row->text,font,500,PC_FONT_UI,0).advance>w-indent) {
                --take;snprintf(raw,sizeof raw,"%.*s",(int)take,r->text+offset);chat_utf8(row->text,sizeof row->text,raw);
            }
            offset+=take;indent=0;
        }while(offset<length && count<256);
      }
      chat_wrap_count=count;chat_wrap_session=chat_view.session;chat_wrap_messages=chat_view.count;chat_wrap_width=w;chat_wrap_font=font;
      memcpy(chat_wrap_source,chat_view.rows,sizeof chat_wrap_source);
    }
    unsigned visible[256],count=0,alpha=0;
    for(unsigned i=0;i<chat_wrap_count;i++) {
        unsigned value=typing?255:chat_message_alpha(rows[i].message,now,(unsigned)appearance.message_duration);
        if(value)visible[count++]=i;
    }
    if(!typing && !count)return 0;
    unsigned maximum=typing?14u:6u;
    unsigned fit=(unsigned)fmaxf(1.f,floorf((height*.82f-20*scale)/line)-(typing?4:1));
    if(maximum>fit)maximum=fit;
    if(chat_scroll>count)chat_scroll=count;
    unsigned end=count-(typing?chat_scroll:0);if(!end && count){end=1;chat_scroll=count-1;}
    unsigned begin=end>maximum?end-maximum:0,shown=end-begin;
    for(unsigned i=begin;i<end;i++) {
        unsigned value=typing?255:chat_message_alpha(rows[visible[i]].message,now,(unsigned)appearance.message_duration);
        if(value>alpha)alpha=value;
    }
    if(typing)alpha=255;
    float bottom=height*.82f,h=(shown+(typing?4u:1u))*line,y=bottom-h;
    if(y<10*scale)y=10*scale;
    unsigned n=0;memset(out,0,capacity*sizeof *out);
    unsigned backdrop=typing?(unsigned)appearance.background_opacity:(unsigned)(appearance.background_opacity*55u*alpha/(185u*255u));
    out[n++]=(PcDeveloperLine){.kind=PC_DEVELOPER_BOX,.x=x-8*scale,.y=y-5*scale,.width=w+16*scale,.height=h+8*scale,.radius=2*scale,.color=0x090a0c00u|backdrop};
    for(unsigned i=begin;i<end;i++) {
        struct ChatLine *r=rows+visible[i];
        unsigned opacity=typing?255:chat_message_alpha(r->message,now,(unsigned)appearance.message_duration);
        if(r->label[0]) {
            out[n]=(PcDeveloperLine){.x=x,.y=y,.width=r->indent,.height=line,.font_px=font,.font_weight=700,.color=(r->channel?0x9edcfa00u:0xd9d09900u)|opacity};
            snprintf(out[n++].text,sizeof out[0].text,"%s",r->label);
        }
        out[n]=(PcDeveloperLine){.x=x+r->indent,.y=y,.width=w-r->indent,.height=line,.font_px=font,.font_weight=500,.color=0xf2f2f200u|opacity};
        snprintf(out[n++].text,sizeof out[0].text,"%s",r->text);y+=line;
    }
    if(typing) {
        unsigned input_alpha=(unsigned)appearance.background_opacity*224/185;if(input_alpha>255)input_alpha=255;
        y+=4*scale;out[n++]=(PcDeveloperLine){.kind=PC_DEVELOPER_BOX,.x=x-4*scale,.y=y,.width=w+8*scale,.height=line+4*scale,.color=chat_selected?0x244e6de0u:(0x20222600u|input_alpha)};
        unsigned columns=(unsigned)fminf(48.f,fmaxf(16.f,w/(font*.7f))),start=chat_caret>columns-10?chat_caret-(columns-10):0;char raw[160];
        snprintf(raw,sizeof raw,"%s: %.*s|%.*s",chat_channel?"Team":"All",(int)(chat_caret-start),chat_draft+start,(int)(columns-7-(chat_caret-start)),chat_draft+chat_caret);
        out[n]=(PcDeveloperLine){.x=x,.y=y+2*scale,.width=w,.height=line,.font_px=font,.font_weight=500,.color=0xf5f5f5ffu};chat_utf8(out[n++].text,sizeof out[0].text,raw);y+=line+6*scale;
        out[n]=(PcDeveloperLine){.x=x,.y=y,.width=w,.height=line,.font_px=11*scale*text_scale,.color=0xaeb4bcffu};
        snprintf(out[n++].text,sizeof out[0].text,"Enter send  Esc cancel  Tab All/Team  PgUp/PgDn");
        if(chat_feedback[0] || (chat_channel&&!chat_view.team)) {
            y+=line;out[n]=(PcDeveloperLine){.x=x,.y=y,.width=w,.height=line,.font_px=11*scale*text_scale,.color=0xf1ca87ffu};
            snprintf(out[n++].text,sizeof out[0].text,"%s",chat_feedback[0]?chat_feedback:"Team chat is waiting for confirmed teams.");
        }
    } else {
        char all[48],team[48];chat_key_label(0,all,sizeof all);chat_key_label(1,team,sizeof team);
        out[n]=(PcDeveloperLine){.x=x,.y=y,.width=w,.height=line,.font_px=11*scale*text_scale,.color=0xaeb4bc00u|alpha};
        snprintf(out[n++].text,sizeof out[0].text,"%.32s All Chat   %.32s Team Chat",all,team);
    }
    return n;
}
