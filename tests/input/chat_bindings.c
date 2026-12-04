/* Production parser, defaults, migration and settings writer in an isolated profile. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pc_settings.h"
#include "pc_controls.h"
#include "pc_developer.h"
#include "pc_prompts.h"
#include "input_bindings.h"
#include "recomp_pad.h"
int recomp_pad_init(void){return 1;}
int recomp_pad_read(int slot,RecompPadState *out){(void)slot;memset(out,0,sizeof *out);return 0;}
void recomp_pad_name(int slot,char *out,size_t n){(void)slot;snprintf(out,n,"Test pad");}
void recomp_pad_rumble(int slot,uint16_t low,uint16_t high){(void)slot;(void)low;(void)high;}
void recomp_pad_set_api(int api){(void)api;}
const char *recomp_pad_api_name(void){return "Test";}
int pc_controls_weapon_slots_active(void){return 0;}
int pc_controls_key_down(int key){(void)key;return 0;}
int pc_controls_binding_keys(unsigned char keys[256]){memset(keys,0,256);return 1;}
int pc_developer_open(void){return 0;}
int pc_developer_blocks_player(void){return 0;}
void pc_prompts_keyboard(void){}
void pc_prompts_controller(const RecompPadState *pad,int connected){(void)pad;(void)connected;}
void pc_prompts_controller_port(unsigned port,const RecompPadState *pad,int connected,int eligible){(void)port;(void)pad;(void)connected;(void)eligible;}
int pc_prompts_keyboard_active(void){return 1;}
void pc_controls_reload_sample(const unsigned char roles[256],int active,int *reload,int *fire,int *secondary){(void)roles;(void)active;(void)reload;(void)fire;(void)secondary;}
int pc_controls_terminal_click(void){return 0;}
int pc_controls_in_menu(void){return 0;}
int pc_controls_accept_pad(void){return 0;}
static double sensitivity=.1;
void pc_controls_get_mouse(double *s,int *enabled,int *inverted){*s=sensitivity;*enabled=1;*inverted=0;}
void pc_controls_set_mouse(double s,int enabled,int inverted){sensitivity=s;(void)enabled;(void)inverted;}
void pc_debug_set(const PcDebugOptions *options){(void)options;}
int main(int argc,char **argv)
{
    assert(argc==3);assert(!_putenv_s("RECOMP_INPUT_CONFIG",argv[1]));
    recomp_bindings_init();int all[PC_BINDING_SLOTS],team[PC_BINDING_SLOTS];
    pc_settings_action_keys(PC_CHAT_ALL_ACTION,all);pc_settings_action_keys(PC_CHAT_TEAM_ACTION,team);
    if(!strcmp(argv[2],"save")) {
        PcSettings s;char error[256];assert(pc_settings_read(&s,error,sizeof error));
        assert(pc_settings_assign(&s,PC_CHAT_ALL_ACTION,0,'K',0)==1);
        assert(pc_settings_assign(&s,PC_CHAT_TEAM_ACTION,0,'L',0)==1);
        assert(pc_settings_save(&s,error,sizeof error));
    }
    if(!strcmp(argv[2],"appearance")) {
        PcChatSettings value={125,64,15};char error[256];
        assert(pc_settings_chat_save(&value,error,sizeof error));
    }
    if(!strcmp(argv[2],"reject-appearance")) {
        PcChatSettings value={151,64,15};char error[256];
        assert(!pc_settings_chat_save(&value,error,sizeof error));
        value=pc_chat_defaults();assert(!pc_settings_chat_save(&value,error,sizeof error));
    }
    PcChatSettings appearance;pc_settings_chat_read(&appearance);
    printf("CHAT_APPEARANCE %d %d %d\n",appearance.text_size,appearance.background_opacity,appearance.message_duration);
    printf("CHAT_KEYS %d %d\n",all[0],team[0]);return 0;
}
