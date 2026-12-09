#ifndef process
#define process

#include <alsa/asoundlib.h>
#include "ringbuffer.h"
#include <stdatomic.h>

extern ringbuffer rb;
extern snd_pcm_t *capture_handle;
extern snd_pcm_hw_params_t *hw_params;
extern snd_pcm_format_t format;
extern atomic_bool keep_recording;

void *listen(void *arg);
void *to_disk(void *arg);
#endif