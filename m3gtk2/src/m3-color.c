/* m3-color.c - see m3-color.h */

#include "m3/m3-color.h"

#include <math.h>
#include <string.h>
#include <stdio.h>

#define DEG (M_PI / 180.0)

M3Color
m3_color_rgb (gdouble r, gdouble g, gdouble b)
{
  M3Color c;
  c.r = CLAMP (r, 0.0, 1.0);
  c.g = CLAMP (g, 0.0, 1.0);
  c.b = CLAMP (b, 0.0, 1.0);
  c.a = 1.0;
  return c;
}

M3Color
m3_color_rgba (gdouble r, gdouble g, gdouble b, gdouble a)
{
  M3Color c = m3_color_rgb (r, g, b);
  c.a = CLAMP (a, 0.0, 1.0);
  return c;
}

M3Color
m3_color_gray (gdouble tone01)
{
  gdouble v = CLAMP (tone01, 0.0, 1.0);
  return m3_color_rgb (v, v, v);
}

static gint
hex_digit (gchar c)
{
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

M3Color
m3_color_hex (const gchar *hex)
{
  gint v[6];
  gint n = 0;

  if (!hex)
    return m3_color_rgb (0, 0, 0);

  if (*hex == '#')
    hex++;

  while (n < 6 && hex[n])
    n++;

  if (n == 3) {
    for (gint i = 0; i < 3; i++) {
      gint d = hex_digit (hex[i]);
      if (d < 0) return m3_color_rgb (0, 0, 0);
      v[i * 2] = v[i * 2 + 1] = d;
    }
  } else if (n >= 6) {
    for (gint i = 0; i < 6; i++) {
      v[i] = hex_digit (hex[i]);
      if (v[i] < 0) return m3_color_rgb (0, 0, 0);
    }
  } else {
    return m3_color_rgb (0, 0, 0);
  }

  return m3_color_rgb ((v[0] * 16 + v[1]) / 255.0,
                       (v[2] * 16 + v[3]) / 255.0,
                       (v[4] * 16 + v[5]) / 255.0);
}

M3Color
m3_color_mix (M3Color a, M3Color b, gdouble t)
{
  t = CLAMP (t, 0.0, 1.0);
  return m3_color_rgba (a.r + (b.r - a.r) * t,
                        a.g + (b.g - a.g) * t,
                        a.b + (b.b - a.b) * t,
                        a.a + (b.a - a.a) * t);
}

M3Color
m3_color_alpha (M3Color c, gdouble a)
{
  c.a = CLAMP (a, 0.0, 1.0);
  return c;
}

guint32
m3_color_pixel (M3Color c)
{
  guint r = (guint) (CLAMP (c.r, 0.0, 1.0) * 255.0 + 0.5);
  guint g = (guint) (CLAMP (c.g, 0.0, 1.0) * 255.0 + 0.5);
  guint b = (guint) (CLAMP (c.b, 0.0, 1.0) * 255.0 + 0.5);
  return (r << 16) | (g << 8) | b;
}

gchar *
m3_color_to_string (M3Color c)
{
  return g_strdup_printf ("#%06x", m3_color_pixel (c));
}

static gdouble
srgb_to_linear (gdouble c)
{
  return c <= 0.04045 ? c / 12.92 : pow ((c + 0.055) / 1.055, 2.4);
}

static gdouble
linear_to_srgb (gdouble c)
{
  return c <= 0.0031308 ? c * 12.92 : 1.055 * pow (c, 1.0 / 2.4) - 0.055;
}

gdouble
m3_color_luminance (M3Color c)
{
  return 0.2126 * srgb_to_linear (c.r)
       + 0.7152 * srgb_to_linear (c.g)
       + 0.0722 * srgb_to_linear (c.b);
}

gboolean
m3_color_is_dark (M3Color c)
{
  return m3_color_luminance (c) < 0.4;
}

/* CIE XYZ (D65) <-> sRGB ------------------------------------------------- */

static const gdouble WHITE_X = 0.95047;
static const gdouble WHITE_Y = 1.00000;
static const gdouble WHITE_Z = 1.08883;

static gdouble
lab_f (gdouble t)
{
  const gdouble eps = 216.0 / 24389.0;
  const gdouble kappa = 24389.0 / 27.0;
  return t > eps ? cbrt (t) : (kappa * t + 16.0) / 116.0;
}

static gdouble
lab_f_inv (gdouble t)
{
  const gdouble eps = 216.0 / 24389.0;
  const gdouble kappa = 24389.0 / 27.0;
  gdouble t3 = t * t * t;
  return t3 > eps ? t3 : (116.0 * t - 16.0) / kappa;
}

void
m3_color_to_lab (M3Color c, gdouble *L, gdouble *A, gdouble *B)
{
  gdouble r = srgb_to_linear (c.r);
  gdouble g = srgb_to_linear (c.g);
  gdouble b = srgb_to_linear (c.b);

  gdouble X = r * 0.4124564 + g * 0.3575761 + b * 0.1804375;
  gdouble Y = r * 0.2126729 + g * 0.7151522 + b * 0.0721750;
  gdouble Z = r * 0.0193339 + g * 0.1191920 + b * 0.9503041;

  gdouble fx = lab_f (X / WHITE_X);
  gdouble fy = lab_f (Y / WHITE_Y);
  gdouble fz = lab_f (Z / WHITE_Z);

  *L = 116.0 * fy - 16.0;
  *A = 500.0 * (fx - fy);
  *B = 200.0 * (fy - fz);
}

M3Color
m3_color_from_lab (gdouble L, gdouble A, gdouble B)
{
  gdouble fy = (L + 16.0) / 116.0;
  gdouble fx = fy + A / 500.0;
  gdouble fz = fy - B / 200.0;

  gdouble X = WHITE_X * lab_f_inv (fx);
  gdouble Y = WHITE_Y * lab_f_inv (fy);
  gdouble Z = WHITE_Z * lab_f_inv (fz);

  gdouble r =  3.2404542 * X - 1.5371385 * Y - 0.4985314 * Z;
  gdouble g = -0.9692660 * X + 1.8760108 * Y + 0.0415560 * Z;
  gdouble b =  0.0556434 * X - 0.2040259 * Y + 1.0572252 * Z;

  return m3_color_rgb (linear_to_srgb (r), linear_to_srgb (g), linear_to_srgb (b));
}

M3Color
m3_color_from_lch (gdouble L, gdouble C, gdouble h)
{
  return m3_color_from_lab (L, C * cos (h * DEG), C * sin (h * DEG));
}

gboolean
m3_color_in_gamut (M3Color c)
{
  const gdouble e = 1e-4;
  return c.r >= -e && c.r <= 1.0 + e &&
         c.g >= -e && c.g <= 1.0 + e &&
         c.b >= -e && c.b <= 1.0 + e;
}

/* Palettes -------------------------------------------------------------- */

M3TonalPalette
m3_palette_new (gdouble hue, gdouble chroma)
{
  M3TonalPalette p;
  p.hue = fmod (hue, 360.0);
  if (p.hue < 0)
    p.hue += 360.0;
  p.chroma = MAX (chroma, 0.0);
  return p;
}

M3TonalPalette
m3_palette_from_color (M3Color seed)
{
  gdouble L, A, B;
  m3_color_to_lab (seed, &L, &A, &B);
  return m3_palette_new (atan2 (B, A) / DEG, sqrt (A * A + B * B));
}

/*
 * Material 3 palettes keep chroma roughly constant and let the gamut
 * boundary clip it.  We reproduce that by binary-searching the largest
 * in-gamut chroma for the requested tone.
 */
M3Color
m3_palette_tone (const M3TonalPalette *palette, gdouble tone)
{
  gdouble t = CLAMP (tone, 0.0, 100.0);
  gdouble lo = 0.0, hi = MAX (palette->chroma, 0.0);
  M3Color best = m3_color_from_lab (t, 0.0, 0.0);

  if (hi < 0.001)
    return best;

  /* 18 iterations gives ~0.01 chroma accuracy. */
  for (gint i = 0; i < 18; i++) {
    gdouble mid = (lo + hi) * 0.5;
    M3Color c = m3_color_from_lch (t, mid, palette->hue);
    if (m3_color_in_gamut (c)) {
      lo = mid;
      best = c;
    } else {
      hi = mid;
    }
  }

  return best;
}
