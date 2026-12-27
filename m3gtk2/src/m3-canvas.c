/* m3-canvas.c - rounded shapes, elevation shadows, text and icon painting */

#include "m3/m3-canvas.h"

#include <math.h>
#include <string.h>

void
m3_canvas_rounded_rect_varying (cairo_t *cr, gdouble x, gdouble y,
                                gdouble w, gdouble h,
                                gdouble tl, gdouble tr, gdouble br, gdouble bl)
{
  gdouble max_r = MIN (w, h) * 0.5;

  tl = CLAMP (tl, 0.0, max_r);
  tr = CLAMP (tr, 0.0, max_r);
  br = CLAMP (br, 0.0, max_r);
  bl = CLAMP (bl, 0.0, max_r);

  if (w <= 0 || h <= 0)
    return;

  cairo_new_path (cr);
  cairo_new_sub_path (cr);

  cairo_arc (cr, x + w - tr, y + tr, tr, -M_PI_2, 0);
  cairo_arc (cr, x + w - br, y + h - br, br, 0, M_PI_2);
  cairo_arc (cr, x + bl, y + h - bl, bl, M_PI_2, M_PI);
  cairo_arc (cr, x + tl, y + tl, tl, M_PI, 3 * M_PI_2);
  cairo_close_path (cr);
}

void
m3_canvas_rounded_rect (cairo_t *cr, gdouble x, gdouble y,
                        gdouble w, gdouble h, gdouble radius)
{
  m3_canvas_rounded_rect_varying (cr, x, y, w, h, radius, radius, radius, radius);
}

void
m3_canvas_fill_rounded_varying (cairo_t *cr, M3Color color,
                                gdouble x, gdouble y, gdouble w, gdouble h,
                                gdouble tl, gdouble tr, gdouble br, gdouble bl)
{
  m3_canvas_rounded_rect_varying (cr, x, y, w, h, tl, tr, br, bl);
  cairo_set_source_rgba (cr, color.r, color.g, color.b, color.a);
  cairo_fill (cr);
}

void
m3_canvas_fill_rounded (cairo_t *cr, M3Color color,
                        gdouble x, gdouble y, gdouble w, gdouble h, gdouble radius)
{
  m3_canvas_fill_rounded_varying (cr, color, x, y, w, h, radius, radius, radius, radius);
}

void
m3_canvas_stroke_rounded (cairo_t *cr, M3Color color, gdouble line_width,
                          gdouble x, gdouble y, gdouble w, gdouble h, gdouble radius)
{
  /* Keep the stroke inside the given rect. */
  gdouble inset = line_width * 0.5;
  m3_canvas_rounded_rect (cr, x + inset, y + inset,
                          MAX (w - line_width, 0), MAX (h - line_width, 0),
                          MAX (radius - inset, 0));
  cairo_set_source_rgba (cr, color.r, color.g, color.b, color.a);
  cairo_set_line_width (cr, line_width);
  cairo_stroke (cr);
}

/* Box blur on an A8 buffer ---------------------------------------------- */

static void
blur_pass_h (guchar *src, guchar *dst, gint w, gint h, gint stride, gint r)
{
  gint x, y;

  if (r < 1) {
    memcpy (dst, src, (gsize) stride * h);
    return;
  }

  for (y = 0; y < h; y++) {
    guchar *row = src + y * stride;
    guchar *out = dst + y * stride;
    gint sum = 0;
    gint x0, x1;

    for (x = 0; x <= r && x < w; x++)
      sum += row[x];

    for (x = 0; x < w; x++) {
      x0 = x - r;
      x1 = x + r + 1;
      if (x1 > w) x1 = w;
      if (x0 < 0) x0 = 0;
      out[x] = (guchar) (sum / (x1 - x0));
      /* slide the window */
      if (x + r + 1 < w)
        sum += row[x + r + 1];
      if (x - r >= 0)
        sum -= row[x - r];
    }
  }
}

