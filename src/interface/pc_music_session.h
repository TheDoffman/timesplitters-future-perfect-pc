#ifndef TSFP_PC_MUSIC_SESSION_H
#define TSFP_PC_MUSIC_SESSION_H
/* Guest-thread-only bridge. Hosted audio never enters the imported library. */
int pc_music_share(const void *map,unsigned bytes,void **audio,unsigned *audio_bytes,char name[64]);
int pc_music_session_set(const char *name,const void *audio,unsigned bytes);
void pc_music_session_clear(void);
#endif
