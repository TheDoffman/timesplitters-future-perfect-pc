/* Original Story height smoothing and first remote aim initialization. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define RECOMP_GENERATED_CODE
#include "recomp_types.h"
ptrdiff_t g_xbox_mem_offset;
RECOMP_TLS uint32_t g_eax,g_ecx,g_edx,g_esp,g_ebx,g_esi,g_edi,g_ebp,g_seh_ebp;
RECOMP_TLS RecompXmm g_xmm0,g_xmm1,g_xmm2,g_xmm3,g_xmm4,g_xmm5,g_xmm6,g_xmm7;
RECOMP_TLS double g_fp_stack[8];RECOMP_TLS int g_fp_top,g_fp_cmp,g_df;
RECOMP_TLS uint32_t g_icall_saved_esp,g_icall_dispatch_form;
#ifndef _WIN32
#define _WIN32 1
#endif
#define WORD_AT(a) MEM32(a)
static int scoped=1;
static int story_campaign_gameplay(void){return scoped;}
static unsigned story_npc_humans(void){return MEM32(0x790950);}
static uint32_t story_npc_match(void){return 7;}
static unsigned story_reload_epoch;
static struct {int active;} story_cine_state;
static int guest_writable(uint32_t a,size_t n){return a>=0x1000 && a<0x800000 && n<=0x800000-a;}
/* D19F0's native bone/matrix calls: supply the already evaluated muzzle bone. */
void sub_001534E0(void){g_esp+=4;}
void sub_00153270(void){MEMF(MEM32(g_esp+4)+0x34)=-48.f;g_esp+=4;}
/* ORIGINAL_AIM */
/* PRODUCTION_AIM */
static void native_height(unsigned slot)
{
    MEM32(0x7b0c7c)=0x10000+slot*0x1584;g_esp=0x8000;MEM32(g_esp)=0x12345678;
    sub_000D19F0();assert(g_esp==0x8004);
}
int main(void)
{
    unsigned char *memory=calloc(1,0x800000);assert(memory);g_xbox_mem_offset=(ptrdiff_t)memory;
    /* ORIGINAL_CONSTANTS */
    MEM8(0x7de455)=10;MEM32(0x7de30c)=7;MEM32(0x7b0c48)=0x10000;MEM32(0x7356d8)=0x20000;
    MEM32(0x4e8cec)=60;MEMF(0x4e794c)=1;
    static const unsigned scenes[13]={2,4,18,11,1,17,6,22,5,14,9,26,81};
    for(unsigned count=2;count<=4;count++)for(unsigned owner=0;owner<count;owner++)for(unsigned mission=0;mission<13;mission++) {
        MEM32(0x790950)=count;MEM32(0x79094c)=scenes[mission];story_reload_epoch++;
        for(unsigned slot=0;slot<count;slot++) {
            uint32_t ctx=0x10000+slot*0x1584,actor=0x20000+slot*0xea0,body=0x30000+slot*0x400,model=0x40000+slot*0x400;
            MEM32(ctx)=slot;MEM32(ctx+4)=slot==owner?0:UINT32_MAX;MEM32(ctx+0x114)=2;MEM32(ctx+0x14)=body;
            MEM32(actor)=body;MEM32(actor+8)=slot;MEM32(actor+0x10)=2;
            MEM32(body+4)=model;MEM32(body+0x20)=8;MEM32(body+0x7c)=actor;MEM32(body+0x150)=ctx;
            MEM32(model+0x9c)=8184;MEM32(model+0xd0)=18;MEM32(model+0x10)=0x50000;MEM32(model+0x8c)=0x60000;
            MEM32(0x60018)=0;MEM32(actor+0xb9c)=1;MEMF(actor+0xbc0)=0;MEMF(actor+0xb8c)=1;MEMF(actor+0xb94)=110;MEMF(model+0xc0)=80;
            native_height(slot);
            assert(fabsf(MEMF(actor+0xbc0))<.02f && MEMF(actor+0xbb8)<-47); /* Native spawn cache still near world0. */
        }
        /* A guest can enter active state near world zero before its first
           cinematic packet. Do not retain that seed across the authored warp. */
        for(unsigned slot=0;slot<count;slot++) {
            MEMF(0x30000+slot*0x400+0x68)=-.1f;MEMF(0x20000+slot*0xea0+0xbb8)=-.2f;
        }
        story_human_aim_frame();
        story_cine_state.active=1;story_human_aim_frame();
        for(unsigned slot=0;slot<count;slot++) {
            MEMF(0x30000+slot*0x400+0x68)=-48;native_height(slot);
        }
        story_cine_state.active=0;
        story_human_aim_frame();
        for(unsigned slot=0;slot<count;slot++) {
            uint32_t actor=0x20000+slot*0xea0,model=0x40000+slot*0x400;
            if(slot==owner){assert(MEMF(actor+0xbc0)>-.03f);continue;}
            assert(MEMF(actor+0xbc0)==MEMF(actor+0xbb8));
            assert(MEMF(actor+0xb94)==-999.f && MEMF(model+0xc0)==-999.f);
            g_esp=0x8000;g_esi=0x30000+slot*0x400;g_edx=0x70000;
            sub_00057880();assert(MEMF(actor+0xb98)==MEMF(actor+0xb8c));
            MEM32(model+0x88)=0x60000;MEMF(model+0xb8)=0;MEMF(model+0xbc)=7;
            g_ecx=g_esi;g_esp=0x8000;sub_00057550();assert(g_esp==0x8004);
            assert(MEMF(model+0xc0)==0 && MEMF(model+0xc4)==7); /* Native filters acquire, without settling. */
            MEMF(actor+0xbb8)+=1;story_human_aim_frame();
            assert(MEMF(actor+0xbc0)!=MEMF(actor+0xbb8)); /* Later movement retains native easing. */
            native_height(slot);assert(fabsf(MEMF(actor+0xbc0)-MEMF(actor+0xbb8))<.02f);
            /* A skipped intro need not produce an active cinematic locally.
               Its later owner packet still warps the same physical body. */
            MEMF(0x30000+slot*0x400+0x68)+=20;MEMF(actor+0xbb8)+=20;
            story_human_aim_frame();assert(MEMF(actor+0xbc0)==MEMF(actor+0xbb8));
            MEMF(0x30000+slot*0x400+0x68)+=.5f;MEMF(actor+0xbb8)+=.5f;
            story_human_aim_frame();assert(MEMF(actor+0xbc0)!=MEMF(actor+0xbb8));
        }
        story_reload_epoch++;story_human_aim_frame(); /* Checkpoint reuses the same actor/body addresses. */
        for(unsigned slot=0;slot<count;slot++)if(slot!=owner)assert(MEMF(0x20000+slot*0xea0+0xbc0)==MEMF(0x20000+slot*0xea0+0xbb8));
        for(unsigned slot=0;slot<count;slot++) {
            MEM32(0x40000+slot*0x400+0xd0)=1;MEMF(0x20000+slot*0xea0+0xbc0)=0;
        }
        story_reload_epoch++;story_human_aim_frame();
        for(unsigned slot=0;slot<count;slot++)assert(MEMF(0x20000+slot*0xea0+0xbc0)==0); /* Scripted full-body pose stays original. */
        for(unsigned slot=0;slot<count;slot++)MEM32(0x40000+slot*0x400+0xd0)=18;
        story_human_aim_frame();
        for(unsigned slot=0;slot<count;slot++)if(slot!=owner)assert(MEMF(0x20000+slot*0xea0+0xbc0)==MEMF(0x20000+slot*0xea0+0xbb8));
        scoped=0;MEMF(0x20000+0xbc0)=123;story_human_aim_frame();assert(MEMF(0x20000+0xbc0)==123);scoped=1;
    }
    free(memory);puts("PASS: native Story muzzle-height initialization; all human ownership slots and checkpoint epochs");return 0;
}