static void
blur_pass_v (guchar *src, guchar *dst, gint w, gint h, gint stride, gint r)
{
  gint x, y;

  if (r < 1) {
    memcpy (dst, src, (gsize) stride * h);
    return;
  }

  for (x = 0; x < w; x++) {
    gint sum = 0;
    gint y0, y1;

    for (y = 0; y <= r && y < h; y++)
      sum += src[y * stride + x];

    for (y = 0; y < h; y++) {
      y0 = y - r;
      y1 = y + r + 1;
      if (y1 > h) y1 = h;
      if (y0 < 0) y0 = 0;
      dst[y * stride + x] = (guchar) (sum / (y1 - y0));
      if (y + r + 1 < h)
        sum += src[(y + r + 1) * stride + x];
      if (y - r >= 0)
        sum -= src[(y - r) * stride + x];
    }
  }
}

static void
blur_a8 (cairo_surface_t *surface, gint radius)
{
  gint w = cairo_image_surface_get_width (surface);
  gint h = cairo_image_surface_get_height (surface);
  gint stride = cairo_image_surface_get_stride (surface);
  guchar *data = cairo_image_surface_get_data (surface);
  guchar *tmp;

  if (radius < 1 || w < 1 || h < 1)
    return;

  tmp = g_malloc ((gsize) stride * h);

  /* three box passes ~= gaussian */
  for (gint i = 0; i < 3; i++) {
    blur_pass_h (data, tmp, w, h, stride, radius);
    blur_pass_v (tmp, data, w, h, stride, radius);
  }

  g_free (tmp);
}

void
m3_canvas_shadow (cairo_t *cr, gdouble x, gdouble y, gdouble w, gdouble h,
                  gdouble radius, gint level, M3Color color)
{
  static const gdouble dy_table[6]    = { 0, 1, 1, 4, 6, 8 };
  static const gdouble blur_table[6]  = { 0, 3, 6, 8, 11, 14 };
  static const gdouble alpha_table[6] = { 0, 0.16, 0.15, 0.14, 0.13, 0.12 };
  gdouble blur, pad, scale = 0.5;
  gint sw, sh, radius_px;
  cairo_surface_t *surface;
  cairo_t *sc;
  gint level_i;

  if (w <= 0 || h <= 0)
    return;

  level_i = CLAMP (level, 0, 5);
  if (level_i == 0)
    return;

  blur = blur_table[level_i];
  pad = blur * 2.0 + 2.0;

  sw = (gint) ((w + 2 * pad) * scale) + 2;
  sh = (gint) ((h + 2 * pad) * scale) + 2;

  surface = cairo_image_surface_create (CAIRO_FORMAT_A8, sw, sh);
  sc = cairo_create (surface);
  cairo_scale (sc, scale, scale);
  cairo_translate (sc, pad, pad);
  m3_canvas_rounded_rect (sc, 0, 0, w, h, radius);
  cairo_set_source_rgba (sc, 1, 1, 1, 1);
  cairo_fill (sc);
  cairo_destroy (sc);

  cairo_surface_flush (surface);
  radius_px = (gint) MAX (1, blur * scale * 0.8);
  blur_a8 (surface, radius_px);
  cairo_surface_mark_dirty (surface);

  cairo_save (cr);
  cairo_translate (cr, x - pad, y - pad + dy_table[level_i]);
  cairo_scale (cr, 1.0 / scale, 1.0 / scale);
  cairo_set_source_rgba (cr, color.r, color.g, color.b, alpha_table[level_i]);
  cairo_mask_surface (cr, surface, 0, 0);
  cairo_restore (cr);

  cairo_surface_destroy (surface);
}

/* Text ------------------------------------------------------------------ */

static PangoLayout *
make_layout (cairo_t *cr, const gchar *text, PangoFontDescription *font)
{
  PangoLayout *layout = pango_cairo_create_layout (cr);

  pango_layout_set_font_description (layout, font);
  pango_layout_set_text (layout, text ? text : "", -1);
  return layout;
}

