/* m3-progress.c - linear and circular progress indicators */

#include "m3/m3-progress.h"
#include "m3/m3-theme.h"
#include "m3/m3-canvas.h"

#include "m3-private.h"

#include <math.h>

static void m3_progress_class_init (M3ProgressClass *klass);
static void m3_progress_init (M3Progress *self);
static void m3_progress_size_request (GtkWidget *widget, GtkRequisition *requisition);
static gboolean m3_progress_expose (GtkWidget *widget, GdkEventExpose *event);

G_DEFINE_TYPE (M3Progress, m3_progress, GTK_TYPE_WIDGET)

static gboolean
progress_tick (gpointer data)
{
  M3Progress *self = M3_PROGRESS (data);
  gint64 now = g_get_monotonic_time ();

  if (self->last_frame == 0)
    self->last_frame = now;

  self->phase += (now - self->last_frame) / 1000000.0 / 1.8;
  self->last_frame = now;

  if (self->phase > 1.0)
    self->phase -= floor (self->phase);

  gtk_widget_queue_draw (GTK_WIDGET (self));

  return self->indeterminate;
}

static void
progress_sync_ticker (M3Progress *self)
{
  if (self->indeterminate && self->ticker == 0) {
    self->last_frame = 0;
    self->ticker = g_timeout_add (16, progress_tick, self);
  } else if (!self->indeterminate && self->ticker != 0) {
    g_source_remove (self->ticker);
    self->ticker = 0;
  }
}

static void
m3_progress_on_destroy (GtkObject *object, gpointer data)
{
  M3Progress *self = M3_PROGRESS (object);

  if (self->ticker) {
    g_source_remove (self->ticker);
    self->ticker = 0;
  }
  m3_theme_unfollow (GTK_WIDGET (self));
}

static void
m3_progress_class_init (M3ProgressClass *klass)
{
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  widget_class->size_request = m3_progress_size_request;
  widget_class->expose_event = m3_progress_expose;
}

static void
m3_progress_init (M3Progress *self)
{
  self->type = M3_PROGRESS_LINEAR;
  self->fraction = 0.0;
  self->indeterminate = FALSE;
  self->thickness = 4;
  self->diameter = 48;
  self->phase = 0.0;
  self->ticker = 0;
  self->last_frame = 0;

  m3_widget_init_visual (GTK_WIDGET (self));
  m3_theme_follow (GTK_WIDGET (self));

  g_signal_connect (self, "destroy", G_CALLBACK (m3_progress_on_destroy), NULL);
}

M3Progress *
m3_progress_new (M3ProgressType type)
{
  M3Progress *self = g_object_new (M3_TYPE_PROGRESS, NULL);

  self->type = type;
  gtk_widget_queue_resize (GTK_WIDGET (self));

  return self;
}

