#ifndef __SC_SFX_H
#define __SC_SFX_H

#include <libdragon.h>



typedef enum
{
    SFX_DIE,
    SFX_HIT,
    SFX_WIN,
    SFX_UNLOCK,
    MUSIC_LEVEL1,
    MUSIC_LEVEL2,
    MUSIC_LEVEL3,
    MUSIC_MULTIPLAYER,
    SFX_ID_COUNT,
    NO_MUSIC,
} sfx_id_t;

/* Sound FX functions */

void sfx_init(void);

void sfx_play(sfx_id_t sfx_id);

void music_play(sfx_id_t music_id);

void music_stop();


#endif