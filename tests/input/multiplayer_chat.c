#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "pc_settings.h"
#include "pc_developer.h"
#include "pc_text_input.h"
#include "pc_online_chat.h"
#ifndef _WIN32
typedef int LONG;
typedef uint64_t ULONGLONG;
static LONG InterlockedExchange(volatile LONG *p,LONG v){LONG old=*p;*p=v;return old;}
static LONG InterlockedCompareExchange(volatile LONG *p,LONG v,LONG old){LONG was=*p;if(was==old)*p=v;return was;}
#endif
static volatile LONG chat_typing;
static ULONGLONG fixture_time=1;
#define GetTickCount64() fixture_time
static PcChatState incoming;
static int connected,opened,captured,sends,sent_channel;
static char sent[128];
static PcTextInput input;
static int all_key='Y',team_key='U';
static unsigned measure_calls;
static PcChatSettings appearance={100,185,10};
void pc_settings_chat_read(PcChatSettings *out){*out=appearance;}
int pc_developer_open(void){return opened;}
int pc_settings_capture_blocked(void){return captured;}
int pc_online_chat_read(PcChatState *out){*out=incoming;return connected;}
int pc_online_chat_send(uint32_t session,unsigned channel,const char *text){assert(session==incoming.session);sent_channel=(int)channel;snprintf(sent,sizeof sent,"%s",text);sends++;return 1;}
void pc_controls_text_mode(uint32_t owner){pc_text_session(&input,owner);}
void pc_controls_text_release(uint32_t owner){pc_text_release(&input,owner);}
uint32_t pc_controls_text_owner(void){return input.owner;}
unsigned pc_controls_text_event(uint32_t owner){assert(owner==input.owner);return pc_text_get(&input);}
void pc_controls_developer_release(void){}
float pc_controls_developer_ui_scale(void){return 1.f;}
#include "pc_settings.h"
#include "graphics/pc_developer_font.h"
void pc_settings_action_keys(int action,int keys[PC_BINDING_SLOTS]){keys[0]=action==PC_CHAT_ALL_ACTION?all_key:team_key;keys[1]=0;}
void pc_settings_key_name(int key,char *out,size_t bytes){snprintf(out,bytes,"%c",key);}
#ifndef PC_CHAT_REAL_FONT
PcDeveloperFontMetrics pc_developer_font_measure_spaced(const char *text,float px,unsigned weight,unsigned face,float spacing){(void)weight;(void)face;(void)spacing;measure_calls++;return (PcDeveloperFontMetrics){(float)strlen(text)*px*.6f,px,0};}
#endif
#include "interface/pc_multiplayer_chat.inc"
static unsigned char keys[256];
static void frame(void){fixture_time+=120;multiplayer_chat_frame(keys,1);}
static void type(const char *s){while(*s)pc_text_character(&input,(unsigned char)*s++);frame();}
int main(void)
{
    frame();keys['Y']=1;frame();assert(!chat_typing);
    connected=1;incoming=(PcChatState){.magic=PC_CHAT_MAGIC,.version=1,.session=7};
    pc_controls_text_mode(123);keys['Y']=0;frame();keys['Y']=1;frame();assert(!chat_typing&&input.owner==123);pc_controls_text_mode(0);
    keys['Y']=0;frame();keys['Y']=1;frame();assert(chat_typing && input.owner);
    keys['Y']=0;frame();type("helo");pc_text_put(&input,PC_TEXT_LEFT);pc_text_character(&input,'l');frame();
    assert(!strcmp(chat_draft,"hello"));
    pc_text_put(&input,PC_TEXT_ACCEPT);frame();assert(!chat_typing && sends==1 && !strcmp(sent,"hello"));
    keys['Y']=1;frame();keys['Y']=0;type("cancel");pc_text_put(&input,PC_TEXT_CANCEL);frame();assert(!chat_typing&&sends==1);
    keys['Y']=1;frame();keys['Y']=0;type("ab");multiplayer_chat_frame(keys,0);assert(!chat_typing&&!chat_draft[0]);
    keys['Y']=1;frame();incoming.session=8;frame();assert(!chat_typing);keys['Y']=0;frame();
    keys['Y']=1;frame();keys['Y']=0;for(int i=0;i<140;i++){pc_text_character(&input,'x');}frame();
    for(int i=0;i<140;i++){pc_text_character(&input,'y');}frame();assert(chat_length==120);
    incoming.count=6;
    for(unsigned i=0;i<6;i++){incoming.rows[i].serial=i+1;incoming.rows[i].peer=i+1;memset(incoming.rows[i].text,'a',120);}
    frame();
    PcDeveloperLine lines[64];
    const unsigned sizes[][2]={{320,240},{640,480},{1920,1080},{2560,1080},{1080,1920},{3840,2160}};
    for(unsigned s=0;s<sizeof sizes/sizeof sizes[0];s++) {
        unsigned w=sizes[s][0],h=sizes[s][1],n=multiplayer_chat_lines(w,h,lines,64);assert(n>2&&n<48);
        for(unsigned i=0;i<n;i++)assert(isfinite(lines[i].x)&&lines[i].x>=0&&lines[i].y>=0&&lines[i].x+lines[i].width<=w+1&&lines[i].y+lines[i].height<=h+1);
    }
    multiplayer_chat_lines(1280,720,lines,64);unsigned measured=measure_calls;
    multiplayer_chat_lines(1280,720,lines,64);assert(measure_calls==measured);
    connected=0;frame();assert(!chat_typing&&!chat_view.session);
    connected=1;keys['Y']=0;frame();keys['U']=1;frame();assert(chat_typing && chat_channel==1);
    keys['U']=0;type("team message");
    pc_text_put(&input,PC_TEXT_ACCEPT);frame();assert(chat_typing && sends==1 && strstr(chat_feedback,"Team chat unavailable"));
    incoming.team=1;frame();pc_text_put(&input,PC_TEXT_ACCEPT);frame();assert(!chat_typing && sends==2 && sent_channel==1 && !strcmp(sent,"team message"));keys['U']=0;frame();
    all_key='K';keys['Y']=1;frame();assert(!chat_typing);keys['K']=1;frame();assert(chat_typing && chat_channel==0);
    type("replace me");
    for(unsigned tick=0;tick<120;tick++) {
        pc_controls_text_release(0);pc_controls_text_release(0x2000);frame();
        assert(chat_typing && !strcmp(chat_draft,"replace me"));
    }
    pc_text_put(&input,PC_TEXT_SELECT_ALL);frame();assert(chat_selected && !strcmp(chat_draft,"replace me"));
    type("new");assert(!chat_selected && !strcmp(chat_draft,"new"));
    pc_text_put(&input,PC_TEXT_PAGE_UP);frame();assert(chat_scroll==6);
    pc_text_put(&input,PC_TEXT_PAGE_DOWN);frame();assert(chat_scroll==0);
    pc_text_put(&input,PC_TEXT_CANCEL);frame();
    keys['K']=0;frame();keys['K']=1;frame();assert(chat_typing);
    pc_controls_text_mode(123);frame();assert(!chat_typing && input.owner==123);pc_controls_text_mode(0);
    /* Tab is chat-owned, edge-triggered, and keeps the draft/caret/selection. */
    pc_text_command(&input,9,0,0);assert(!input.count);
    keys['K']=0;frame();keys['K']=1;frame();type("draft");
    pc_text_put(&input,PC_TEXT_LEFT);frame();unsigned caret=chat_caret;
    pc_text_command(&input,9,0,0);frame();assert(chat_channel==1 && chat_caret==caret && !strcmp(chat_draft,"draft"));
    pc_text_command(&input,9,1,0);frame();assert(chat_channel==1);
    pc_text_command(&input,9,0,0);frame();assert(!chat_channel);
    incoming.team=0;frame();pc_text_command(&input,9,0,0);frame();assert(!chat_channel && strstr(chat_feedback,"unavailable"));
    pc_text_put(&input,PC_TEXT_CANCEL);frame();
    /* Snapshot updates and shifts cannot refresh old messages. Opening shows history. */
    memset(&incoming,0,sizeof incoming);incoming.session=99;incoming.count=1;
    incoming.rows[0].serial=1;snprintf(incoming.rows[0].text,sizeof incoming.rows[0].text,"first");frame();ULONGLONG first=fixture_time;
    fixture_time+=9000;frame();assert(chat_arrived[0]==first && chat_message_alpha(0,fixture_time,10)<255);
    incoming.count=2;incoming.rows[1].serial=2;snprintf(incoming.rows[1].text,sizeof incoming.rows[1].text,"second");frame();
    assert(chat_arrived[0]==first && chat_arrived[1]==fixture_time);
    fixture_time+=1200;frame();assert(!chat_message_alpha(0,fixture_time,10) && chat_message_alpha(1,fixture_time,10)==255);
    unsigned n=multiplayer_chat_lines(1280,720,lines,64),found=0;
    for(unsigned i=0;i<n;i++){assert(!strstr(lines[i].text,"first"));if(strstr(lines[i].text,"second"))found++;}assert(found);
    keys['K']=0;frame();keys['K']=1;frame();n=multiplayer_chat_lines(1280,720,lines,64);found=0;
    for(unsigned i=0;i<n;i++)if(strstr(lines[i].text,"first"))found++;
    assert(found);
    ULONGLONG second=chat_arrived[1];incoming.rows[0]=incoming.rows[1];incoming.count=1;frame();assert(chat_arrived[0]==second);
    for(unsigned size=75;size<=150;size+=25)for(unsigned s=0;s<sizeof sizes/sizeof sizes[0];s++) {
        appearance.text_size=(int)size;appearance.background_opacity=0;
        n=multiplayer_chat_lines(sizes[s][0],sizes[s][1],lines,64);assert(n && !(lines[0].color&255));
        for(unsigned i=0;i<n;i++)assert(lines[i].y>=0 && lines[i].y+lines[i].height<=sizes[s][1]+1);
    }
    appearance=pc_chat_defaults();pc_text_put(&input,PC_TEXT_CANCEL);frame();fixture_time+=31000;frame();
    assert(!multiplayer_chat_lines(1280,720,lines,64));
    incoming.session++;frame();assert(chat_message_alpha(0,fixture_time,10)==255);
    char utf[16];chat_utf8(utf,sizeof utf,"Caf\xe9");assert(!strcmp(utf,"Caf\xc3\xa9"));
    puts("Chat editing, cancellation, focus, session reset, bounds and six layouts passed");return 0;
}
