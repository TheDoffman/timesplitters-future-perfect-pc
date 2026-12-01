/* Execute the supported game's Local Story camera lifecycle for online roles. */
#include <assert.h>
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
void recomp_icall_not_code_log(uint32_t a,uint32_t stack){(void)a;(void)stack;assert(0);}
static unsigned callbacks;
static void finished(void){++callbacks;g_esp+=4;}
recomp_func_t recomp_lookup(uint32_t a){assert(a==0x31000);return finished;}
recomp_func_t recomp_lookup_manual(uint32_t a){return recomp_lookup(a);}
recomp_func_t recomp_lookup_kernel(uint32_t a){return recomp_lookup(a);}
void recomp_icall_fail_log(uint32_t a){(void)a;assert(0);}
void sub_000D4B00_gen(void),sub_000D4BE0_gen(void),sub_000CB110(void),sub_000D4BE0(void),sub_000D4B00(void);
void sub_001B6600(void){g_esp+=4;}
void sub_001B6690(void){g_esp+=4;}
void sub_002F2EF0(void){g_eax=0;g_esp+=4;}
void sub_00055D90(void){g_esp+=4;}
void sub_002488D0(void){g_esp+=4;}
void sub_001B66A0(void){g_esp+=4;}
void sub_0036CF00(void){g_eax=0;g_esp+=4;}
void sub_0036CF10(void){g_esp+=4;}
void sub_001B6650(void){g_esp+=4;}
void sub_001CDAE0(void){g_eax=MEM32(0x790950);g_esp+=4;}
void sub_000CB450(void)
{
    const uint32_t camera=MEM32(g_esp+4),descriptor=MEM32(g_esp+8);
    if(!camera){g_esp+=4;return;}
    MEM32(camera+0x218)=17;MEM32(camera+0x21c)|=1;
    MEM32(camera+0x26c)=descriptor;MEM32(camera+0xfb8)=0;g_esp+=4;
}
void sub_000CBCF0(void)
{
    const uint32_t camera=MEM32(g_esp+4);
    if(camera){MEM32(camera+0x218)=0;MEM32(camera+0x21c)|=1;MEM32(camera+0x26c)=0;}
    g_esp+=4;
}
void sub_000CB240(void){MEM32(0x1b021c)|=1;g_esp+=4;}
/* UNREACHED */
/* ORIGINAL_CAMERAS */
#define WORD_AT(a) MEM32(a)
typedef struct GuestRegisters {uint32_t sp,ax,cx,dx;} GuestRegisters;
static void save_registers(GuestRegisters *r){*r=(GuestRegisters){g_esp,g_eax,g_ecx,g_edx};}
static void restore_registers(const GuestRegisters *r){g_esp=r->sp;g_eax=r->ax;g_ecx=r->cx;g_edx=r->dx;}
static int guest_writable(uint32_t a,size_t n){return a>=0x1000 && a<0x800000 && n<=0x800000-a;}
static int enabled=1;
static int story_cine_session(void){return enabled;}
static unsigned story_npc_humans(void){return MEM32(0x790950);}
static int story_cine_replay,story_cine_sniper_complete;
static uint32_t story_cine_anchor,story_cine_owner,story_cine_cue_serial,story_cine_cue_active;
static uint32_t story_cine_cue_tag,story_cine_cue_flags,story_cine_cue_mode;
void sub_000D2CE0(void){assert(0);}
void sub_000C6100(void){assert(0);}
static uint32_t guest_call(void (*fn)(void),unsigned count,...)
{
    uint32_t args[6];assert(count<=6);va_list ap;va_start(ap,count);
    for(unsigned i=0;i<count;i++)args[i]=va_arg(ap,uint32_t);va_end(ap);
    if(fn==sub_000C6100){assert(count==1 && args[0]==MEM32(0x1800bc));return 0x180000;}
    if(fn==sub_000D2CE0){
        assert(count==2);MEM32(args[0]+0x110)=MEM32(args[0]+0x114);MEM32(args[0]+0x114)=args[1];
        g_eax=g_ecx=g_edx=0xdeadbeef;return 0;
    }
    assert(fn==sub_000D4B00 || fn==sub_000D4BE0);
    uint32_t frame=g_esp;g_esp-=4+count*4;MEM32(g_esp)=0;
    for(unsigned i=0;i<count;i++)MEM32(g_esp+4+i*4)=args[i];
    fn();assert(g_esp==frame-count*4);g_esp=frame;return g_eax;
}
/* PRODUCTION_CAMERA_OWNER */
/* PRODUCTION_CAMERA_RECOVERY */
void sub_000D4B00(void){if(!story_cine_script(sub_000D4B00_gen,0xd4b00))sub_000D4B00_gen();}
void sub_000D4BE0(void){if(!story_cine_script(sub_000D4BE0_gen,0xd4be0))sub_000D4BE0_gen();}
static void begin(uint32_t context)
{
    g_esp=0x20000;MEM32(g_esp)=0;MEM32(g_esp+4)=context;MEM32(g_esp+8)=0x180000;
    MEM32(g_esp+12)=0;MEM32(g_esp+16)=0;MEM32(g_esp+20)=11;MEM32(g_esp+24)=0x31000;
    assert(story_cine_script(sub_000D4B00_gen,0xd4b00));
    assert(g_esp==0x20004 && MEM32(0x20004)==context);
}
int main(void)
{
    void *ram=calloc(1,0x800000);assert(ram);g_xbox_mem_offset=(ptrdiff_t)ram;
    for(unsigned humans=2;humans<=4;humans++)for(unsigned slot=0;slot<humans;slot++)
    for(unsigned explicit_end=0;explicit_end<2;explicit_end++)for(unsigned warp=0;warp<2;warp++){
        memset(ram,0,0x800000);callbacks=0;
        story_cine_anchor=story_cine_owner=story_cine_cue_active=story_cine_cue_serial=0;
        MEM32(0x76b140)=1;MEM32(0x790950)=humans;MEM32(0x7b0c48)=0x6000;
        MEM8(0x7de455)=10;MEM32(0x7de458)=0x80008;MEM32(0x7b0cc0)=0x1b0000;
        MEM32(0x733100)=0x180000;MEM32(0x733104)=1;MEM32(0x1800bc)=0x52535542;
        MEM32(0x1800a8)=0x190000;MEM32(0x1800ac)=1;
        for(unsigned i=0;i<humans;i++){
            uint32_t c=0x6000+i*0x1584,b=0x74000+i*0x400,a=0x50000+i*0xea0;
            MEM32(c)=i;MEM32(c+0x14)=b;MEM32(c+0x114)=2;MEM32(b+0x7c)=a;MEM32(a+0x94)=5;
        }
        MEM32(0x6008)=0x1b0000;MEM32(0x1b021c)=1;
        uint32_t trigger=0x6000+slot*0x1584;begin(trigger);
        assert(MEM32(0x1b0218)==17 && (MEM32(0x1b021c)&1));
        assert(story_cine_anchor==trigger && story_cine_owner==0x6000);
        assert(MEM32(trigger+0x114)==256 && MEM32(0x6114)==256);
        assert(MEM32(0x6000+0x1580)==0x31000);
        if(slot)assert(!MEM32(trigger+0x1580));
        if(warp){
            /* Native25C525/25C555 returns the camera owner to first person. */
            MEM32(0x6114)=2;MEM32(0x1b0218)=0;MEM32(0x1b026c)=0;
            const uint32_t frame=g_esp,ax=g_eax;
            story_cine_host_camera_recover();
            assert(g_esp==frame && g_eax==ax && story_cine_cue_serial==1);
            assert(MEM32(0x6114)==256 && MEM32(0x1b0218)==17 && MEM32(0x7580)==0x31000);
        }
        MEM32(0x1b0fb8)=23;story_cine_host_camera_recover();
        assert(MEM32(0x1b0fb8)==23);MEM32(0x1b0fb8)=0; /* Intact view never restarts. */
        if(explicit_end){
            g_esp=0x20000;MEM32(g_esp+4)=trigger;sub_000D4BE0();
            assert(MEM32(0x20004)==trigger);
        }else{
            g_esp=0x20000;g_eax=0x1b0000;sub_000C8640();
        }
        assert(g_esp==0x20004 && callbacks==1);
        assert(!story_cine_cue_active && story_cine_cue_serial==2 && !story_cine_owner);
        assert(!(MEM32(0x7de45c)&0x2000000) && MEM32(0x1b0218)==0 && (MEM32(0x1b021c)&1));
        for(unsigned i=0;i<humans;i++)assert(MEM32(0x6114+i*0x1584)==2);
    }
    /* A real secondary view retains the original Local Story ownership. */
    story_cine_cue_active=story_cine_cue_serial=0;callbacks=0;
    MEM32(0x758c)=0x1c0000;begin(0x7584);
    assert(story_cine_owner==0x7584 && MEM32(0x1c0218)==17 && !(MEM32(0x1b021c)&1));
    g_esp=0x20000;MEM32(g_esp+4)=0x7584;sub_000D4BE0();
    assert(callbacks==1 && !story_cine_cue_active && MEM32(0x1b021c)&1);
    MEM32(0x76b140)=2;g_esp=0x20000;
    assert(story_cine_script(sub_000D4B00_gen,0xd4b00) && g_esp==0x20004);
    enabled=0;g_esp=0x20000;assert(!story_cine_script(sub_000D4B00_gen,0xd4b00) && g_esp==0x20000);
    free(ram);puts("PASS: native guest-triggered camera stays visible, completes once and restores all online roles");return 0;
}
