
#include "gfx.h"

#define GFX_TEXT_BUFFER_SIZE 512

gfx_t *gfx;
static uint8_t get_font_id(font_t font)
{
    uint8_t font_id = FONT_AT01;
    if (font == REGULAR_0_6X)
    {
        font_id = FONT_AT01_0_6X;
    }
    else if (font == REGULAR_0_8X)
    {
        font_id = FONT_AT01_0_8X;
    }
    else if (font == SUMMERCAMPN64_1X)
    {
        font_id = FONT_SUMMERCAMPN64_1X;
    }
    return font_id;
}

void gfx_init(void)
{
    /* Setup state */
    gfx = malloc(sizeof(gfx_t));
    gfx->scale = 1.0f;
    gfx->disp = NULL;

    /* Set up the display and RDP subsystems */
    display_init(RESOLUTION_320x240, DEPTH_16_BPP, 3, GAMMA_NONE, FILTERS_RESAMPLE);
    rdpq_init();
    /* Load custom fonts for text rendering */
    rdpq_font_t *font_1x = rdpq_font_load("rom:/fonts/at01-1x.font64");
    rdpq_font_t *font_0_6x = rdpq_font_load("rom:/fonts/at01-0.6x.font64");
    rdpq_font_t *font_0_8x = rdpq_font_load("rom:/fonts/at01-0.8x.font64");
    rdpq_font_t *summercamp_font_1x = rdpq_font_load("rom:/fonts/summercampn64-1x.font64");
    rdpq_font_style(font_1x, 0, &(rdpq_fontstyle_t){.color = RGBA32(255, 255, 255, 255)});
    rdpq_font_style(font_1x, 1, &(rdpq_fontstyle_t){.color = RGBA32(0, 0, 0, 255)});
    rdpq_font_style(font_0_6x, 0, &(rdpq_fontstyle_t){.color = RGBA32(255, 255, 255, 255)});
    rdpq_font_style(font_0_6x, 1, &(rdpq_fontstyle_t){.color = RGBA32(0, 0, 0, 255)});
    rdpq_font_style(font_0_8x, 0, &(rdpq_fontstyle_t){.color = RGBA32(255, 255, 255, 255)});
    rdpq_font_style(font_0_8x, 1, &(rdpq_fontstyle_t){.color = RGBA32(0, 0, 0, 255)});
    rdpq_font_style(summercamp_font_1x, 0, &(rdpq_fontstyle_t){.color = RGBA32(255, 255, 255, 255)});
    rdpq_font_style(summercamp_font_1x, 1, &(rdpq_fontstyle_t){.color = RGBA32(0, 0, 0, 255)});

    rdpq_text_register_font(FONT_AT01, font_1x);
    rdpq_text_register_font(FONT_AT01_0_6X, font_0_6x);
    rdpq_text_register_font(FONT_AT01_0_8X, font_0_8x);
    rdpq_text_register_font(FONT_SUMMERCAMPN64_1X, summercamp_font_1x);
    gfx->width = display_get_width();
    gfx->height = display_get_height();
}

void gfx_display_lock(void)
{
    /* Grab a render buffer */
    surface_t *disp = display_get();
    rdpq_attach_clear(disp, NULL);
    gfx->disp = disp;
    rdpq_set_mode_standard();
    rdpq_mode_combiner(RDPQ_COMBINER_TEX);
    rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
    rdpq_mode_alphacompare(1);
}

void gfx_attach_rdp(void)
{
    if (!rdpq_is_attached() && gfx->disp)
    {
        /* Attach RDP to display - RDPQ handles sync automatically */
        rdpq_attach(gfx->disp, NULL);
    }
}

void gfx_printf(font_t font, int x, int y, const char *fmt, ...)
{
    uint8_t font_id = get_font_id(font);

    va_list args;
    va_start(args, fmt);
    rdpq_text_vprintf(NULL, font_id, GFX_SCALE(x), gfx->height - (GFX_SCALE(y) * 1), fmt, args);
    va_end(args);
}

void gfx_printf_center(font_t font, int y, const char *fmt, ...)
{
    uint8_t font_id = get_font_id(font);
    char buffer[GFX_TEXT_BUFFER_SIZE];

    va_list args;
    va_start(args, fmt);
    vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);

    rdpq_textparms_t parms = {
        .width = gfx->width,
        .align = ALIGN_CENTER,
        .wrap = WRAP_NONE,
    };

    rdpq_text_print(&parms, font_id, 0, gfx->height - (GFX_SCALE(y) * 1), buffer);
}
