/* m3-interaction.c - animation clocks, state layers and ripples */

#include "m3/m3-interaction.h"
#include "m3/m3-canvas.h"
#include "m3/m3-theme.h"

#include <gdk/gdkkeysyms.h>

#include <math.h>

#define HOVER_DURATION 0.10
#define PRESS_DURATION 0.12
#define RIPPLE_DURATION 0.45

gdouble
m3_now (void)
{
  return g_get_monotonic_time () / 1000000.0;
}

gdouble
m3_ease_linear (gdouble t)
{
  return CLAMP (t, 0.0, 1.0);
}

gdouble
m3_ease_out (gdouble t)
{
  t = CLAMP (t, 0.0, 1.0);
  return 1.0 - pow (1.0 - t, 3.0);
}

gdouble
m3_ease_in_out (gdouble t)
{
  t = CLAMP (t, 0.0, 1.0);
  return t < 0.5 ? 4.0 * t * t * t : 1.0 - pow (-2.0 * t + 2.0, 3.0) / 2.0;
}

void
m3_anim_init (M3Anim *anim)
{
  anim->from = 0;
  anim->to = 0;
  anim->value = 0;
  anim->start = 0;
  anim->duration = 0.2;
  anim->running = FALSE;
}

void
m3_anim_set_target (M3Anim *anim, gfloat target, gdouble duration)
{
  if (fabs (anim->to - target) < 0.0001 && anim->running)
    return;

  anim->from = anim->value;
  anim->to = target;
  anim->start = m3_now ();
  anim->duration = MAX (duration, 0.001);
  anim->running = TRUE;
}

void
m3_anim_jump (M3Anim *anim, gfloat value)
{
  anim->from = anim->to = anim->value = value;
  anim->running = FALSE;
}

gfloat
m3_anim_update (M3Anim *anim, gdouble now)
{
  if (!anim->running)
    return anim->value;

  gdouble t = (now - anim->start) / anim->duration;

  if (t >= 1.0) {
    anim->value = anim->to;
    anim->running = FALSE;
    return anim->value;
  }

  anim->value = anim->from + (anim->to - anim->from) * (gfloat) m3_ease_in_out (t);
  return anim->value;
}

gboolean
m3_anim_is_running (M3Anim *anim, gdouble now)
{
  return anim->running && (now - anim->start) < anim->duration;
}

gfloat
m3_anim_target (M3Anim *anim)
{
  return anim->to;
}

/* Interaction ----------------------------------------------------------- */

static void
request_tick (M3Interaction *inter);

void
m3_interaction_init (M3Interaction *inter, GtkWidget *widget)
{
  inter->widget = widget;
  m3_anim_init (&inter->hover);
  m3_anim_init (&inter->press);
  inter->focused = FALSE;
  inter->ripple_active = FALSE;
  inter->ripple_progress = 0;
  inter->ripple_x = inter->ripple_y = 0;
  inter->ripple_max_radius = 0;
  inter->ticker = 0;
  inter->activate = NULL;
  inter->activate_data = NULL;
}

void
m3_interaction_add_events (M3Interaction *inter)
{
  gtk_widget_add_events (inter->widget,
                         GDK_ENTER_NOTIFY_MASK | GDK_LEAVE_NOTIFY_MASK |
                         GDK_POINTER_MOTION_MASK |
                         GDK_BUTTON_PRESS_MASK | GDK_BUTTON_RELEASE_MASK |
                         GDK_KEY_PRESS_MASK | GDK_KEY_RELEASE_MASK |
                         GDK_FOCUS_CHANGE_MASK);
  gtk_widget_set_can_focus (inter->widget, TRUE);
}

void
m3_interaction_destroy (M3Interaction *inter)
{
  if (inter->ticker) {
    g_source_remove (inter->ticker);
    inter->ticker = 0;
  }
  if (inter->widget) {
    g_signal_handlers_disconnect_by_data (inter->widget, inter);
    inter->widget = NULL;
  }
}

