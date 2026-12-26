/* Synthesised music and sound effects over audsrv. */
#ifndef AUDIO_H
#define AUDIO_H

typedef enum { SFX_MOVE, SFX_BUILD, SFX_SELL, SFX_CASH, SFX_ERROR, SFX_UPGRADE, SFX_COUNT } Sfx;

void audio_init(void); /* silent game if the modules fail to load */
void audio_play(Sfx s);
void audio_set_music(int on);
int audio_music(void);
void audio_tick(void); /* once per video frame */
/* Mixes n mono samples at 22050 Hz. */
void audio_mix(short *out,int n);

#endif
