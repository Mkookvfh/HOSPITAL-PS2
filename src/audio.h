#ifndef HOSPITAL_AUDIO_H
#define HOSPITAL_AUDIO_H
enum {
 AUDIO_BUILD=1,AUDIO_DEMOLISH,AUDIO_HIRE,AUDIO_SAVE,AUDIO_ERROR,
 AUDIO_CURED,AUDIO_ARRIVE,AUDIO_LEAVE
};
void audio_init(void);
void audio_tick(void);
void audio_event(int event);
void audio_beep(void);
#endif