gdouble
m3_canvas_text_width (const gchar *text, PangoFontDescription *font)
{
  cairo_surface_t *surface;
  cairo_t *cr;
  PangoLayout *layout;
  gint w, h;

  if (!text || !*text)
    return 0;

  surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, 8, 8);
  cr = cairo_create (surface);
  layout = make_layout (cr, text, font);
  pango_layout_get_pixel_size (layout, &w, &h);
  g_object_unref (layout);
  cairo_destroy (cr);
  cairo_surface_destroy (surface);

  return w;
}

void
m3_canvas_text_extents (const gchar *text, PangoFontDescription *font,
                        gdouble *width, gdouble *height)
{
  cairo_surface_t *surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, 8, 8);
  cairo_t *cr = cairo_create (surface);
  PangoLayout *layout = make_layout (cr, text, font);
  gint w = 0, h = 0;

  pango_layout_get_pixel_size (layout, &w, &h);

  if (width) *width = w;
  if (height) *height = h;

  g_object_unref (layout);
  cairo_destroy (cr);
  cairo_surface_destroy (surface);
}

/* Truncate text with an ellipsis so that it fits max_width. */
static gchar *
ellipsize (const gchar *text, PangoFontDescription *font, gdouble max_width)
{
  gint len, lo = 0, hi, best = 0;
  gchar *cut, *buf;

  if (!text)
    return g_strdup ("");

  if (m3_canvas_text_width (text, font) <= max_width)
    return g_strdup (text);

  len = (gint) g_utf8_strlen (text, -1);
  hi = len;

  while (lo <= hi) {
    gint mid = (lo + hi) / 2;
    gchar *candidate;

    cut = g_utf8_offset_to_pointer (text, mid);
    candidate = g_strdup_printf ("%.*s…", (gint) (cut - text), text);

    if (m3_canvas_text_width (candidate, font) <= max_width) {
      best = mid;
      lo = mid + 1;
    } else {
      hi = mid - 1;
    }
    g_free (candidate);
  }

  cut = g_utf8_offset_to_pointer (text, best);
  buf = g_strdup_printf ("%.*s…", (gint) (cut - text), text);

  return buf;
}

void
m3_canvas_text (cairo_t *cr, const gchar *text, PangoFontDescription *font,
                M3Color color, gdouble x, gdouble y, gdouble w, gdouble h,
                PangoAlignment align)
{
  PangoLayout *layout;
  gchar *shown;
  gint lw, lh;

  if (w <= 0 || !text || !*text)
    return;

  shown = ellipsize (text, font, w);
  layout = make_layout (cr, shown, font);
  pango_layout_set_width (layout, (gint) (w * PANGO_SCALE));
  pango_layout_set_alignment (layout, align);
  pango_layout_set_wrap (layout, PANGO_WRAP_CHAR);
  pango_layout_set_ellipsize (layout, PANGO_ELLIPSIZE_NONE);
  pango_layout_get_pixel_size (layout, &lw, &lh);

  cairo_set_source_rgba (cr, color.r, color.g, color.b, color.a);
  cairo_move_to (cr, x, y + (h - lh) / 2.0);
  pango_cairo_show_layout (cr, layout);

  g_object_unref (layout);
  g_free (shown);
}

void
m3_canvas_text_block (cairo_t *cr, const gchar *text, PangoFontDescription *font,
                      M3Color color, gdouble x, gdouble y, gdouble w, gdouble h,
                      PangoAlignment align)
{
  PangoLayout *layout;

  if (w <= 0 || !text || !*text)
    return;

  layout = make_layout (cr, text, font);
  pango_layout_set_width (layout, (gint) (w * PANGO_SCALE));
  pango_layout_set_alignment (layout, align);
  pango_layout_set_wrap (layout, PANGO_WRAP_WORD_CHAR);
  pango_layout_set_ellipsize (layout, PANGO_ELLIPSIZE_END);

  if (h > 0)
    pango_layout_set_height (layout, (gint) (h * PANGO_SCALE));

  cairo_set_source_rgba (cr, color.r, color.g, color.b, color.a);
  cairo_move_to (cr, x, y);
  pango_cairo_show_layout (cr, layout);

  g_object_unref (layout);
}

