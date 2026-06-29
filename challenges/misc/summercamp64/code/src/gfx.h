#include <libdragon.h>
#include <stdarg.h>

#ifndef __SC_GFX_H
#define __SC_GFX_H

/* Font IDs for RDPQ text rendering */
#define FONT_AT01 1
#define FONT_AT01_0_6X 2
#define FONT_AT01_0_8X 3
#define FONT_SUMMERCAMPN64_1X 4

/* Graphics definitions */

#define GFX_BASE_WIDTH 320
#define GFX_BASE_HEIGHT 240

typedef struct gfx_s
{
    // Setup state
    int width;
    int height;
    float scale;
    surface_t *disp;
} gfx_t;

extern gfx_t *gfx;

typedef enum font_e
{
    REGULAR_1X,
    REGULAR_0_6X,
    REGULAR_0_8X,
    SUMMERCAMPN64_1X,

} font_t;
/* Scale a value by the current graphics scale factor */
#define GFX_SCALE(v) ((int)((v) * gfx->scale))
#define GFX_SCALEF(v) ((v) * gfx->scale)

/* Graphics functions */

void gfx_init(void);

void gfx_display_lock(void);

void gfx_attach_rdp(void);

void gfx_printf(font_t font, int x, int y, const char *fmt, ...);
void gfx_printf_center(font_t font, int y, const char *fmt, ...);
#endif