void
m3_progress_set_fraction (M3Progress *self, gdouble fraction)
{
  g_return_if_fail (M3_IS_PROGRESS (self));

  self->fraction = CLAMP (fraction, 0.0, 1.0);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

gdouble
m3_progress_get_fraction (M3Progress *self)
{
  g_return_val_if_fail (M3_IS_PROGRESS (self), 0.0);
  return self->fraction;
}

void
m3_progress_set_indeterminate (M3Progress *self, gboolean indeterminate)
{
  g_return_if_fail (M3_IS_PROGRESS (self));

  self->indeterminate = indeterminate;
  progress_sync_ticker (self);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

void
m3_progress_set_thickness (M3Progress *self, gint thickness)
{
  g_return_if_fail (M3_IS_PROGRESS (self));

  self->thickness = CLAMP (thickness, 1, 24);
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

void
m3_progress_set_diameter (M3Progress *self, gint diameter)
{
  g_return_if_fail (M3_IS_PROGRESS (self));

  self->diameter = CLAMP (diameter, 16, 240);
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

static void
m3_progress_size_request (GtkWidget *widget, GtkRequisition *requisition)
{
  M3Progress *self = M3_PROGRESS (widget);

  if (self->type == M3_PROGRESS_CIRCULAR) {
    requisition->width = self->diameter;
    requisition->height = self->diameter;
  } else {
    requisition->width = 160;
    requisition->height = self->thickness;
  }
}

static gboolean
m3_progress_expose (GtkWidget *widget, GdkEventExpose *event)
{
  M3Progress *self = M3_PROGRESS (widget);
  cairo_t *cr;
  gint w = widget->allocation.width;
  gint h = widget->allocation.height;
  M3Color active = m3c (M3_COLOR_PRIMARY);
  M3Color track = m3c (M3_COLOR_SECONDARY_CONTAINER);

  cr = m3_widget_cairo (widget, event);

  if (self->type == M3_PROGRESS_LINEAR) {
    gdouble th = MIN (self->thickness, h);
    gdouble y = (h - th) / 2.0;

    m3_canvas_fill_rounded (cr, track, 0, y, w, th, th / 2.0);

    if (self->indeterminate) {
      gdouble p = self->phase;

      /* two independent sweeps, both clipped to the track */
      for (gint i = 0; i < 2; i++) {
        gdouble offset = i * 0.5;
        gdouble pos = fmod (p + offset, 1.0);
        gdouble grow = m3_ease_in_out (MIN (pos * 2.0, 1.0));
        gdouble shrink = m3_ease_in_out (MAX (pos * 2.0 - 1.0, 0.0));
        gdouble start = (pos < 0.5 ? -0.3 + pos * 1.2 : 0.5) * w;
        gdouble len = (0.45 - 0.35 * shrink) * w * (0.6 + 0.4 * grow);

        cairo_save (cr);
        m3_canvas_rounded_rect (cr, 0, y, w, th, th / 2.0);
        cairo_clip (cr);
        m3_canvas_fill_rounded (cr, active, start, y, MAX (len, 2), th, th / 2.0);
        cairo_restore (cr);
      }
    } else {
      gdouble iw = w * self->fraction;

      if (iw > 0)
        m3_canvas_fill_rounded (cr, active, 0, y, MAX (iw, th), th, th / 2.0);

      if (self->fraction > 0.001 && self->fraction < 0.999) {
        /* M3 stop indicator */
        cairo_set_source_rgba (cr, active.r, active.g, active.b, 0.9);
        cairo_arc (cr, w - th / 2.0, h / 2.0, th / 2.0, 0, 2 * M_PI);
        cairo_fill (cr);
      }
    }
  } else {
    gdouble size = MIN (w, h);
    gdouble line = self->thickness;
    gdouble cx = w / 2.0, cy = h / 2.0;
    gdouble r = size / 2.0 - line / 2.0 - 1;

    cairo_set_line_width (cr, line);
    cairo_set_line_cap (cr, CAIRO_LINE_CAP_ROUND);

    cairo_set_source_rgba (cr, track.r, track.g, track.b, track.a);
    cairo_arc (cr, cx, cy, r, 0, 2 * M_PI);
    cairo_stroke (cr);

    cairo_set_source_rgba (cr, active.r, active.g, active.b, active.a);

    if (self->indeterminate) {
      gdouble rot = self->phase * 2 * M_PI;
      gdouble sweep = (0.22 + 0.14 * sin (self->phase * 2 * M_PI)) * 2 * M_PI;

      cairo_arc (cr, cx, cy, r, -M_PI_2 + rot, -M_PI_2 + rot + sweep);
      cairo_stroke (cr);
    } else if (self->fraction > 0) {
      gdouble sweep = self->fraction * 2 * M_PI;

      cairo_arc (cr, cx, cy, r, -M_PI_2, -M_PI_2 + sweep);
      cairo_stroke (cr);
    }
  }

  cairo_destroy (cr);
  return FALSE;
}
