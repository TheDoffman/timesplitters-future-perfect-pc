/* Native US vehicle codec, bounds publisher and player movement serializer.
   Model notification, controller input and local authority are controlled. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#define RECOMP_GENERATED_CODE
#include "recomp_types.h"
ptrdiff_t g_xbox_mem_offset;
RECOMP_TLS uint32_t g_eax,g_ecx,g_edx,g_esp,g_ebx,g_esi,g_edi,g_ebp,g_seh_ebp;
RECOMP_TLS RecompXmm g_xmm0,g_xmm1,g_xmm2,g_xmm3,g_xmm4,g_xmm5,g_xmm6,g_xmm7;
RECOMP_TLS double g_fp_stack[8];
RECOMP_TLS int g_fp_top,g_fp_cmp,g_df;
RECOMP_TLS uint32_t g_icall_saved_esp,g_icall_dispatch_form;
uint32_t g_xbox_code_lo=0x10000,g_xbox_code_hi=0x400000;
volatile uint32_t g_icall_trace[ICALL_TRACE_SIZE],g_icall_trace_idx;
volatile uint64_t g_icall_count;
void recomp_icall_not_code_log(uint32_t a,uint32_t s){(void)a;(void)s;assert(0);}
recomp_func_t recomp_lookup(uint32_t a){(void)a;assert(0);return NULL;}
recomp_func_t recomp_lookup_manual(uint32_t a){return recomp_lookup(a);}
recomp_func_t recomp_lookup_kernel(uint32_t a){return recomp_lookup(a);}
void recomp_icall_fail_log(uint32_t a){(void)a;assert(0);}
enum { VEHICLE=0x100000,DATA=0x110000,PHYS=0x120200,CONTEXT=0x180000,
       ACTOR=0x190000,BODY=0x1a0000,ROSTER=0x1b0000,GUN=0x1c0000,GUNDATA=0x1d0000,CURSOR=0x30000,PACKET=0x31000 };
static int enabled=1,owned,awake=1,wakes,models,updates;
static int legacy_receive;
void sub_00167780(void),sub_00167780_gen(void),sub_00165A40(void),sub_0035B5D0_gen(void);
void sub_00359400(void){MEM8(MEM32(g_eax))=2;MEM8(MEM32(g_eax)+1)=0;MEM32(g_eax)+=2;g_esp+=4;}
void pc_story_network_vehicle_received(uint32_t,uint32_t,unsigned);
void sub_003594B0(void){
    uint32_t caller=MEM32(g_esp),context=g_edi,cursor=g_ecx;
    g_eax=VEHICLE;MEM32(cursor)+=2;g_esp+=4;
    if(caller==0x35d715 && !legacy_receive)pc_story_network_vehicle_received(context,g_eax,MEM8(MEM32(cursor)));
}
void sub_00355EC0(void){g_eax=0;g_esp+=4;}
void sub_00043AF0(void){g_esp+=4;}
void sub_00042CA0(void){g_esp+=4;}
void sub_0009FBE0(void){g_esp+=4;}
void sub_003586A0(void){g_esp+=4;} /* Native standing-to-seat model-layer reset. */
static unsigned received_poses;
void sub_0017CE00(void){
    assert(MEM32(g_esp+4)==DATA && MEM32(g_esp+8)==BODY && MEM32(g_esp+12)==2);
    assert(fabsf(MEMF(GUNDATA+0x24)+47.6845f)<.012f && fabsf(MEMF(GUNDATA+0x1c)-12.75f)<.012f);
    ++received_poses;MEM32(MEM32(BODY+0x150)+0x114)=0x400;g_esp+=4;
}
void sub_00177CE0(void){g_eax=owned;g_esp+=4;}
void sub_001679A0(void){g_eax=awake;g_esp+=4;}
void sub_00167880(void){++wakes;g_esp+=4;}
void sub_00153190(void){++models;g_esp+=4;}
void sub_0016CA00(void){++updates;g_esp+=4;}
void sub_00042A30(void){g_eax=0;g_esp+=4;}
void sub_002E4B80(void){g_eax=0;g_esp+=4;}
void sub_003C848C(void){g_eax=(uint32_t)(int32_t)g_fp_stack[g_fp_top];g_fp_top=(g_fp_top+1)&7;g_esp+=4;}
/* UNREACHED */
/* ORIGINAL */
#define WORD_AT(a) MEM32(a)
static int guest_writable(uint32_t a,size_t n){return a>=0x1000 && a<0x800000 && n<=0x800000-a;}
static int story_campaign_gameplay(void){return enabled;}
static int story_network_session(void){return enabled;}
/* CANONICAL */
/* PHYSICAL_RECORD */
static uint32_t guest_call(void (*fn)(void),unsigned count,...)
{
    assert(count==1);va_list ap;va_start(ap,count);uint32_t arg=va_arg(ap,uint32_t);va_end(ap);
    uint32_t sp=g_esp,ax=g_eax,cx=g_ecx,dx=g_edx;
    g_esp-=8;MEM32(g_esp)=0;MEM32(g_esp+4)=arg;fn();assert(g_esp==sp-4);
    g_esp=sp;g_eax=ax;g_ecx=cx;g_edx=dx;return 0;
}
#ifndef _WIN32
#define _WIN32
#endif
/* PRODUCTION */
static int legacy_origin,legacy_heading;
void sub_00167780(void){if(legacy_origin)sub_00167780_gen();else pc_story_network_vehicle_origin(sub_00167780_gen);}
static void call(void (*fn)(void),unsigned n,...)
{
    g_esp=0x20000;MEM32(g_esp)=0;va_list ap;va_start(ap,n);
    for(unsigned i=0;i<n;i++)MEM32(g_esp+4+i*4)=va_arg(ap,uint32_t);va_end(ap);
    fn();assert(g_esp==0x20004);
}
static void seed(void *ram)
{
    memset(ram,0,0x800000);owned=0;wakes=models=updates=0;
    MEM32(0x74c458)=PHYS-512;MEM32(0x74c46c)=0x130000;
    MEM32(0x130004)=VEHICLE;MEM32(PHYS+0x1e4)=0x10001;MEM32(VEHICLE+0x80)=0x10001;
    MEM32(VEHICLE+0x20)=0x400000;MEM32(VEHICLE+0x7c)=DATA;
    MEM32(VEHICLE+4)=0x140000;MEM32(0x140010)=0x150000;MEM32(0x140004)=0x160000;
    for(unsigned i=0;i<3;i++)MEMF(PHYS+i*20)=1;
    MEMF(PHYS+0x170)=-.056525342f;MEMF(PHYS+0x174)=.39520642f;MEMF(PHYS+0x178)=.80333769f;
    MEMF(PHYS+0x17c)=1;MEMF(PHYS+0x180)=2;MEMF(PHYS+0x184)=3;
    MEMF(PHYS+0x140)=48.242863f;MEMF(PHYS+0x144)=-43.19754f;MEMF(PHYS+0x148)=-50.101593f;
    MEMF(PHYS+0x10c)=1;MEMF(PHYS+0x14c)=.25f;MEMF(PHYS+0x150)=-.5f;
    MEM32(CURSOR)=PACKET;
    MEM32(0x7b0c48)=CONTEXT;MEM32(0x7356d8)=ACTOR;MEM32(0x790950)=2;
    MEM8(0x7de400)=2;MEM8(0x7de455)=10;MEM32(0x7de458)=0x80008;
    MEM32(0x76b108)=1;MEM32(0x76b140)=1;MEM32(0x76b1a4)=15;
    MEM32(CONTEXT+0x14)=BODY;MEM32(CONTEXT+0x114)=0x400;
    MEM32(BODY+0x7c)=ACTOR;MEM32(BODY+0x150)=CONTEXT;MEM32(ACTOR)=BODY;
    MEM32(BODY+0x2c)=9;MEM32(ACTOR+0xc08)=11;MEM8(ACTOR+0xc0c)=2;
    MEM32(0x72f5e8)=VEHICLE;MEM32(VEHICLE+0x2c)=11;
    MEM32(DATA+0x140)=3;MEM32(DATA+0x70+2*0x34)=9;MEM32(DATA+0x70+2*0x34+0x30)=3;
    MEMF(CONTEXT+0x100)=176;MEMF(CONTEXT+0x104)=23;MEMF(BODY+0x70)=176;
    MEM32(DATA+0x164)=1;MEM32(DATA+0x144)=GUNDATA;MEM32(GUNDATA)=GUN;MEM32(GUN+0x7c)=GUNDATA;
    MEMF(GUNDATA+0x24)=-47.6845f;MEMF(GUNDATA+0x1c)=12.75f;
    MEM32(ROSTER+0x100)=1;
    /* CONSTANTS */
}
int main(int argc,char **argv)
{
    legacy_origin=argc>1 && !strcmp(argv[1],"legacy-origin");
    legacy_heading=argc>1 && !strcmp(argv[1],"legacy-heading");
    legacy_receive=argc>1 && !strcmp(argv[1],"legacy-receive");
    void *ram=calloc(1,0x800000);assert(ram);g_xbox_mem_offset=(ptrdiff_t)ram;
    for(unsigned mode=0;mode<2;mode++)for(unsigned moving=0;moving<2;moving++)for(unsigned local=0;local<2;local++) {
        seed(ram);enabled=1;awake=moving;MEM32(PHYS+0x1c0)=mode?0x8000:0;
        call(sub_0035B990,2,CURSOR,VEHICLE);uint32_t end=MEM32(CURSOR);assert(end==PACKET+37);
        MEM32(CURSOR)=PACKET;owned=local;
        for(unsigned i=0;i<3;i++)MEMF(PHYS+0x140+i*4)=MEMF(VEHICLE+0x64+i*4)=999;
        call(sub_0035BB10,1,CURSOR);assert(MEM32(CURSOR)==end);
        if(local){assert(!models && !updates && !wakes && MEMF(VEHICLE+0x68)==999);continue;}
        assert(models==1 && updates==1 && wakes==!moving);
        for(unsigned i=0;i<3;i++) {
            float expected=MEMF(PHYS+0x140+i*4)-(mode?0:MEMF(VEHICLE+0x1a8+i*4));
            assert(fabsf(MEMF(VEHICLE+0x64+i*4)-expected)<.00001f);
        }
        assert(MEMF(PHYS+0x150)==-.5f && MEMF(PHYS+0x10c)==1);
    }
    for(unsigned invalid=0;invalid<4;invalid++) {
        seed(ram);enabled=invalid!=1;MEM32(PHYS+0x1c0)=0x8000;
        if(invalid==2)MEM32(PHYS+0x1e4)++;
        if(invalid==3)MEM32(0x130004)=BODY;
        g_esp=0x20000;MEM32(g_esp)=invalid?0x35bd41:0x35bd42;MEM32(g_esp+4)=VEHICLE;
        MEMF(VEHICLE+0x68)=999;
        pc_story_network_vehicle_origin(sub_00167780_gen);
        assert(g_esp==0x20004 && MEMF(VEHICLE+0x68)==999);
    }
    for(unsigned slot=0;slot<4;slot++)for(unsigned role=1;role<=2;role++)
    for(unsigned type=0;type<6;type++)for(unsigned scope=0;scope<2;scope++)for(unsigned invalid=0;invalid<5;invalid++) {
        seed(ram);enabled=scope;
        uint32_t context=CONTEXT+slot*0x1584,actor=ACTOR+slot*0xea0;
        if(slot){memcpy((char *)ram+context,(char *)ram+CONTEXT,0x1584);memcpy((char *)ram+actor,(char *)ram+ACTOR,0xea0);}
        MEM32(context)=slot;MEM32(actor+8)=slot;MEM32(BODY+0x150)=context;MEM32(BODY+0x7c)=actor;
        MEM32(ROSTER+0x3c)=slot;MEM32(0x790950)=4;MEM8(0x7de400)=4;MEM32(0x76b140)=role;
        MEM32(DATA+0x70+2*0x34+0x30)=type;
        if(invalid==1)MEM32(DATA+0x70+2*0x34)=12;
        if(invalid==2)MEM32(context+4)=UINT32_MAX;
        if(invalid==3)MEM32(BODY+0x150)=0;
        if(invalid==4)MEM32(GUNDATA+0xd8)=0x1e0000;
        g_esp=0x20000;MEM32(g_esp)=0;MEM32(g_esp+4)=CURSOR;MEM32(g_esp+8)=ROSTER;
        if(legacy_heading)sub_0035B5D0_gen();else pc_story_network_vehicle_heading(sub_0035B5D0_gen);
        assert(g_esp==0x20004 && MEMF(context+0x100)==176 && MEMF(context+0x104)==23);
        float yaw=(float)(int16_t)MEM16(PACKET+21)*(360.f/32767.f);
        float expected=scope && !invalid && (type==3 || type==4)?-47.6845f:176.f;
        if(fabsf(yaw-expected)>=.012f)fprintf(stderr,"heading type=%u scope=%u invalid=%u yaw=%f expected=%f\n",type,scope,invalid,yaw,expected);
        assert(fabsf(yaw-expected)<.012f);
        if(type==4 && scope && !invalid)for(unsigned first=0;first<2;first++) {
            MEM32(context+4)=UINT32_MAX;MEM32(context+0x100)=MEM32(context+0x104)=0;
            MEM32(context+0x114)=first?2:0x400;
            MEM32(actor+0xc08)=first?0:11;MEM32(DATA+0x70+2*0x34)=first?0:9;
            MEM32(GUNDATA+0xd8)=0x1e0000; /* Native network entry leaves an old local operator here. */
            MEMF(GUNDATA+0x24)=-99;MEMF(GUNDATA+0x1c)=5;received_poses=0;
            MEM32(CURSOR)=PACKET;g_esi=CURSOR;g_esp=0x20000;MEM32(g_esp)=0;
            sub_0035D150();assert(g_esp==0x20004 && received_poses==1);
            assert(MEM32(CURSOR)>PACKET+25);
        }
    }
    free(ram);puts("PASS: native vehicle origin, authority, sleep and gunner heading");return 0;
}