/* Icons ----------------------------------------------------------------- */

/* Built-in Material icon set -------------------------------------------- */

static void
icon_source (cairo_t *cr, M3Color color)
{
  cairo_set_source_rgba (cr, color.r, color.g, color.b, color.a);
}

static void
icon_stroke (cairo_t *cr, gdouble width)
{
  cairo_set_line_width (cr, width);
  cairo_set_line_cap (cr, CAIRO_LINE_CAP_ROUND);
  cairo_set_line_join (cr, CAIRO_LINE_JOIN_ROUND);
  cairo_stroke (cr);
}

static const gchar *
icon_alias (const gchar *name)
{
  static const struct { const gchar *from, *to; } aliases[] = {
    { "gtk-add", "add" },
    { "gtk-close", "close" },
    { "gtk-cancel", "close" },
    { "gtk-quit", "close" },
    { "gtk-ok", "check" },
    { "gtk-apply", "check" },
    { "gtk-home", "home" },
    { "gtk-search", "search" },
    { "gtk-find", "search" },
    { "gtk-preferences", "settings" },
    { "gtk-info", "info" },
    { "gtk-dialog-info", "info" },
    { "gtk-about", "info" },
    { "gtk-edit", "edit" },
    { "gtk-delete", "delete" },
    { "gtk-remove", "delete" },
    { "gtk-refresh", "refresh" },
    { "gtk-media-play", "play_arrow" },
    { "gtk-go-forward", "arrow_forward" },
    { "gtk-go-back", "arrow_back" },
    { "gtk-dialog-warning", "warning" },
    { "gtk-dialog-error", "warning" },
    { "gtk-open", "folder" },
    { "gtk-select-color", "palette" },
    { "gtk-index", "menu" },
    { "object-select", "check" }
  };

  for (guint i = 0; i < G_N_ELEMENTS (aliases); i++) {
    if (g_strcmp0 (name, aliases[i].from) == 0)
      return aliases[i].to;
  }

  return name;
}

/*
 * Draws a 24x24 Material-style glyph.  Everything is vector art, so the
 * icons stay crisp at any size and never depend on an icon theme.
 */
