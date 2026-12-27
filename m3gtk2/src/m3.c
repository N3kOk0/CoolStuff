/* m3.c - library entry points and small shared helpers */

#include "m3/m3.h"
#include "m3-private.h"

void
m3_init (void)
{
  m3_theme_apply_gtk (m3_theme_get_default ());
}

void
m3_draw_focus_ring (cairo_t *cr, gdouble x, gdouble y,
                    gdouble w, gdouble h, gdouble radius)
{
  M3Color color = m3c (M3_COLOR_PRIMARY);

  cairo_save (cr);
  m3_canvas_rounded_rect (cr, x - 2, y - 2, w + 4, h + 4, radius + 2);
  cairo_set_source_rgba (cr, color.r, color.g, color.b, 0.8);
  cairo_set_line_width (cr, 2);
  cairo_stroke (cr);
  cairo_restore (cr);
}

PangoLayout *
m3_widget_layout (cairo_t *cr, const gchar *text, PangoFontDescription *font)
{
  PangoLayout *layout = pango_cairo_create_layout (cr);

  pango_layout_set_font_description (layout, font);
  pango_layout_set_text (layout, text ? text : "", -1);

  return layout;
}
