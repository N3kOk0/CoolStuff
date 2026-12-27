/* m3-control.c - switch, checkbox, radio button and slider */

#include "m3/m3-controls.h"
#include "m3/m3-theme.h"
#include "m3/m3-canvas.h"
#include "m3/m3-interaction.h"

#include "m3-private.h"

#include <gdk/gdkkeysyms.h>
#include <math.h>

/* ====================================================================== */
/* M3Switch                                                               */
/* ====================================================================== */

enum {
  SWITCH_SIGNAL_TOGGLED,
  SWITCH_SIGNAL_LAST
};

static guint switch_signals[SWITCH_SIGNAL_LAST] = { 0 };

static void m3_switch_class_init (M3SwitchClass *klass);
static void m3_switch_init (M3Switch *self);
static void m3_switch_size_request (GtkWidget *widget, GtkRequisition *requisition);
static gboolean m3_switch_expose (GtkWidget *widget, GdkEventExpose *event);

G_DEFINE_TYPE (M3Switch, m3_switch, GTK_TYPE_WIDGET)

#define SWITCH_W 52
#define SWITCH_H 32

static void
switch_activate (gpointer data)
{
  M3Switch *self = M3_SWITCH (data);

  if (!m3_widget_enabled (GTK_WIDGET (self)))
    return;

  self->active = !self->active;
  g_signal_emit (self, switch_signals[SWITCH_SIGNAL_TOGGLED], 0);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

static void
m3_switch_on_destroy (GtkObject *object, gpointer data)
{
  M3Switch *self = M3_SWITCH (object);

  m3_theme_unfollow (GTK_WIDGET (self));
  m3_interaction_destroy (self->inter);
  g_free (self->inter);
  self->inter = NULL;
}

static void
m3_switch_class_init (M3SwitchClass *klass)
{
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  widget_class->size_request = m3_switch_size_request;
  widget_class->expose_event = m3_switch_expose;

  switch_signals[SWITCH_SIGNAL_TOGGLED] =
    g_signal_new ("toggled",
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (M3SwitchClass, toggled),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__VOID,
                  G_TYPE_NONE, 0);
}

static void
m3_switch_init (M3Switch *self)
{
  self->active = FALSE;
  self->show_state_label = FALSE;

  m3_widget_init_visual (GTK_WIDGET (self));

  self->inter = g_new0 (M3Interaction, 1);
  m3_interaction_init (self->inter, GTK_WIDGET (self));
  m3_interaction_add_events (self->inter);
  m3_interaction_bind_click (self->inter, switch_activate, self);

  m3_theme_follow (GTK_WIDGET (self));

  g_signal_connect (self, "destroy", G_CALLBACK (m3_switch_on_destroy), NULL);

  gtk_widget_set_size_request (GTK_WIDGET (self), SWITCH_W, SWITCH_H);
}

M3Switch *
m3_switch_new (void)
{
  return g_object_new (M3_TYPE_SWITCH, NULL);
}

void
m3_switch_set_active (M3Switch *self, gboolean active)
{
  g_return_if_fail (M3_IS_SWITCH (self));

  if (self->active == active)
    return;

  self->active = active;
  g_signal_emit (self, switch_signals[SWITCH_SIGNAL_TOGGLED], 0);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

gboolean
m3_switch_get_active (M3Switch *self)
{
  g_return_val_if_fail (M3_IS_SWITCH (self), FALSE);
  return self->active;
}

void
m3_switch_set_state_label (M3Switch *self, gboolean show)
{
  g_return_if_fail (M3_IS_SWITCH (self));
  self->show_state_label = show;
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

static void
m3_switch_size_request (GtkWidget *widget, GtkRequisition *requisition)
{
  requisition->width = SWITCH_W;
  requisition->height = SWITCH_H;
}

static gboolean
m3_switch_expose (GtkWidget *widget, GdkEventExpose *event)
{
  M3Switch *self = M3_SWITCH (widget);
  cairo_t *cr;
  gint w = widget->allocation.width;
  gint h = widget->allocation.height;
  gboolean enabled = m3_widget_enabled (widget);
  gdouble p = self->active ? 1.0 : 0.0;
  gdouble track_r = h / 2.0;
  gdouble thumb_d = 16.0 + 8.0 * p;
  gdouble thumb_cx;
  M3Color track, thumb, layer;
  gdouble halo_alpha;

  cr = m3_widget_cairo (widget, event);

  track = enabled ? (self->active ? m3c (M3_COLOR_PRIMARY)
                                  : m3c (M3_COLOR_SURFACE_CONTAINER_HIGHEST))
                  : m3c_a (M3_COLOR_ON_SURFACE, 0.12);
  thumb = enabled ? (self->active ? m3c (M3_COLOR_ON_PRIMARY)
                                  : m3c (M3_COLOR_OUTLINE))
                  : m3c (M3_COLOR_SURFACE);
  layer = self->active ? m3c (M3_COLOR_ON_PRIMARY) : m3c (M3_COLOR_ON_SURFACE);

  m3_canvas_fill_rounded (cr, track, 0, 0, w, h, track_r);

  if (self->active)
    m3_canvas_fill_rounded (cr, enabled ? m3c_a (M3_COLOR_PRIMARY, 1.0)
                                        : m3c_a (M3_COLOR_ON_SURFACE, 0.12),
                            0, 0, w * p, h, track_r);

  thumb_cx = (h / 2.0) + (w - h) * p;

  /* circular state layer around the thumb */
  halo_alpha = self->inter->hover.value * M3_STATE_HOVER +
               self->inter->press.value * M3_STATE_PRESSED +
               (self->inter->focused ? M3_STATE_FOCUS : 0.0);

  if (halo_alpha > 0.002 && enabled) {
    cairo_save (cr);
    m3_canvas_rounded_rect (cr, 0, 0, w, h, track_r);
    cairo_clip (cr);
    cairo_set_source_rgba (cr, layer.r, layer.g, layer.b, halo_alpha);
    cairo_arc (cr, thumb_cx, h / 2.0, 20, 0, 2 * M_PI);
    cairo_fill (cr);
    cairo_restore (cr);
  }

  cairo_set_source_rgba (cr, thumb.r, thumb.g, thumb.b, thumb.a);
  cairo_arc (cr, thumb_cx, h / 2.0, thumb_d / 2.0, 0, 2 * M_PI);
  cairo_fill (cr);

  if (!enabled) {
    /* keep the disabled thumb readable on any track */
    cairo_set_source_rgba (cr, thumb.r, thumb.g, thumb.b, 1.0);
    cairo_arc (cr, thumb_cx, h / 2.0, thumb_d / 2.0, 0, 2 * M_PI);
    cairo_fill (cr);
  }

  if (self->inter->focused && enabled)
    m3_draw_focus_ring (cr, 1, 1, w - 2, h - 2, track_r - 1);

  cairo_destroy (cr);
  return FALSE;
}

/* ====================================================================== */
/* M3Checkbox                                                             */
/* ====================================================================== */

enum {
  CHECK_SIGNAL_TOGGLED,
  CHECK_SIGNAL_LAST
};

static guint check_signals[CHECK_SIGNAL_LAST] = { 0 };

static void m3_checkbox_class_init (M3CheckboxClass *klass);
static void m3_checkbox_init (M3Checkbox *self);
static void m3_checkbox_finalize (GObject *object);
static void m3_checkbox_size_request (GtkWidget *widget, GtkRequisition *requisition);
static gboolean m3_checkbox_expose (GtkWidget *widget, GdkEventExpose *event);

G_DEFINE_TYPE (M3Checkbox, m3_checkbox, GTK_TYPE_WIDGET)

#define CHECK_BOX 18
#define CHECK_TOUCH 40

static void
checkbox_activate (gpointer data)
{
  M3Checkbox *self = M3_CHECKBOX (data);

  if (!m3_widget_enabled (GTK_WIDGET (self)))
    return;

  self->active = !self->active;
  self->indeterminate = FALSE;
  g_signal_emit (self, check_signals[CHECK_SIGNAL_TOGGLED], 0);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

static void
m3_checkbox_on_destroy (GtkObject *object, gpointer data)
{
  M3Checkbox *self = M3_CHECKBOX (object);

  m3_theme_unfollow (GTK_WIDGET (self));
  m3_interaction_destroy (self->inter);
  g_free (self->inter);
  self->inter = NULL;
}

static void
m3_checkbox_class_init (M3CheckboxClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->finalize = m3_checkbox_finalize;

  widget_class->size_request = m3_checkbox_size_request;
  widget_class->expose_event = m3_checkbox_expose;

  check_signals[CHECK_SIGNAL_TOGGLED] =
    g_signal_new ("toggled",
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (M3CheckboxClass, toggled),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__VOID,
                  G_TYPE_NONE, 0);
}

static void
m3_checkbox_init (M3Checkbox *self)
{
  self->label = NULL;
  self->active = FALSE;
  self->indeterminate = FALSE;

  m3_widget_init_visual (GTK_WIDGET (self));

  self->inter = g_new0 (M3Interaction, 1);
  m3_interaction_init (self->inter, GTK_WIDGET (self));
  m3_interaction_add_events (self->inter);
  m3_interaction_bind_click (self->inter, checkbox_activate, self);

  m3_theme_follow (GTK_WIDGET (self));

  g_signal_connect (self, "destroy", G_CALLBACK (m3_checkbox_on_destroy), NULL);

}

static void
m3_checkbox_finalize (GObject *object)
{
  M3Checkbox *self = M3_CHECKBOX (object);

  g_free (self->label);

  G_OBJECT_CLASS (m3_checkbox_parent_class)->finalize (object);
}

M3Checkbox *
m3_checkbox_new (const gchar *label)
{
  M3Checkbox *self = g_object_new (M3_TYPE_CHECKBOX, NULL);
  m3_checkbox_set_label (self, label);
  return self;
}

void
m3_checkbox_set_label (M3Checkbox *self, const gchar *label)
{
  g_return_if_fail (M3_IS_CHECKBOX (self));

  g_free (self->label);
  self->label = g_strdup (label);
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

void
m3_checkbox_set_active (M3Checkbox *self, gboolean active)
{
  g_return_if_fail (M3_IS_CHECKBOX (self));

  if (self->active == active)
    return;

  self->active = active;
  if (active)
    self->indeterminate = FALSE;
  g_signal_emit (self, check_signals[CHECK_SIGNAL_TOGGLED], 0);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

gboolean
m3_checkbox_get_active (M3Checkbox *self)
{
  g_return_val_if_fail (M3_IS_CHECKBOX (self), FALSE);
  return self->active;
}

void
m3_checkbox_set_indeterminate (M3Checkbox *self, gboolean indeterminate)
{
  g_return_if_fail (M3_IS_CHECKBOX (self));

  self->indeterminate = indeterminate;
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

static void
m3_checkbox_size_request (GtkWidget *widget, GtkRequisition *requisition)
{
  M3Checkbox *self = M3_CHECKBOX (widget);
  gint width = CHECK_TOUCH;

  if (self->label && *self->label) {
    gdouble text_w = m3_canvas_text_width (self->label, m3f (M3_TYPE_BODY_LARGE));
    width = CHECK_TOUCH + (gint) ceil (text_w) + 4;
  }

  requisition->width = MAX (width, CHECK_TOUCH);
  requisition->height = CHECK_TOUCH;
}

/* Draws a polyline up to `progress` of its total length. */
static void
partial_polyline (cairo_t *cr, const gdouble *pts, gint n, gdouble progress)
{
  gdouble total = 0, target, done = 0;
  gint i;

  for (i = 0; i < n - 1; i++) {
    gdouble dx = pts[(i + 1) * 2] - pts[i * 2];
    gdouble dy = pts[(i + 1) * 2 + 1] - pts[i * 2 + 1];
    total += sqrt (dx * dx + dy * dy);
  }

  target = total * CLAMP (progress, 0.0, 1.0);

  cairo_move_to (cr, pts[0], pts[1]);
  for (i = 0; i < n - 1 && done < target; i++) {
    gdouble x0 = pts[i * 2], y0 = pts[i * 2 + 1];
    gdouble x1 = pts[(i + 1) * 2], y1 = pts[(i + 1) * 2 + 1];
    gdouble dx = x1 - x0, dy = y1 - y0;
    gdouble len = sqrt (dx * dx + dy * dy);

    if (done + len <= target) {
      cairo_line_to (cr, x1, y1);
      done += len;
    } else {
      gdouble t = (target - done) / MAX (len, 0.001);
      cairo_line_to (cr, x0 + dx * t, y0 + dy * t);
      done = target;
    }
  }

  cairo_stroke (cr);
}

static gboolean
m3_checkbox_expose (GtkWidget *widget, GdkEventExpose *event)
{
  M3Checkbox *self = M3_CHECKBOX (widget);
  cairo_t *cr;
  gint w = widget->allocation.width;
  gint h = widget->allocation.height;
  gboolean enabled = m3_widget_enabled (widget);
  gdouble bx, by;
  gdouble layer_alpha;
  M3Color layer_color;
  gboolean checked = self->active || self->indeterminate;

  cr = m3_widget_cairo (widget, event);

  bx = (h - CHECK_BOX) / 2.0;
  by = (h - CHECK_BOX) / 2.0;

  layer_color = checked ? m3c (M3_COLOR_PRIMARY) : m3c (M3_COLOR_ON_SURFACE);
  layer_alpha = self->inter->hover.value * M3_STATE_HOVER +
                self->inter->press.value * M3_STATE_PRESSED +
                (self->inter->focused ? M3_STATE_FOCUS : 0.0);

  if (layer_alpha > 0.002 && enabled) {
    cairo_set_source_rgba (cr, layer_color.r, layer_color.g, layer_color.b, layer_alpha);
    cairo_arc (cr, bx + CHECK_BOX / 2.0, by + CHECK_BOX / 2.0, 20, 0, 2 * M_PI);
    cairo_fill (cr);
  }

  if (checked) {
    M3Color fill = enabled ? m3c (M3_COLOR_PRIMARY)
                           : m3c_a (M3_COLOR_ON_SURFACE, 0.38);
    M3Color mark = enabled ? m3c (M3_COLOR_ON_PRIMARY)
                           : m3c (M3_COLOR_SURFACE);
    m3_canvas_fill_rounded (cr, fill, bx, by, CHECK_BOX, CHECK_BOX, 2);

    cairo_save (cr);
    cairo_set_source_rgba (cr, mark.r, mark.g, mark.b, mark.a);
    cairo_set_line_width (cr, 2);
    cairo_set_line_cap (cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join (cr, CAIRO_LINE_JOIN_ROUND);

    if (self->indeterminate) {
      cairo_move_to (cr, bx + 5, by + CHECK_BOX / 2.0);
      cairo_line_to (cr, bx + CHECK_BOX - 5, by + CHECK_BOX / 2.0);
      cairo_stroke (cr);
    } else {
      gdouble pts[6] = {
        bx + CHECK_BOX * 0.24, by + CHECK_BOX * 0.52,
        bx + CHECK_BOX * 0.42, by + CHECK_BOX * 0.70,
        bx + CHECK_BOX * 0.76, by + CHECK_BOX * 0.30
      };
      partial_polyline (cr, pts, 3, 1.0);
    }
    cairo_restore (cr);
  } else {
    M3Color border = enabled ? m3c (M3_COLOR_ON_SURFACE_VARIANT)
                             : m3c_a (M3_COLOR_ON_SURFACE, 0.38);
    m3_canvas_stroke_rounded (cr, border, 2, bx + 1, by + 1,
                              CHECK_BOX - 2, CHECK_BOX - 2, 2);
  }

  if (self->label && *self->label) {
    M3Color fg = enabled ? m3c (M3_COLOR_ON_SURFACE)
                         : m3c_a (M3_COLOR_ON_SURFACE, 0.38);
    gint tx = (gint) (bx + CHECK_BOX + 8);
    m3_canvas_text (cr, self->label, m3f (M3_TYPE_BODY_LARGE), fg,
                    tx, 0, w - tx - 4, h, PANGO_ALIGN_LEFT);
  }

  cairo_destroy (cr);
  return FALSE;
}

/* ====================================================================== */
/* M3Radio                                                                */
/* ====================================================================== */

enum {
  RADIO_SIGNAL_TOGGLED,
  RADIO_SIGNAL_LAST
};

static guint radio_signals[RADIO_SIGNAL_LAST] = { 0 };

static void m3_radio_class_init (M3RadioClass *klass);
static void m3_radio_init (M3Radio *self);
static void m3_radio_finalize (GObject *object);
static void m3_radio_size_request (GtkWidget *widget, GtkRequisition *requisition);
static gboolean m3_radio_expose (GtkWidget *widget, GdkEventExpose *event);

G_DEFINE_TYPE (M3Radio, m3_radio, GTK_TYPE_WIDGET)

#define RADIO_DOT 20
#define RADIO_TOUCH 40

static GSList *all_radios = NULL;

static void
radio_activate (gpointer data)
{
  M3Radio *self = M3_RADIO (data);
  GSList *l;

  if (!m3_widget_enabled (GTK_WIDGET (self)))
    return;

  if (!self->active) {
    self->active = TRUE;

    for (l = all_radios; l != NULL; l = l->next) {
      M3Radio *other = M3_RADIO (l->data);

      if (other != self && other->group == self->group && other->active) {
        other->active = FALSE;
        gtk_widget_queue_draw (GTK_WIDGET (other));
      }
    }

    g_signal_emit (self, radio_signals[RADIO_SIGNAL_TOGGLED], 0);
    gtk_widget_queue_draw (GTK_WIDGET (self));
  }
}

static void
m3_radio_on_destroy (GtkObject *object, gpointer data)
{
  M3Radio *self = M3_RADIO (object);

  all_radios = g_slist_remove (all_radios, self);

  m3_theme_unfollow (GTK_WIDGET (self));
  m3_interaction_destroy (self->inter);
  g_free (self->inter);
  self->inter = NULL;
}

static void
m3_radio_class_init (M3RadioClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->finalize = m3_radio_finalize;

  widget_class->size_request = m3_radio_size_request;
  widget_class->expose_event = m3_radio_expose;

  radio_signals[RADIO_SIGNAL_TOGGLED] =
    g_signal_new ("toggled",
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (M3RadioClass, toggled),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__VOID,
                  G_TYPE_NONE, 0);
}

static void
m3_radio_init (M3Radio *self)
{
  self->label = NULL;
  self->active = FALSE;
  self->group = self;

  m3_widget_init_visual (GTK_WIDGET (self));

  self->inter = g_new0 (M3Interaction, 1);
  m3_interaction_init (self->inter, GTK_WIDGET (self));
  m3_interaction_add_events (self->inter);
  m3_interaction_bind_click (self->inter, radio_activate, self);

  m3_theme_follow (GTK_WIDGET (self));

  all_radios = g_slist_prepend (all_radios, self);

  g_signal_connect (self, "destroy", G_CALLBACK (m3_radio_on_destroy), NULL);

}

static void
m3_radio_finalize (GObject *object)
{
  M3Radio *self = M3_RADIO (object);

  g_free (self->label);

  G_OBJECT_CLASS (m3_radio_parent_class)->finalize (object);
}

M3Radio *
m3_radio_new (const gchar *label)
{
  M3Radio *self = g_object_new (M3_TYPE_RADIO, NULL);
  m3_radio_set_label (self, label);
  return self;
}

void
m3_radio_set_label (M3Radio *self, const gchar *label)
{
  g_return_if_fail (M3_IS_RADIO (self));

  g_free (self->label);
  self->label = g_strdup (label);
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

void
m3_radio_set_active (M3Radio *self, gboolean active)
{
  g_return_if_fail (M3_IS_RADIO (self));

  if (self->active == active)
    return;

  self->active = active;

  if (active) {
    GSList *l;
    for (l = all_radios; l != NULL; l = l->next) {
      M3Radio *other = M3_RADIO (l->data);
      if (other != self && other->group == self->group && other->active) {
        other->active = FALSE;
        gtk_widget_queue_draw (GTK_WIDGET (other));
      }
    }
  }

  g_signal_emit (self, radio_signals[RADIO_SIGNAL_TOGGLED], 0);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

gboolean
m3_radio_get_active (M3Radio *self)
{
  g_return_val_if_fail (M3_IS_RADIO (self), FALSE);
  return self->active;
}

void
m3_radio_set_group (M3Radio *self, M3Radio *other)
{
  g_return_if_fail (M3_IS_RADIO (self));
  g_return_if_fail (M3_IS_RADIO (other));

  self->group = other->group ? other->group : other;

  if (self->active) {
    GSList *l;
    for (l = all_radios; l != NULL; l = l->next) {
      M3Radio *peer = M3_RADIO (l->data);
      if (peer != self && peer->group == self->group && peer->active) {
        self->active = FALSE;
        break;
      }
    }
    gtk_widget_queue_draw (GTK_WIDGET (self));
  }
}

static void
m3_radio_size_request (GtkWidget *widget, GtkRequisition *requisition)
{
  M3Radio *self = M3_RADIO (widget);
  gint width = RADIO_TOUCH;

  if (self->label && *self->label) {
    gdouble text_w = m3_canvas_text_width (self->label, m3f (M3_TYPE_BODY_LARGE));
    width = RADIO_TOUCH + (gint) ceil (text_w) + 4;
  }

  requisition->width = MAX (width, RADIO_TOUCH);
  requisition->height = RADIO_TOUCH;
}

static gboolean
m3_radio_expose (GtkWidget *widget, GdkEventExpose *event)
{
  M3Radio *self = M3_RADIO (widget);
  cairo_t *cr;
  gint w = widget->allocation.width;
  gint h = widget->allocation.height;
  gboolean enabled = m3_widget_enabled (widget);
  gdouble cx, cy;
  gdouble layer_alpha;
  M3Color main;
  gdouble r = RADIO_DOT / 2.0;

  cr = m3_widget_cairo (widget, event);

  cx = (h - RADIO_DOT) / 2.0 + r;
  cy = h / 2.0;

  main = enabled ? (self->active ? m3c (M3_COLOR_PRIMARY)
                                 : m3c (M3_COLOR_ON_SURFACE_VARIANT))
                 : m3c_a (M3_COLOR_ON_SURFACE, 0.38);

  layer_alpha = self->inter->hover.value * M3_STATE_HOVER +
                self->inter->press.value * M3_STATE_PRESSED +
                (self->inter->focused ? M3_STATE_FOCUS : 0.0);

  if (layer_alpha > 0.002 && enabled) {
    M3Color lc = self->active ? m3c (M3_COLOR_PRIMARY) : m3c (M3_COLOR_ON_SURFACE);
    cairo_set_source_rgba (cr, lc.r, lc.g, lc.b, layer_alpha);
    cairo_arc (cr, cx, cy, 20, 0, 2 * M_PI);
    cairo_fill (cr);
  }

  cairo_set_source_rgba (cr, main.r, main.g, main.b, main.a);
  cairo_set_line_width (cr, 2);
  cairo_arc (cr, cx, cy, r - 1, 0, 2 * M_PI);
  cairo_stroke (cr);

  if (self->active) {
    cairo_set_source_rgba (cr, main.r, main.g, main.b, main.a);
    cairo_arc (cr, cx, cy, 5, 0, 2 * M_PI);
    cairo_fill (cr);
  }

  if (self->label && *self->label) {
    M3Color fg = enabled ? m3c (M3_COLOR_ON_SURFACE)
                         : m3c_a (M3_COLOR_ON_SURFACE, 0.38);
    gint tx = (gint) (cx + r + 8);
    m3_canvas_text (cr, self->label, m3f (M3_TYPE_BODY_LARGE), fg,
                    tx, 0, w - tx - 4, h, PANGO_ALIGN_LEFT);
  }

  cairo_destroy (cr);
  return FALSE;
}

/* ====================================================================== */
/* M3Slider                                                               */
/* ====================================================================== */

enum {
  SLIDER_SIGNAL_VALUE_CHANGED,
  SLIDER_SIGNAL_LAST
};

static guint slider_signals[SLIDER_SIGNAL_LAST] = { 0 };

static void m3_slider_class_init (M3SliderClass *klass);
static void m3_slider_init (M3Slider *self);
static void m3_slider_size_request (GtkWidget *widget, GtkRequisition *requisition);
static gboolean m3_slider_expose (GtkWidget *widget, GdkEventExpose *event);
static gboolean m3_slider_press (GtkWidget *widget, GdkEventButton *event, gpointer data);
static gboolean m3_slider_motion (GtkWidget *widget, GdkEventMotion *event, gpointer data);
static gboolean m3_slider_release (GtkWidget *widget, GdkEventButton *event, gpointer data);
static gboolean m3_slider_key (GtkWidget *widget, GdkEventKey *event, gpointer data);

G_DEFINE_TYPE (M3Slider, m3_slider, GTK_TYPE_WIDGET)

#define SLIDER_HEIGHT 44

static void
slider_emit (M3Slider *self)
{
  g_signal_emit (self, slider_signals[SLIDER_SIGNAL_VALUE_CHANGED], 0);
}

static gdouble
slider_fraction (M3Slider *self)
{
  if (self->max - self->min < 0.000001)
    return 0.0;
  return (self->value - self->min) / (self->max - self->min);
}

static gdouble
slider_from_x (M3Slider *self, gdouble x, gint w)
{
  gdouble pad = self->handle_size / 2.0;
  gdouble usable = MAX (w - self->handle_size, 1.0);
  gdouble frac = CLAMP ((x - pad) / usable, 0.0, 1.0);
  gdouble value = self->min + frac * (self->max - self->min);

  if (self->discrete && self->step > 0) {
    value = self->min + floor ((value - self->min) / self->step + 0.5) * self->step;
    value = CLAMP (value, self->min, self->max);
  }

  return value;
}

static gboolean
slider_enter (GtkWidget *widget, GdkEventCrossing *event, gpointer data)
{
  M3Slider *self = M3_SLIDER (widget);

  if (event->detail != GDK_NOTIFY_INFERIOR)
    m3_interaction_set_hover (self->inter, TRUE);
  return FALSE;
}

static gboolean
slider_leave (GtkWidget *widget, GdkEventCrossing *event, gpointer data)
{
  M3Slider *self = M3_SLIDER (widget);

  if (event->detail != GDK_NOTIFY_INFERIOR)
    m3_interaction_set_hover (self->inter, FALSE);
  return FALSE;
}

static void
m3_slider_on_destroy (GtkObject *object, gpointer data)
{
  M3Slider *self = M3_SLIDER (object);

  m3_theme_unfollow (GTK_WIDGET (self));
  m3_interaction_destroy (self->inter);
  g_free (self->inter);
  self->inter = NULL;
}

static void
m3_slider_class_init (M3SliderClass *klass)
{
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  widget_class->size_request = m3_slider_size_request;
  widget_class->expose_event = m3_slider_expose;

  slider_signals[SLIDER_SIGNAL_VALUE_CHANGED] =
    g_signal_new ("value-changed",
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (M3SliderClass, value_changed),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__VOID,
                  G_TYPE_NONE, 0);
}

static void
m3_slider_init (M3Slider *self)
{
  self->min = 0;
  self->max = 100;
  self->value = 0;
  self->step = 0;
  self->discrete = FALSE;
  self->dragging = FALSE;
  self->show_value = FALSE;
  self->track_height = 4;
  self->handle_size = 20;

  m3_widget_init_visual (GTK_WIDGET (self));

  self->inter = g_new0 (M3Interaction, 1);
  m3_interaction_init (self->inter, GTK_WIDGET (self));
  m3_interaction_add_events (self->inter);

  g_signal_connect (self, "button-press-event", G_CALLBACK (m3_slider_press), NULL);
  g_signal_connect (self, "motion-notify-event", G_CALLBACK (m3_slider_motion), NULL);
  g_signal_connect (self, "button-release-event", G_CALLBACK (m3_slider_release), NULL);
  g_signal_connect (self, "key-press-event", G_CALLBACK (m3_slider_key), NULL);

  g_signal_connect (self, "enter-notify-event", G_CALLBACK (slider_enter), NULL);
  g_signal_connect (self, "leave-notify-event", G_CALLBACK (slider_leave), NULL);

  m3_theme_follow (GTK_WIDGET (self));

  g_signal_connect (self, "destroy", G_CALLBACK (m3_slider_on_destroy), NULL);

  gtk_widget_set_size_request (GTK_WIDGET (self), 160, SLIDER_HEIGHT);
}

M3Slider *
m3_slider_new (gdouble min, gdouble max)
{
  M3Slider *self = g_object_new (M3_TYPE_SLIDER, NULL);

  m3_slider_set_range (self, min, max);
  return self;
}

void
m3_slider_set_value (M3Slider *self, gdouble value)
{
  g_return_if_fail (M3_IS_SLIDER (self));

  value = CLAMP (value, self->min, self->max);

  if (self->discrete && self->step > 0)
    value = self->min + floor ((value - self->min) / self->step + 0.5) * self->step;

  value = CLAMP (value, self->min, self->max);

  if (fabs (value - self->value) < 0.0000001)
    return;

  self->value = value;
  gtk_widget_queue_draw (GTK_WIDGET (self));
  slider_emit (self);
}

gdouble
m3_slider_get_value (M3Slider *self)
{
  g_return_val_if_fail (M3_IS_SLIDER (self), 0);
  return self->value;
}

void
m3_slider_set_range (M3Slider *self, gdouble min, gdouble max)
{
  g_return_if_fail (M3_IS_SLIDER (self));

  if (max < min) {
    gdouble tmp = min;
    min = max;
    max = tmp;
  }

  self->min = min;
  self->max = max;
  self->value = CLAMP (self->value, min, max);

  gtk_widget_queue_draw (GTK_WIDGET (self));
}

void
m3_slider_set_discrete (M3Slider *self, gdouble step)
{
  g_return_if_fail (M3_IS_SLIDER (self));

  self->step = step;
  self->discrete = step > 0;
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

void
m3_slider_set_show_value (M3Slider *self, gboolean show)
{
  g_return_if_fail (M3_IS_SLIDER (self));
  self->show_value = show;
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

void
m3_slider_set_handle_size (M3Slider *self, gint handle_size)
{
  g_return_if_fail (M3_IS_SLIDER (self));

  self->handle_size = CLAMP (handle_size, 12, 40);
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

static void
m3_slider_size_request (GtkWidget *widget, GtkRequisition *requisition)
{
  M3Slider *self = M3_SLIDER (widget);

  requisition->width = 160;
  requisition->height = MAX (SLIDER_HEIGHT, self->handle_size + 16);
}

static gboolean
m3_slider_expose (GtkWidget *widget, GdkEventExpose *event)
{
  M3Slider *self = M3_SLIDER (widget);
  cairo_t *cr;
  gint w = widget->allocation.width;
  gint h = widget->allocation.height;
  gboolean enabled = m3_widget_enabled (widget);
  gdouble pad = self->handle_size / 2.0;
  gdouble fraction = slider_fraction (self);
  gdouble cx = pad + (w - self->handle_size) * fraction;
  gdouble cy = h / 2.0;
  gdouble track_h = self->track_height;
  M3Color active_color, inactive_color, handle_color;

  cr = m3_widget_cairo (widget, event);

  active_color = enabled ? m3c (M3_COLOR_PRIMARY) : m3c_a (M3_COLOR_ON_SURFACE, 0.38);
  inactive_color = enabled ? m3c (M3_COLOR_SURFACE_CONTAINER_HIGHEST)
                           : m3c_a (M3_COLOR_ON_SURFACE, 0.12);
  handle_color = enabled ? m3c (M3_COLOR_PRIMARY) : m3c_a (M3_COLOR_ON_SURFACE, 0.38);

  /* tracks */
  m3_canvas_fill_rounded (cr, inactive_color, pad, cy - track_h / 2.0,
                          w - 2 * pad, track_h, track_h / 2.0);
  if (cx > pad)
    m3_canvas_fill_rounded (cr, active_color, pad, cy - track_h / 2.0,
                            cx - pad, track_h, track_h / 2.0);

  /* discrete stop indicators */
  if (self->discrete && self->step > 0) {
    gint steps = (gint) floor ((self->max - self->min) / self->step + 0.5);
    for (gint i = 0; i <= steps; i++) {
      gdouble f = steps > 0 ? (gdouble) i / steps : 0;
      gdouble sx = pad + (w - self->handle_size) * f;
      gboolean on = f <= fraction + 0.0001;
      cairo_set_source_rgba (cr,
                             on ? active_color.r : inactive_color.r,
                             on ? active_color.g : inactive_color.g,
                             on ? active_color.b : inactive_color.b,
                             1.0);
      if (on && fraction > 0.001) {
        cairo_arc (cr, sx, cy, 1.5, 0, 2 * M_PI);
        cairo_fill (cr);
      } else {
        cairo_set_source_rgba (cr, m3c (M3_COLOR_OUTLINE).r,
                               m3c (M3_COLOR_OUTLINE).g,
                               m3c (M3_COLOR_OUTLINE).b, 0.9);
        cairo_arc (cr, sx, cy, 1.5, 0, 2 * M_PI);
        cairo_fill (cr);
      }
    }
  }

  /* handle state layer */
  if (enabled) {
    gdouble alpha = self->inter->hover.value * 0.10 +
                    self->inter->press.value * 0.10 +
                    (self->dragging ? 0.10 : 0.0) +
                    (self->inter->focused ? M3_STATE_FOCUS : 0.0);
    if (alpha > 0.002) {
      cairo_set_source_rgba (cr, handle_color.r, handle_color.g, handle_color.b, alpha);
      cairo_arc (cr, cx, cy, self->dragging ? 20 : 18, 0, 2 * M_PI);
      cairo_fill (cr);
    }
  }

  cairo_set_source_rgba (cr, handle_color.r, handle_color.g, handle_color.b, 1.0);
  cairo_arc (cr, cx, cy, self->handle_size / 2.0, 0, 2 * M_PI);
  cairo_fill (cr);

  /* value indicator */
  if (self->dragging && self->show_value) {
    gchar *text = g_strdup_printf ("%g", self->value);
    gdouble bw = 48, bh = 28;
    gdouble bx = CLAMP (cx - bw / 2.0, 2, w - bw - 2);
    gdouble by = cy - self->handle_size / 2.0 - bh - 8;
    M3Color bubble = m3c (M3_COLOR_PRIMARY);
    M3Color label = m3c (M3_COLOR_ON_PRIMARY);

    if (by < 0)
      by = 0;

    m3_canvas_shadow (cr, bx, by, bw, bh, 8, 2, m3c (M3_COLOR_SHADOW));
    m3_canvas_fill_rounded (cr, bubble, bx, by, bw, bh, 8);
    m3_canvas_text (cr, text, m3f (M3_TYPE_LABEL_LARGE), label,
                    bx, by, bw, bh, PANGO_ALIGN_CENTER);
    g_free (text);
  }

  if (self->inter->focused && enabled)
    m3_draw_focus_ring (cr, 1, 1, w - 2, h - 2, (h - 2) / 2.0);

  cairo_destroy (cr);
  return FALSE;
}

static gboolean
m3_slider_press (GtkWidget *widget, GdkEventButton *event, gpointer data)
{
  M3Slider *self = M3_SLIDER (widget);
  gdouble value;

  if (event->button != 1 || !m3_widget_enabled (widget))
    return FALSE;

  value = slider_from_x (self, event->x, widget->allocation.width);

  self->dragging = TRUE;
  gtk_widget_grab_focus (widget);

  m3_anim_set_target (&self->inter->press, 1.0f, 0.1);
  m3_anim_set_target (&self->inter->hover, 1.0f, 0.1);
  m3_interaction_press (self->inter, event->x, event->y);

  gtk_grab_add (widget);
  gtk_widget_queue_draw (widget);

  if (fabs (value - self->value) > 0.0000001) {
    self->value = value;
    slider_emit (self);
  }

  return TRUE;
}

static gboolean
m3_slider_motion (GtkWidget *widget, GdkEventMotion *event, gpointer data)
{
  M3Slider *self = M3_SLIDER (widget);
  gdouble value;

  if (!self->dragging)
    return FALSE;

  value = slider_from_x (self, event->x, widget->allocation.width);

  if (fabs (value - self->value) > 0.0000001) {
    self->value = value;
    gtk_widget_queue_draw (widget);
    slider_emit (self);
  }

  return TRUE;
}

static gboolean
m3_slider_release (GtkWidget *widget, GdkEventButton *event, gpointer data)
{
  M3Slider *self = M3_SLIDER (widget);

  if (event->button != 1 || !self->dragging)
    return FALSE;

  self->dragging = FALSE;

  m3_anim_set_target (&self->inter->press, 0.0f, 0.1);

  if (gtk_grab_get_current () == widget)
    gtk_grab_remove (widget);

  gtk_widget_queue_draw (widget);
  return TRUE;
}

static gboolean
m3_slider_key (GtkWidget *widget, GdkEventKey *event, gpointer data)
{
  M3Slider *self = M3_SLIDER (widget);
  gdouble step = self->discrete && self->step > 0
                   ? self->step
                   : (self->max - self->min) / 100.0;

  switch (event->keyval) {
    case GDK_Left:
    case GDK_Down:
      m3_slider_set_value (self, self->value - step);
      return TRUE;
    case GDK_Right:
    case GDK_Up:
      m3_slider_set_value (self, self->value + step);
      return TRUE;
    case GDK_Home:
      m3_slider_set_value (self, self->min);
      return TRUE;
    case GDK_End:
      m3_slider_set_value (self, self->max);
      return TRUE;
    default:
      break;
  }

  return FALSE;
}
