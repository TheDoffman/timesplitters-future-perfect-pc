#ifndef TSFP_PC_ONLINE_CHAT_H
#define TSFP_PC_ONLINE_CHAT_H
#include <stdint.h>
#define PC_CHAT_MAGIC 0x31544843u
typedef struct PcChatRow {uint32_t serial,peer,channel;char name[32],text[128];} PcChatRow;
typedef struct PcChatState {uint32_t magic,version,session,count,acknowledged,team;PcChatRow rows[32];} PcChatState;
typedef struct PcChatRequest {uint32_t magic,session,serial,command;char text[128];} PcChatRequest;
_Static_assert(sizeof(PcChatState)==5528,"Chat state ABI");
_Static_assert(sizeof(PcChatRequest)==144,"Chat request ABI");
int pc_online_chat_read(PcChatState *out);
int pc_online_chat_send(uint32_t session,unsigned channel,const char *text);
#endif
