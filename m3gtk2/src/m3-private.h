/*
 * m3-private.h - helpers shared by the widget implementations.
 */

#ifndef M3_PRIVATE_H
#define M3_PRIVATE_H

#include "m3/m3.h"

#include <math.h>

/* Colour shortcut against the process-wide theme. */
static inline M3Color
m3c (M3ColorRole role)
{
  return m3_theme_color (m3_theme_get_default (), role);
}

static inline M3Color
m3c_a (M3ColorRole role, gdouble alpha)
{
  return m3_color_alpha (m3c (role), alpha);
}

static inline PangoFontDescription *
m3f (M3TypeStyle style)
{
  return m3_theme_font (m3_theme_get_default (), style);
}

/* Repaint when the theme changes. */
static inline void
m3_theme_follow (GtkWidget *widget)
{
  g_signal_connect_swapped (m3_theme_get_default (), "changed",
                            G_CALLBACK (gtk_widget_queue_draw), widget);
}

static inline void
m3_theme_unfollow (GtkWidget *widget)
{
  g_signal_handlers_disconnect_by_func (m3_theme_get_default (),
                                        G_CALLBACK (gtk_widget_queue_draw),
                                        widget);
}

/* Standard setup for a widget that paints on its parent's window. */
static inline void
m3_widget_init_visual (GtkWidget *widget)
{
  gtk_widget_set_has_window (widget, FALSE);
  gtk_widget_set_redraw_on_allocate (widget, TRUE);
}

static inline gboolean
m3_widget_enabled (GtkWidget *widget)
{
  return GTK_WIDGET_SENSITIVE (widget) && GTK_WIDGET_IS_SENSITIVE (widget);
}

/*
 * In GTK2 a widget's allocation is already expressed in the coordinate
 * system of the GdkWindow it is painted on, so a windowless widget can
 * paint at (0,0) after translating to its own origin.
 */
static inline void
m3_widget_window_offset (GtkWidget *widget, GdkWindow *window, gint *x, gint *y)
{
  /* A GtkAllocation is relative to the window of the widget's parent.  For
   * a windowless widget that is the GdkWindow it paints on, which is
   * exactly the origin we translate to. */
  if (x) *x = widget->allocation.x;
  if (y) *y = widget->allocation.y;
}

/* Begin painting a windowless widget's own rect. */
static inline cairo_t *
m3_widget_cairo (GtkWidget *widget, GdkEventExpose *event)
{
  cairo_t *cr = gdk_cairo_create (event->window);
  gint ox, oy;

  m3_widget_window_offset (widget, event->window, &ox, &oy);


  cairo_translate (cr, ox, oy);
  cairo_rectangle (cr, 0, 0, widget->allocation.width, widget->allocation.height);
  cairo_clip (cr);

  return cr;
}

/* 2px keyboard focus ring, drawn outside the shape. */
void m3_draw_focus_ring (cairo_t *cr, gdouble x, gdouble y,
                         gdouble w, gdouble h, gdouble radius);

/* Small helper used by several widgets to build a layout. */
PangoLayout *m3_widget_layout (cairo_t *cr, const gchar *text, PangoFontDescription *font);

#endif /* M3_PRIVATE_H */