static gboolean
interaction_tick (gpointer data)
{
  M3Interaction *inter = data;
  gdouble now = m3_now ();
  gboolean running = FALSE;

  m3_anim_update (&inter->hover, now);
  m3_anim_update (&inter->press, now);

  if (inter->ripple_active) {
    gdouble p = (now - inter->ripple_start) / RIPPLE_DURATION;
    if (p >= 1.0) {
      inter->ripple_active = FALSE;
      inter->ripple_progress = 1.0f;
    } else {
      inter->ripple_progress = (gfloat) p;
    }
  }

  if (inter->widget)
    gtk_widget_queue_draw (inter->widget);

  running = m3_anim_is_running (&inter->hover, now) ||
            m3_anim_is_running (&inter->press, now) ||
            inter->ripple_active;

  if (!running)
    inter->ticker = 0;

  return running;
}

static void
request_tick (M3Interaction *inter)
{
  if (!inter->ticker)
    inter->ticker = g_timeout_add (16, interaction_tick, inter);
}

void
m3_interaction_set_hover (M3Interaction *inter, gboolean hover)
{
  m3_anim_set_target (&inter->hover, hover ? 1.0f : 0.0f, HOVER_DURATION);
  if (!hover)
    m3_anim_set_target (&inter->press, 0.0f, PRESS_DURATION);
  request_tick (inter);
}

void
m3_interaction_set_focus (M3Interaction *inter, gboolean focused)
{
  inter->focused = focused;
  if (inter->widget)
    gtk_widget_queue_draw (inter->widget);
}

static gfloat
allocation_w (M3Interaction *inter)
{
  return inter->widget ? inter->widget->allocation.width : 0;
}

static gfloat
allocation_h (M3Interaction *inter)
{
  return inter->widget ? inter->widget->allocation.height : 0;
}

void
m3_interaction_press (M3Interaction *inter, gdouble x, gdouble y)
{
  gfloat w = allocation_w (inter);
  gfloat h = allocation_h (inter);
  gdouble dx = MAX (x, w - x);
  gdouble dy = MAX (y, h - y);

  m3_anim_set_target (&inter->press, 1.0f, PRESS_DURATION);

  inter->ripple_x = (gfloat) x;
  inter->ripple_y = (gfloat) y;
  inter->ripple_max_radius = (gfloat) sqrt (dx * dx + dy * dy);
  inter->ripple_start = m3_now ();
  inter->ripple_progress = 0;
  inter->ripple_active = TRUE;

  request_tick (inter);
}

void
m3_interaction_release (M3Interaction *inter)
{
  m3_anim_set_target (&inter->press, 0.0f, PRESS_DURATION);
  request_tick (inter);
}

gboolean
m3_interaction_is_animating (M3Interaction *inter)
{
  gdouble now = m3_now ();
  return m3_anim_is_running (&inter->hover, now) ||
         m3_anim_is_running (&inter->press, now) ||
         inter->ripple_active;
}

void
m3_interaction_draw_state (M3Interaction *inter, cairo_t *cr,
                           gdouble x, gdouble y, gdouble w, gdouble h,
                           gdouble radius, M3Color state_color)
{
  gdouble alpha;

  alpha = inter->hover.value * M3_STATE_HOVER +
          inter->press.value * M3_STATE_PRESSED +
          (inter->focused ? M3_STATE_FOCUS : 0.0);

  if (alpha <= 0.002 || w <= 0 || h <= 0)
    return;

  cairo_save (cr);
  m3_canvas_rounded_rect (cr, x, y, w, h, radius);
  cairo_clip (cr);
  cairo_set_source_rgba (cr, state_color.r, state_color.g, state_color.b,
                         CLAMP (alpha, 0.0, 1.0) * state_color.a);
  cairo_paint (cr);
  cairo_restore (cr);
}

