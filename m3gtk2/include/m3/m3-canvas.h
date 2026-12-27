/*
 * m3-canvas.h - small cairo painting toolkit used by every m3 widget.
 *
 * Shapes follow the Material 3 shape scale, shadows approximate the M3
 * elevation levels, and text is rendered with the theme's type scale.
 */

#ifndef M3_CANVAS_H
#define M3_CANVAS_H

#include <gtk/gtk.h>
#include <cairo.h>

#include "m3-color.h"

G_BEGIN_DECLS

/* Shapes ---------------------------------------------------------------- */

void m3_canvas_rounded_rect          (cairo_t *cr, gdouble x, gdouble y,
                                      gdouble w, gdouble h, gdouble radius);
void m3_canvas_rounded_rect_varying  (cairo_t *cr, gdouble x, gdouble y,
                                      gdouble w, gdouble h,
                                      gdouble tl, gdouble tr,
                                      gdouble br, gdouble bl);
void m3_canvas_fill_rounded          (cairo_t *cr, M3Color color,
                                      gdouble x, gdouble y, gdouble w, gdouble h,
                                      gdouble radius);
void m3_canvas_fill_rounded_varying  (cairo_t *cr, M3Color color,
                                      gdouble x, gdouble y, gdouble w, gdouble h,
                                      gdouble tl, gdouble tr,
                                      gdouble br, gdouble bl);
void m3_canvas_stroke_rounded        (cairo_t *cr, M3Color color, gdouble line_width,
                                      gdouble x, gdouble y, gdouble w, gdouble h,
                                      gdouble radius);

/* Elevation 0..5; draws a soft shadow behind the given rect. */
void m3_canvas_shadow                (cairo_t *cr, gdouble x, gdouble y,
                                      gdouble w, gdouble h, gdouble radius,
                                      gint level, M3Color color);

/* Text ------------------------------------------------------------------ */

/* Single line, vertically centred, ellipsized to w. */
void m3_canvas_text                  (cairo_t *cr, const gchar *text,
                                      PangoFontDescription *font, M3Color color,
                                      gdouble x, gdouble y, gdouble w, gdouble h,
                                      PangoAlignment align);
/* Multi line block, top aligned, ellipsized when it overflows h. */
void m3_canvas_text_block            (cairo_t *cr, const gchar *text,
                                      PangoFontDescription *font, M3Color color,
                                      gdouble x, gdouble y, gdouble w, gdouble h,
                                      PangoAlignment align);
gdouble m3_canvas_text_width         (const gchar *text, PangoFontDescription *font);
void    m3_canvas_text_extents       (const gchar *text, PangoFontDescription *font,
                                      gdouble *width, gdouble *height);

/* Icons ----------------------------------------------------------------- */

/* Loads icon_name from the icon theme and paints it flat in `color`.
 * Returns FALSE when the icon is not available. */
gboolean m3_canvas_icon              (cairo_t *cr, const gchar *icon_name,
                                      gdouble size, M3Color color,
                                      gdouble x, gdouble y);

G_END_DECLS

#endif /* M3_CANVAS_H */
