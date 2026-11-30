/* Exercise the production guest confirmation adapter without a game image. */

#include "network/pc_network_maps.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1); } } while(0)
static uint32_t memory[0x800000/4],g_esp;
static uintptr_t g_xbox_mem_offset;
#define WORD_AT(a) (*(uint32_t *)((uintptr_t)(a)+g_xbox_mem_offset))
typedef struct GuestRegisters { uint32_t sp; } GuestRegisters;
static void save_registers(GuestRegisters *r) {r->sp=g_esp;}
static void restore_registers(const GuestRegisters *r) {g_esp=r->sp;}
static int guest_writable(uint32_t p,size_t n) {return p>=0x1000 && p<sizeof memory && n<=sizeof memory-p;}
static uint32_t xbox_HeapAlloc(uint32_t bytes,uint32_t align) {CHECK(bytes==1040 && align==4);return 0x8000;}
static volatile int stub;
void sub_00079B70(void) {stub=0;}
void sub_00075B70(void) {stub=1;}
void sub_00071B10(void) {stub=2;}
void sub_00071C50(void) {stub=3;}
void sub_00079D60_gen(void) {stub=4;}
void sub_000771D0(void) {stub=5;}
void sub_000770E0(void) {stub=6;}
static uint32_t bits(float f){uint32_t n;memcpy(&n,&f,4);return n;}
static struct {unsigned source;} mp_ui;
static PcNetworkMapOffer offered={.epoch=17,.generation=8,.bytes=0x7ffe0,.crc=0x12345678,.map_bytes=0x7ffe0,.title="My arena"};
static unsigned pending,answers,accepted,left,network_ticks,online;
int pc_network_map_pending(PcNetworkMapOffer *out){if(!pending)return 0;*out=offered;return 1;}
int pc_network_map_decide(const PcNetworkMapOffer *p,int accept){if(!pending || memcmp(p,&offered,sizeof offered))return 0;pending=0;answers++;accepted=(unsigned)accept;return 1;}
void pc_network_map_tick(void){network_ticks++;}
static int pc_online_menu_active(void){return (int)online;}
static void mp_connection_ended(const char *reason){CHECK(strstr(reason,"declined"));left++;}
static void mp_retire_native_session(uint32_t parent){(void)parent;left++;}
static uint32_t mp_leaf(void){return 0x2000;}
static void mp_divider(uint32_t menu,unsigned id){(void)menu;(void)id;}
void sub_001A0A60(void){stub=7;}
static unsigned row_count,finalized;
static uint32_t row_ids[8],row_callbacks[8],next_parent,next_menu,default_row;
static uint32_t guest_call(void (*fn)(void),unsigned count,...)
{
    uint32_t args[6];va_list ap;va_start(ap,count);
    for(unsigned i=0;i<count;i++)args[i]=va_arg(ap,uint32_t);
    va_end(ap);
    if(fn==sub_00079D60_gen) {
        CHECK(count==6 && row_count<8);
        row_ids[row_count]=args[1];row_callbacks[row_count++]=args[4];
    } else if(fn==sub_00079B70) {next_parent=args[0];next_menu=args[1];WORD_AT(0x2004)=args[1];}
    else if(fn==sub_000770E0) default_row=args[1];
    else if(fn==sub_000771D0) ++finalized;
    else if(fn==sub_001A0A60){}
    else if(fn!=sub_00075B70 && fn!=sub_00071B10 && fn!=sub_00071C50) {
        uint32_t sp=g_esp;g_esp=0x1800;WORD_AT(g_esp+4)=args[0];fn();CHECK(g_esp==0x1804);g_esp=sp;
    }
    return 0;
}
#include "pc_mapmaker_consent.inc"
static void callback(void (*fn)(void)) {g_esp=0x1000;WORD_AT(g_esp+4)=0x2000;fn();CHECK(g_esp==0x1004);}
int main(void)
{
    g_xbox_mem_offset=(uintptr_t)memory;g_esp=0x1000;mp_ui.source=2;
    WORD_AT(0x79094c)=101;WORD_AT(0x76b140)=2;
    WORD_AT(0x202c)=0x3000;WORD_AT(0x2004)=0x4000;
    mapmaker_consent_tick();CHECK(!mapmaker_consent.active && !answers);
    pending=1;mapmaker_consent_tick();CHECK(mapmaker_consent.active && !answers && next_menu==mapmaker_consent.storage);
    callback(mapmaker_consent_build);
    CHECK(row_count==4 && row_ids[2]==0 && row_ids[3]==1 && default_row==0);
    CHECK(row_callbacks[2]==MAP_CONSENT_SELECT && row_callbacks[3]==MAP_CONSENT_SELECT);
    g_esp=0x1000;WORD_AT(g_esp+4)=0x2500;WORD_AT(0x268c)=1;mapmaker_consent_select();
    CHECK(!answers && mapmaker_consent.active); /* callback from an unrelated/old menu */
    WORD_AT(0x218c)=1;callback(mapmaker_consent_select);CHECK(answers==1 && accepted && !left && !mapmaker_consent.active && next_menu==0x4000);
    pending=1;offered.generation++;mapmaker_consent_tick();CHECK(mapmaker_consent.active && answers==1);
    /* A changed offer retires the old visible approval instead of accepting it. */
    offered.crc++;WORD_AT(0x218c)=1;callback(mapmaker_consent_select);CHECK(answers==1 && !left);
    mapmaker_consent_tick();CHECK(mapmaker_consent.active);
    callback(mapmaker_consent_back);CHECK(answers==2 && !accepted && left==1 && network_ticks==1);
    pending=1;offered.generation++;mapmaker_consent_tick();pending=0;mapmaker_consent_tick();CHECK(!mapmaker_consent.active && answers==2);
    pending=1;WORD_AT(0x76b140)=1;mapmaker_consent_tick();CHECK(!mapmaker_consent.active);
    WORD_AT(0x76b140)=2;mp_ui.source=0;online=1;mapmaker_consent_tick();WORD_AT(0x218c)=0;
    callback(mapmaker_consent_select);CHECK(answers==3 && !accepted && left==2);
    pending=1;offered.generation++;offered.music_bytes=1048576;strcpy(offered.music_name,"theme.wav");
    row_count=0;mapmaker_consent_tick();callback(mapmaker_consent_build);
    CHECK(row_count==7 && row_ids[4]==0 && row_ids[5]==1 && row_ids[6]==2 && default_row==0);
    WORD_AT(0x218c)=2;callback(mapmaker_consent_select);CHECK(answers==4 && accepted==2 && left==2);
    pending=1;offered.generation++;mapmaker_consent_tick();WORD_AT(0x218c)=1;callback(mapmaker_consent_select);CHECK(answers==5 && accepted==1);
    puts("PASS: native custom-map consent, Decline default, explicit Accept, stale offer, Back leave, session cancellation and Online/LAN exits");return 0;
}
