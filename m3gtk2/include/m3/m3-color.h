/*
 * m3-color.h - Material 3 color model
 *
 * Colours are stored as sRGB components in [0,1].  Tonal palettes are
 * generated in CIE LCh(ab) space, which is a close, cheap stand-in for
 * Google's HCT space: both use perceptual lightness as the "tone" and a
 * cylindrical hue/chroma model, so tones land where Material 3 expects.
 *
 * This file has no GTK dependency and can be reused anywhere.
 */

#ifndef M3_COLOR_H
#define M3_COLOR_H

#include <glib.h>

G_BEGIN_DECLS

typedef struct {
  gdouble r, g, b, a;
} M3Color;

/* Construction ---------------------------------------------------------- */

M3Color  m3_color_rgb        (gdouble r, gdouble g, gdouble b);
M3Color  m3_color_rgba       (gdouble r, gdouble g, gdouble b, gdouble a);
M3Color  m3_color_hex        (const gchar *hex);   /* "#6750A4" or "#675" */
M3Color  m3_color_gray       (gdouble tone01);     /* 0 = black, 1 = white  */

/* Manipulation ---------------------------------------------------------- */

M3Color  m3_color_mix        (M3Color a, M3Color b, gdouble t);
M3Color  m3_color_alpha      (M3Color c, gdouble a);
guint32  m3_color_pixel      (M3Color c);          /* 0xRRGGBB            */
gchar   *m3_color_to_string  (M3Color c);          /* "#rrggbb", allocated*/
gboolean m3_color_is_dark    (M3Color c);          /* relative luminance   */
gdouble  m3_color_luminance  (M3Color c);

/* Perceptual conversions ------------------------------------------------ */

void     m3_color_to_lab     (M3Color c, gdouble *L, gdouble *a, gdouble *b);
M3Color  m3_color_from_lab   (gdouble L, gdouble a, gdouble b);
M3Color  m3_color_from_lch   (gdouble L, gdouble C, gdouble h);
gboolean m3_color_in_gamut   (M3Color c);

/* Tonal palette --------------------------------------------------------- */

typedef struct {
  gdouble hue;      /* degrees, 0..360 */
  gdouble chroma;   /* C* in LCh(ab)  */
} M3TonalPalette;

M3TonalPalette m3_palette_from_color (M3Color seed);
M3TonalPalette m3_palette_new        (gdouble hue, gdouble chroma);
M3Color        m3_palette_tone       (const M3TonalPalette *palette, gdouble tone);

G_END_DECLS

#endif /* M3_COLOR_H */
