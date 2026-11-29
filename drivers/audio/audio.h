#ifndef ZENO_AUDIO_H
#define ZENO_AUDIO_H

#include <stdint.h>

typedef struct {
    int         hda_found;
    uint16_t    vendor_id;
    uint16_t    device_id;
    const char* controller_name;
    uint8_t     hda_ver_major;
    uint8_t     hda_ver_minor;
    int         volume;
    int         muted;
    int         speaker_active;
} AudioState;

void audio_init(void);
const AudioState* audio_get_state(void);
void audio_set_volume(int vol);
int  audio_get_volume(void);
void audio_set_muted(int muted);
int  audio_is_muted(void);
void audio_play_tone(uint32_t freq_hz, uint32_t duration_ms);
void audio_play_chime(void);

#endif
