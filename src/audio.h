/* Procedural music and event cues. */
#ifndef AUDIO_H
#define AUDIO_H
typedef enum {
 SFX_MOVE,SFX_BUILD,SFX_SELL,SFX_CASH,SFX_ERROR,SFX_UPGRADE,
 SFX_ARRIVE,SFX_TREAT,SFX_SAVE,SFX_HIRE,SFX_LEAVE,SFX_REPAIR,
 SFX_POWER_OUT,SFX_POWER_ON,SFX_VIP,SFX_FAILURE,SFX_REPUTATION,SFX_DIAG_READY,SFX_FORCE,SFX_GHOST,SFX_COUNT
} Sfx;
#define SFX_CURED SFX_CASH
void audio_init(void);
void audio_play(Sfx s);
void audio_set_music(int on);
int audio_music(void);
void audio_tick(void);
void audio_mix(short *out,int n);
#endif