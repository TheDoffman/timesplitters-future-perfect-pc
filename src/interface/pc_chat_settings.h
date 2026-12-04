#ifndef TSFP_PC_CHAT_SETTINGS_H
#define TSFP_PC_CHAT_SETTINGS_H
typedef struct PcChatSettings { int text_size,background_opacity,message_duration; } PcChatSettings;
enum { PC_CHAT_OPTIONS=3 };
static inline PcChatSettings pc_chat_defaults(void) { PcChatSettings s={100,185,10};return s; }
static inline int pc_chat_value(const PcChatSettings *s,unsigned option) {
    return option==0?s->text_size:option==1?s->background_opacity:s->message_duration;
}
static inline void pc_chat_set(PcChatSettings *s,unsigned option,int value) {
    if(option==0)s->text_size=value;else if(option==1)s->background_opacity=value;else s->message_duration=value;
}
static inline const char *pc_chat_key(unsigned option) {
    const char *keys[]={"text_size","background_opacity","message_duration"};return keys[option];
}
static inline const char *pc_chat_label(unsigned option) {
    const char *labels[]={"Text size","Background opacity","Message duration"};return labels[option];
}
static inline int pc_chat_min(unsigned option) { return option==0?75:option==1?0:3; }
static inline int pc_chat_max(unsigned option) { return option==0?150:option==1?255:30; }
static inline int pc_chat_valid(const PcChatSettings *s) {
    for(unsigned i=0;i<PC_CHAT_OPTIONS;i++)if(pc_chat_value(s,i)<pc_chat_min(i) || pc_chat_value(s,i)>pc_chat_max(i))return 0;
    return 1;
}
static inline int pc_chat_choice(unsigned option,unsigned index) {
    static const int choices[PC_CHAT_OPTIONS][7]={{75,100,125,150,-1,-1,-1},{0,64,128,185,224,255,-1},{5,10,15,20,30,-1,-1}};
    return option<PC_CHAT_OPTIONS && index<7?choices[option][index]:-1;
}
#endif