static gboolean
builtin_icon (cairo_t *cr, const gchar *name, M3Color color,
              gdouble size, gdouble x, gdouble y)
{
  const gchar *n = icon_alias (name);
  gboolean found = TRUE;

  cairo_new_path (cr);
  cairo_save (cr);
  cairo_translate (cr, x, y);
  cairo_scale (cr, size / 24.0, size / 24.0);
  icon_source (cr, color);
  cairo_set_line_width (cr, 2.0);
  cairo_set_line_cap (cr, CAIRO_LINE_CAP_ROUND);
  cairo_set_line_join (cr, CAIRO_LINE_JOIN_ROUND);

  if (g_strcmp0 (n, "home") == 0) {
    cairo_move_to (cr, 4, 11);
    cairo_line_to (cr, 12, 4);
    cairo_line_to (cr, 20, 11);
    cairo_line_to (cr, 20, 20);
    cairo_line_to (cr, 14, 20);
    cairo_line_to (cr, 14, 14);
    cairo_line_to (cr, 10, 14);
    cairo_line_to (cr, 10, 20);
    cairo_line_to (cr, 4, 20);
    cairo_close_path (cr);
    cairo_fill (cr);
  } else if (g_strcmp0 (n, "search") == 0) {
    cairo_arc (cr, 10.5, 10.5, 6.0, 0, 2 * M_PI);
    icon_stroke (cr, 2.0);
    cairo_move_to (cr, 15.2, 15.2);
    cairo_line_to (cr, 20, 20);
    icon_stroke (cr, 2.0);
  } else if (g_strcmp0 (n, "menu") == 0) {
    cairo_move_to (cr, 4, 6);  cairo_line_to (cr, 20, 6);
    cairo_move_to (cr, 4, 12); cairo_line_to (cr, 20, 12);
    cairo_move_to (cr, 4, 18); cairo_line_to (cr, 20, 18);
    icon_stroke (cr, 2.0);
  } else if (g_strcmp0 (n, "add") == 0) {
    cairo_move_to (cr, 12, 5);  cairo_line_to (cr, 12, 19);
    cairo_move_to (cr, 5, 12);  cairo_line_to (cr, 19, 12);
    icon_stroke (cr, 2.0);
  } else if (g_strcmp0 (n, "close") == 0) {
    cairo_move_to (cr, 6, 6);   cairo_line_to (cr, 18, 18);
    cairo_move_to (cr, 18, 6);  cairo_line_to (cr, 6, 18);
    icon_stroke (cr, 2.0);
  } else if (g_strcmp0 (n, "check") == 0) {
    cairo_move_to (cr, 5, 12.5);
    cairo_line_to (cr, 10, 17.5);
    cairo_line_to (cr, 19, 7);
    icon_stroke (cr, 2.2);
  } else if (g_strcmp0 (n, "settings") == 0) {
    /* gear: 8 trapezoid teeth on a 7.2 base radius, meshed outline */
    for (gint i = 0; i < 8; i++) {
      gdouble a = i * M_PI / 4.0;
      gdouble d = M_PI / 20.0;              /* tooth half width */
      gdouble v = M_PI / 8.0 - d;           /* valley half width */

      if (i == 0)
        cairo_move_to (cr, 12 + cos (a - v) * 7.0, 12 + sin (a - v) * 7.0);
      else
        cairo_line_to (cr, 12 + cos (a - v) * 7.0, 12 + sin (a - v) * 7.0);

      cairo_line_to (cr, 12 + cos (a - d) * 9.6, 12 + sin (a - d) * 9.6);
      cairo_line_to (cr, 12 + cos (a + d) * 9.6, 12 + sin (a + d) * 9.6);
      cairo_line_to (cr, 12 + cos (a + v) * 7.0, 12 + sin (a + v) * 7.0);
    }
    cairo_close_path (cr);
    icon_stroke (cr, 1.8);

    cairo_arc (cr, 12, 12, 3.0, 0, 2 * M_PI);
    icon_stroke (cr, 1.8);
  } else if (g_strcmp0 (n, "info") == 0) {
    cairo_arc (cr, 12, 12, 9, 0, 2 * M_PI);
    icon_stroke (cr, 2.0);
    cairo_move_to (cr, 12, 11); cairo_line_to (cr, 12, 17);
    icon_stroke (cr, 2.0);
    cairo_arc (cr, 12, 7.5, 1.2, 0, 2 * M_PI);
    cairo_fill (cr);
  } else if (g_strcmp0 (n, "edit") == 0) {
    cairo_move_to (cr, 4, 20);
    cairo_line_to (cr, 5, 15);
    cairo_line_to (cr, 15, 5);
    cairo_line_to (cr, 19, 9);
    cairo_line_to (cr, 9, 19);
    cairo_close_path (cr);
    cairo_fill (cr);
  } else if (g_strcmp0 (n, "delete") == 0) {
    cairo_move_to (cr, 5, 7);  cairo_line_to (cr, 19, 7);
    cairo_move_to (cr, 7, 7);  cairo_line_to (cr, 7, 20);
    cairo_line_to (cr, 17, 20); cairo_line_to (cr, 17, 7);
    cairo_move_to (cr, 9, 7);  cairo_line_to (cr, 9, 4);
    cairo_line_to (cr, 15, 4); cairo_line_to (cr, 15, 7);
    cairo_move_to (cr, 10.5, 10); cairo_line_to (cr, 10.5, 17);
    cairo_move_to (cr, 13.5, 10); cairo_line_to (cr, 13.5, 17);
    icon_stroke (cr, 1.8);
  } else if (g_strcmp0 (n, "refresh") == 0) {
    cairo_arc (cr, 12, 12, 7.5, -M_PI * 0.15, M_PI * 1.45);
    icon_stroke (cr, 2.0);
    cairo_move_to (cr, 12.5, 2.5);
    cairo_line_to (cr, 17, 6);
    cairo_line_to (cr, 12.5, 9);
    cairo_close_path (cr);
    cairo_fill (cr);
  } else if (g_strcmp0 (n, "play_arrow") == 0) {
    cairo_move_to (cr, 8, 5);
    cairo_line_to (cr, 19, 12);
    cairo_line_to (cr, 8, 19);
    cairo_close_path (cr);
    cairo_fill (cr);
  } else if (g_strcmp0 (n, "arrow_forward") == 0) {
    cairo_move_to (cr, 4, 12); cairo_line_to (cr, 20, 12);
    cairo_move_to (cr, 14, 6); cairo_line_to (cr, 20, 12);
    cairo_line_to (cr, 14, 18);
    icon_stroke (cr, 2.0);
  } else if (g_strcmp0 (n, "arrow_back") == 0) {
    cairo_move_to (cr, 20, 12); cairo_line_to (cr, 4, 12);
    cairo_move_to (cr, 10, 6); cairo_line_to (cr, 4, 12);
    cairo_line_to (cr, 10, 18);
    icon_stroke (cr, 2.0);
  } else if (g_strcmp0 (n, "person") == 0) {
    cairo_arc (cr, 12, 8, 4, 0, 2 * M_PI);
    cairo_fill (cr);
    cairo_move_to (cr, 4, 20);
    cairo_curve_to (cr, 4, 15, 8, 13, 12, 13);
    cairo_curve_to (cr, 16, 13, 20, 15, 20, 20);
    cairo_close_path (cr);
    cairo_fill (cr);
  } else if (g_strcmp0 (n, "mail") == 0) {
    cairo_rectangle (cr, 3, 5, 18, 14);
    icon_stroke (cr, 1.8);
    cairo_move_to (cr, 3.5, 6.5);
    cairo_line_to (cr, 12, 13);
    cairo_line_to (cr, 20.5, 6.5);
    icon_stroke (cr, 1.6);
  } else if (g_strcmp0 (n, "more_vert") == 0) {
    for (gint i = 0; i < 3; i++) {
      cairo_arc (cr, 12, 5 + i * 7, 1.8, 0, 2 * M_PI);
      cairo_fill (cr);
    }
  } else if (g_strcmp0 (n, "favorite") == 0) {
    cairo_move_to (cr, 12, 20);
    cairo_curve_to (cr, 4, 14, 3, 8.5, 6.5, 6);
    cairo_curve_to (cr, 9, 4.3, 11, 6, 12, 7.5);
    cairo_curve_to (cr, 13, 6, 15, 4.3, 17.5, 6);
    cairo_curve_to (cr, 21, 8.5, 20, 14, 12, 20);
    cairo_close_path (cr);
    cairo_fill (cr);
  } else if (g_strcmp0 (n, "warning") == 0) {
    cairo_move_to (cr, 12, 3.5);
    cairo_line_to (cr, 22, 20);
    cairo_line_to (cr, 2, 20);
    cairo_close_path (cr);
    icon_stroke (cr, 1.8);
    cairo_move_to (cr, 12, 9); cairo_line_to (cr, 12, 14);
    icon_stroke (cr, 2.0);
    cairo_arc (cr, 12, 17, 1.1, 0, 2 * M_PI);
    cairo_fill (cr);
  } else if (g_strcmp0 (n, "folder") == 0) {
    cairo_move_to (cr, 3, 6);
    cairo_line_to (cr, 9.5, 6);
    cairo_line_to (cr, 11.5, 8.5);
    cairo_line_to (cr, 21, 8.5);
    cairo_line_to (cr, 21, 19);
    cairo_line_to (cr, 3, 19);
    cairo_close_path (cr);
    icon_stroke (cr, 1.8);
  } else if (g_strcmp0 (n, "palette") == 0) {
    cairo_arc (cr, 12, 12, 9, 0, 2 * M_PI);
    icon_stroke (cr, 1.8);
    cairo_arc (cr, 8, 9, 1.4, 0, 2 * M_PI);  cairo_fill (cr);
    cairo_arc (cr, 15.5, 9, 1.4, 0, 2 * M_PI); cairo_fill (cr);
    cairo_arc (cr, 9.5, 15.5, 1.4, 0, 2 * M_PI); cairo_fill (cr);
    cairo_arc (cr, 16, 15, 1.4, 0, 2 * M_PI); cairo_fill (cr);
  } else if (g_strcmp0 (n, "dark_mode") == 0) {
    cairo_save (cr);
    cairo_arc (cr, 12, 12, 8, 0, 2 * M_PI);
    cairo_clip (cr);
    cairo_arc (cr, 12, 12, 8, 0, 2 * M_PI);
    cairo_fill (cr);
    cairo_set_operator (cr, CAIRO_OPERATOR_CLEAR);
    cairo_arc (cr, 16.5, 8.5, 7, 0, 2 * M_PI);
    cairo_fill (cr);
    cairo_restore (cr);
  } else if (g_strcmp0 (n, "light_mode") == 0) {
    cairo_arc (cr, 12, 12, 4.2, 0, 2 * M_PI);
    cairo_fill (cr);
    for (gint i = 0; i < 8; i++) {
      gdouble a = i * M_PI / 4.0;
      cairo_move_to (cr, 12 + cos (a) * 6.8, 12 + sin (a) * 6.8);
      cairo_line_to (cr, 12 + cos (a) * 9.6, 12 + sin (a) * 9.6);
    }
    icon_stroke (cr, 1.8);
  } else if (g_strcmp0 (n, "visibility") == 0) {
    cairo_move_to (cr, 2, 12);
    cairo_curve_to (cr, 6, 5.5, 18, 5.5, 22, 12);
    cairo_curve_to (cr, 18, 18.5, 6, 18.5, 2, 12);
    cairo_close_path (cr);
    icon_stroke (cr, 1.8);
    cairo_arc (cr, 12, 12, 2.8, 0, 2 * M_PI);
    cairo_fill (cr);
  } else if (g_strcmp0 (n, "visibility_off") == 0) {
    cairo_move_to (cr, 2.5, 12);
    cairo_curve_to (cr, 6.5, 6.5, 17.5, 6.5, 21.5, 12);
    cairo_curve_to (cr, 17.5, 17.5, 6.5, 17.5, 2.5, 12);
    cairo_close_path (cr);
    icon_stroke (cr, 1.8);
    cairo_arc (cr, 12, 12, 2.6, 0, 2 * M_PI);
    cairo_fill (cr);
    cairo_move_to (cr, 4, 4); cairo_line_to (cr, 20, 20);
    icon_stroke (cr, 1.8);
  } else if (g_strcmp0 (n, "star") == 0) {
    for (gint i = 0; i < 10; i++) {
      gdouble a = -M_PI / 2 + i * M_PI / 5;
      gdouble r = (i % 2 == 0) ? 9.0 : 4.0;
      gdouble px = 12 + cos (a) * r, py = 12 + sin (a) * r;
      if (i == 0) cairo_move_to (cr, px, py); else cairo_line_to (cr, px, py);
    }
    cairo_close_path (cr);
    cairo_fill (cr);
  } else if (g_strcmp0 (n, "download") == 0) {
    cairo_move_to (cr, 12, 4); cairo_line_to (cr, 12, 15);
    cairo_move_to (cr, 7, 10.5); cairo_line_to (cr, 12, 15.5);
    cairo_line_to (cr, 17, 10.5);
    cairo_move_to (cr, 4, 19.5); cairo_line_to (cr, 20, 19.5);
    icon_stroke (cr, 2.0);
  } else if (g_strcmp0 (n, "share") == 0) {
    cairo_arc (cr, 6, 12, 2.2, 0, 2 * M_PI); cairo_fill (cr);
    cairo_arc (cr, 18, 6, 2.2, 0, 2 * M_PI); cairo_fill (cr);
    cairo_arc (cr, 18, 18, 2.2, 0, 2 * M_PI); cairo_fill (cr);
    cairo_move_to (cr, 8, 11); cairo_line_to (cr, 16, 7);
    cairo_move_to (cr, 8, 13); cairo_line_to (cr, 16, 17);
    icon_stroke (cr, 1.6);
  } else if (g_strcmp0 (n, "lock") == 0) {
    cairo_rectangle (cr, 5, 10.5, 14, 10);
    icon_stroke (cr, 1.8);
    cairo_arc (cr, 12, 10.5, 4.5, M_PI, 2 * M_PI);
    icon_stroke (cr, 1.8);
    cairo_arc (cr, 12, 15.5, 1.3, 0, 2 * M_PI);
    cairo_fill (cr);
  } else if (g_strcmp0 (n, "calendar") == 0) {
    cairo_rectangle (cr, 3.5, 5.5, 17, 15);
    icon_stroke (cr, 1.8);
    cairo_move_to (cr, 3.5, 10); cairo_line_to (cr, 20.5, 10);
    cairo_move_to (cr, 8, 3.5);  cairo_line_to (cr, 8, 7);
    cairo_move_to (cr, 16, 3.5); cairo_line_to (cr, 16, 7);
    icon_stroke (cr, 1.8);
  } else {
    found = FALSE;
  }

  cairo_restore (cr);
  return found;
}


