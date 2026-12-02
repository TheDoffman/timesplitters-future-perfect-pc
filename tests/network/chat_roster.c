#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "network/pc_chat_roster.h"
static unsigned char memory[0x800000];
static void word(unsigned at,unsigned value){memcpy(memory+at,&value,4);}
static int read_memory(void *ctx,uint32_t at,void *out,size_t size){(void)ctx;if(at>sizeof memory || size>sizeof memory-at)return 0;memcpy(out,memory+at,size);return 1;}
int main(int argc,char **argv)
{
    assert(argc==2);word(0x76b108,1);word(0x76b140,1);word(0x76b1a4,15);word(0x7de30c,7);
    word(0x79094c,53);word(0x7de318,120);word(0x7356d8,0x10000);word(0x774028,0x400000);
    memory[0x7de400]=3;memory[0x7de458]=1;
    for(unsigned i=0;i<3;i++) {
        unsigned node=0x400000+i*256,actor=0x10000+i*0xea0;
        word(node,i);word(0x777244+i*0x124,node);word(0x77728c+i*0x124,1);
        word(actor+0x70,0x30000+i*64);word(actor+0x84,i%2);
        snprintf((char *)memory+0x30000+i*64,64,"%s",i==0?"Alpha":i==1?"Bravo":"Charlie");
        unsigned char ip[4]={10,254,0,(unsigned char)(i+1)};memcpy(memory+0x66648c+i*16,ip,4);
    }
    PcChatRoster roster;assert(pc_chat_roster_capture(&roster,NULL,read_memory));
    assert(roster.count==3 && roster.local_id==0 && roster.people[1].team==2 && roster.people[2].team==1);
    assert(roster.people[1].peer==2 && !strcmp(roster.people[1].name,"Bravo"));
    roster.serial=1;FILE *file=fopen(argv[1],"wb");assert(file);assert(fwrite(&roster,1,sizeof roster,file)==sizeof roster);assert(!fclose(file));
    word(0x76b140,2);assert(!pc_chat_roster_capture(&roster,NULL,read_memory));word(0x76b140,1);
    word(0x7de30c,0);assert(!pc_chat_roster_capture(&roster,NULL,read_memory));word(0x7de30c,7);
    memory[0x7de458]=0;assert(pc_chat_roster_capture(&roster,NULL,read_memory));assert(roster.people[0].team==0);
    word(0x777244+0x124,0xfffffff0);assert(pc_chat_roster_capture(&roster,NULL,read_memory));assert(roster.count==2);
    memory[0x7de400]=17;assert(!pc_chat_roster_capture(&roster,NULL,read_memory));
    puts("Host-owned team, name and virtual-peer capture passed");return 0;
}