void
m3_interaction_draw_ripple (M3Interaction *inter, cairo_t *cr,
                            gdouble x, gdouble y, gdouble w, gdouble h,
                            gdouble radius, M3Color ripple_color)
{
  gdouble r, alpha;

  if (!inter->ripple_active && inter->ripple_progress >= 1.0)
    return;
  if (!inter->ripple_active)
    return;

  r = inter->ripple_max_radius * (0.35 + 0.65 * m3_ease_out (inter->ripple_progress));
  alpha = 0.12 * (1.0 - inter->ripple_progress);

  if (r <= 0 || alpha <= 0.001)
    return;

  cairo_save (cr);
  m3_canvas_rounded_rect (cr, x, y, w, h, radius);
  cairo_clip (cr);
  cairo_set_source_rgba (cr, ripple_color.r, ripple_color.g, ripple_color.b,
                         alpha * ripple_color.a);
  cairo_arc (cr, inter->ripple_x, inter->ripple_y, r, 0, 2 * M_PI);
  cairo_fill (cr);
  cairo_restore (cr);
}

/* Automatic click binding ----------------------------------------------- */

static gboolean
on_enter (GtkWidget *widget, GdkEventCrossing *event, gpointer data)
{
  M3Interaction *inter = data;

  if (event->detail == GDK_NOTIFY_INFERIOR)
    return FALSE;

  m3_interaction_set_hover (inter, TRUE);
  return FALSE;
}

static gboolean
on_leave (GtkWidget *widget, GdkEventCrossing *event, gpointer data)
{
  M3Interaction *inter = data;

  if (event->detail == GDK_NOTIFY_INFERIOR)
    return FALSE;

  m3_interaction_set_hover (inter, FALSE);
  return FALSE;
}

static gboolean
on_press (GtkWidget *widget, GdkEventButton *event, gpointer data)
{
  M3Interaction *inter = data;

  if (event->button != 1)
    return FALSE;
  if (!GTK_WIDGET_SENSITIVE (widget) || !GTK_WIDGET_IS_SENSITIVE (widget))
    return FALSE;

  gtk_widget_grab_focus (widget);
  m3_interaction_press (inter, event->x, event->y);
  gtk_grab_add (widget);
  return TRUE;
}

static gboolean
on_release (GtkWidget *widget, GdkEventButton *event, gpointer data)
{
  M3Interaction *inter = data;
  gboolean inside;

  if (event->button != 1)
    return FALSE;

  inside = event->x >= 0 && event->y >= 0 &&
           event->x < widget->allocation.width &&
           event->y < widget->allocation.height;

  m3_interaction_release (inter);

  if (gtk_grab_get_current () == widget)
    gtk_grab_remove (widget);

  if (inside && inter->activate)
    inter->activate (inter->activate_data);

  return TRUE;
}

static gboolean
on_key_press (GtkWidget *widget, GdkEventKey *event, gpointer data)
{
  M3Interaction *inter = data;

  if (event->keyval == GDK_space || event->keyval == GDK_Return ||
      event->keyval == GDK_KP_Enter) {
    m3_interaction_press (inter,
                          widget->allocation.width / 2.0,
                          widget->allocation.height / 2.0);
    m3_interaction_release (inter);
    if (inter->activate)
      inter->activate (inter->activate_data);
    return TRUE;
  }

  return FALSE;
}

static gboolean
on_focus_in (GtkWidget *widget, GdkEventFocus *event, gpointer data)
{
  m3_interaction_set_focus (data, TRUE);
  return FALSE;
}

static gboolean
on_focus_out (GtkWidget *widget, GdkEventFocus *event, gpointer data)
{
  m3_interaction_set_focus (data, FALSE);
  return FALSE;
}

void
m3_interaction_bind_click (M3Interaction *inter,
                           void (*activate) (gpointer data),
                           gpointer data)
{
  inter->activate = activate;
  inter->activate_data = data;

  g_signal_connect (inter->widget, "enter-notify-event",
                    G_CALLBACK (on_enter), inter);
  g_signal_connect (inter->widget, "leave-notify-event",
                    G_CALLBACK (on_leave), inter);
  g_signal_connect (inter->widget, "button-press-event",
                    G_CALLBACK (on_press), inter);
  g_signal_connect (inter->widget, "button-release-event",
                    G_CALLBACK (on_release), inter);
  g_signal_connect (inter->widget, "key-press-event",
                    G_CALLBACK (on_key_press), inter);
  g_signal_connect (inter->widget, "focus-in-event",
                    G_CALLBACK (on_focus_in), inter);
  g_signal_connect (inter->widget, "focus-out-event",
                    G_CALLBACK (on_focus_out), inter);
}