gboolean
m3_canvas_icon (cairo_t *cr, const gchar *icon_name, gdouble size,
                M3Color color, gdouble x, gdouble y)
{
  GtkIconTheme *theme;
  GdkPixbuf *pixbuf;
  cairo_surface_t *surface;
  cairo_t *sc;
  gint w, h;

  if (!icon_name || !*icon_name)
    return FALSE;

  if (builtin_icon (cr, icon_name, color, size, x, y))
    return TRUE;

  theme = gtk_icon_theme_get_default ();
  pixbuf = gtk_icon_theme_load_icon (theme, icon_name, (gint) size, 0, NULL);

  if (!pixbuf) {
    /* try the symbolic variant as a fallback */
    gchar *sym = g_strdup_printf ("%s-symbolic", icon_name);
    pixbuf = gtk_icon_theme_load_icon (theme, sym, (gint) size, 0, NULL);
    g_free (sym);
  }

  if (!pixbuf)
    return FALSE;

  w = gdk_pixbuf_get_width (pixbuf);
  h = gdk_pixbuf_get_height (pixbuf);

  surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, w, h);
  sc = cairo_create (surface);
  gdk_cairo_set_source_pixbuf (sc, pixbuf, 0, 0);

  /* Use the pixbuf's alpha as a mask so the icon takes the theme colour. */
  cairo_paint (sc);
  cairo_destroy (sc);

  cairo_save (cr);
  cairo_translate (cr, x + (size - w) / 2.0, y + (size - h) / 2.0);
  cairo_set_source_rgba (cr, color.r, color.g, color.b, color.a);
  cairo_mask_surface (cr, surface, 0, 0);
  cairo_restore (cr);

  cairo_surface_destroy (surface);
  g_object_unref (pixbuf);

  return TRUE;
}
