#include "sfx.h"

#define SFX_SAMPLE_RATE 44100
#define SFX_NUM_BUFFERS 6

static wav64_t SFX_CACHE[SFX_ID_COUNT];
static const char *const SFX_FILES[SFX_ID_COUNT] = {
    "sfx/die.wav64",
    "sfx/hit.wav64",
    "sfx/win.wav64",
    "sfx/unlock.wav64",
    "sfx/level1.wav64",
    "sfx/level2.wav64",
    "sfx/level3.wav64",
    "sfx/multiplayer.wav64",
};


void sfx_init(void)
{
    audio_init(SFX_SAMPLE_RATE, SFX_NUM_BUFFERS);
    audio_write_silence();
    mixer_init(SFX_NUM_BUFFERS);

    for (size_t i = 0; i < SFX_ID_COUNT; i++)
    {
        wav64_open(&SFX_CACHE[i], SFX_FILES[i]);

        if (i >= MUSIC_LEVEL1 && i <= MUSIC_MULTIPLAYER)
        {
            wav64_set_loop(&SFX_CACHE[i], true);
        }
    }
}

void sfx_play(sfx_id_t sfx_id)
{
    mixer_ch_play(sfx_id, &SFX_CACHE[sfx_id].wave);
}

void music_play(sfx_id_t music_id)
{
    mixer_ch_set_vol(MUSIC_LEVEL1, 0.35f, 0.35f);
    mixer_ch_play(MUSIC_LEVEL1, &SFX_CACHE[music_id].wave);
}

void music_stop()
{
    mixer_ch_stop(MUSIC_LEVEL1);
}