/* m3-feedback.c - modal dialogs and snackbars */

#include "m3/m3-feedback.h"
#include "m3/m3-theme.h"
#include "m3/m3-canvas.h"

#include "m3-private.h"

#include <gdk/gdkkeysyms.h>
#include <math.h>

static gint
measure_wrapped_height (const gchar *text, PangoFontDescription *font, gint width)
{
  cairo_surface_t *surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, 8, 8);
  cairo_t *cr = cairo_create (surface);
  PangoLayout *layout = pango_cairo_create_layout (cr);
  gint w, h;

  pango_layout_set_font_description (layout, font);
  pango_layout_set_text (layout, text ? text : "", -1);
  pango_layout_set_width (layout, width * PANGO_SCALE);
  pango_layout_set_wrap (layout, PANGO_WRAP_WORD_CHAR);
  pango_layout_get_pixel_size (layout, &w, &h);

  g_object_unref (layout);
  cairo_destroy (cr);
  cairo_surface_destroy (surface);

  return h;
}

/* ====================================================================== */
/* M3Dialog                                                               */
/* ====================================================================== */

enum {
  DIALOG_SIGNAL_RESPONSE,
  DIALOG_SIGNAL_LAST
};

static guint dialog_signals[DIALOG_SIGNAL_LAST] = { 0 };

static void m3_dialog_class_init (M3DialogClass *klass);
static void m3_dialog_init (M3Dialog *self);
static void m3_dialog_finalize (GObject *object);
static gboolean m3_dialog_expose (GtkWidget *widget, GdkEventExpose *event);
static gboolean m3_dialog_press (GtkWidget *widget, GdkEventButton *event);
static gboolean m3_dialog_release (GtkWidget *widget, GdkEventButton *event);
static gboolean m3_dialog_motion (GtkWidget *widget, GdkEventMotion *event);
static gboolean m3_dialog_leave (GtkWidget *widget, GdkEventCrossing *event);
static gboolean m3_dialog_key (GtkWidget *widget, GdkEventKey *event);
static gboolean m3_dialog_delete (GtkWidget *widget, GdkEventAny *event);

G_DEFINE_TYPE (M3Dialog, m3_dialog, GTK_TYPE_WINDOW)

#define DIALOG_WIDTH 400
#define DIALOG_PADDING 24
#define DIALOG_ACTION_H 40

static void
dialog_action_rects (M3Dialog *self, GArray *rects, gint width, gint y)
{
  gint x = width - DIALOG_PADDING;
  gint count = (gint) self->actions->len;

  for (gint i = count - 1; i >= 0; i--) {
    M3DialogAction *action = &g_array_index (self->actions, M3DialogAction, i);
    gdouble tw = m3_canvas_text_width (action->label, m3f (M3_TYPE_LABEL_LARGE));
    gint w = (gint) ceil (tw) + 24;
    GdkRectangle r;

    x -= w;

    r.x = x;
    r.y = y;
    r.width = w;
    r.height = DIALOG_ACTION_H;

    g_array_prepend_val (rects, r);
    x -= 8;
  }
}

static gint
dialog_content_height (M3Dialog *self)
{
  gint height = DIALOG_PADDING;

  if (self->icon_name)
    height += 24 + 16;
  if (self->title)
    height += 32;
  if (self->text)
    height += 8 + measure_wrapped_height (self->text, m3f (M3_TYPE_BODY_MEDIUM),
                                          DIALOG_WIDTH - DIALOG_PADDING * 2);
  if (self->actions->len > 0)
    height += 24 + DIALOG_ACTION_H;

  height += DIALOG_PADDING;

  return height;
}

static void
m3_dialog_update_size (M3Dialog *self)
{
  gint height = dialog_content_height (self);

  gtk_widget_set_size_request (GTK_WIDGET (self), DIALOG_WIDTH, height);
  gtk_window_resize (GTK_WINDOW (self), DIALOG_WIDTH, height);
}

static void
dialog_finish (M3Dialog *self, gint response_id)
{
  if (!self->running)
    return;

  self->response_id = response_id;
  self->running = FALSE;

  g_signal_emit (self, dialog_signals[DIALOG_SIGNAL_RESPONSE], 0, response_id);
  gtk_widget_hide (GTK_WIDGET (self));
}

static void
m3_dialog_on_destroy (GtkObject *object, gpointer data)
{
  M3Dialog *self = M3_DIALOG (object);

  m3_theme_unfollow (GTK_WIDGET (self));
  if (self->running) {
    self->running = FALSE;
    self->response_id = GTK_RESPONSE_NONE;
  }
}

static void
m3_dialog_class_init (M3DialogClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->finalize = m3_dialog_finalize;

  widget_class->expose_event = m3_dialog_expose;
  widget_class->button_press_event = m3_dialog_press;
  widget_class->button_release_event = m3_dialog_release;
  widget_class->motion_notify_event = m3_dialog_motion;
  widget_class->leave_notify_event = m3_dialog_leave;
  widget_class->key_press_event = m3_dialog_key;
  widget_class->delete_event = m3_dialog_delete;

  dialog_signals[DIALOG_SIGNAL_RESPONSE] =
    g_signal_new ("response",
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (M3DialogClass, response),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__INT,
                  G_TYPE_NONE, 1, G_TYPE_INT);
}

static void
set_window_bg (GtkWidget *widget, M3Color color)
{
  GdkColor gc;

  gc.red = (guint16) (color.r * 65535);
  gc.green = (guint16) (color.g * 65535);
  gc.blue = (guint16) (color.b * 65535);
  gc.pixel = 0;

  gtk_widget_modify_bg (widget, GTK_STATE_NORMAL, &gc);
  gtk_widget_modify_bg (widget, GTK_STATE_PRELIGHT, &gc);
  gtk_widget_modify_bg (widget, GTK_STATE_ACTIVE, &gc);
}

static void
m3_dialog_apply_bg (M3Dialog *self)
{
  set_window_bg (GTK_WIDGET (self), m3c (M3_COLOR_SURFACE_CONTAINER_HIGH));
}

static void
m3_snackbar_apply_bg (M3Snackbar *self)
{
  set_window_bg (GTK_WIDGET (self), m3c (M3_COLOR_INVERSE_SURFACE));
}

static void
m3_dialog_init (M3Dialog *self)
{
  self->title = NULL;
  self->text = NULL;
  self->icon_name = NULL;
  self->actions = g_array_new (FALSE, TRUE, sizeof (M3DialogAction));
  self->hover_action = -1;
  self->pressed_action = -1;
  self->response_id = GTK_RESPONSE_NONE;
  self->running = FALSE;

  gtk_window_set_decorated (GTK_WINDOW (self), FALSE);
  gtk_window_set_resizable (GTK_WINDOW (self), FALSE);
  gtk_window_set_modal (GTK_WINDOW (self), TRUE);
  gtk_window_set_skip_taskbar_hint (GTK_WINDOW (self), TRUE);
  gtk_window_set_skip_pager_hint (GTK_WINDOW (self), TRUE);
  gtk_window_set_type_hint (GTK_WINDOW (self), GDK_WINDOW_TYPE_HINT_DIALOG);
  gtk_window_set_position (GTK_WINDOW (self), GTK_WIN_POS_CENTER_ON_PARENT);
  gtk_container_set_border_width (GTK_CONTAINER (self), 0);

  /* No compositor assumed: paint an opaque card instead of an ARGB window. */
  gtk_widget_set_colormap (GTK_WIDGET (self), gdk_colormap_get_system ());
  m3_dialog_apply_bg (self);

  gtk_widget_add_events (GTK_WIDGET (self),
                         GDK_POINTER_MOTION_MASK | GDK_LEAVE_NOTIFY_MASK |
                         GDK_BUTTON_PRESS_MASK | GDK_BUTTON_RELEASE_MASK);

  gtk_widget_set_size_request (GTK_WIDGET (self), DIALOG_WIDTH,
                               dialog_content_height (self));

  m3_theme_follow (GTK_WIDGET (self));

  g_signal_connect (self, "destroy", G_CALLBACK (m3_dialog_on_destroy), NULL);

  m3_dialog_update_size (self);
}

static void
m3_dialog_finalize (GObject *object)
{
  M3Dialog *self = M3_DIALOG (object);

  g_free (self->title);
  g_free (self->text);
  g_free (self->icon_name);

  for (guint i = 0; i < self->actions->len; i++) {
    M3DialogAction *action = &g_array_index (self->actions, M3DialogAction, i);
    g_free (action->label);
  }
  g_array_free (self->actions, TRUE);

  G_OBJECT_CLASS (m3_dialog_parent_class)->finalize (object);
}

M3Dialog *
m3_dialog_new (const gchar *title, const gchar *text)
{
  M3Dialog *self = g_object_new (M3_TYPE_DIALOG, NULL);

  self->title = g_strdup (title);
  self->text = g_strdup (text);

  m3_dialog_update_size (self);

  return self;
}

void
m3_dialog_set_icon (M3Dialog *self, const gchar *icon_name)
{
  g_return_if_fail (M3_IS_DIALOG (self));

  g_free (self->icon_name);
  self->icon_name = g_strdup (icon_name);
  m3_dialog_update_size (self);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

void
m3_dialog_add_action (M3Dialog *self, const gchar *label, gint response_id)
{
  M3DialogAction action;

  g_return_if_fail (M3_IS_DIALOG (self));

  action.label = g_strdup (label);
  action.response_id = response_id;
  action.primary = FALSE;

  g_array_append_val (self->actions, action);

  m3_dialog_update_size (self);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

void
m3_dialog_set_primary_action (M3Dialog *self, const gchar *label)
{
  g_return_if_fail (M3_IS_DIALOG (self));

  m3_dialog_add_action (self, label, GTK_RESPONSE_OK);

  if (self->actions->len > 0) {
    M3DialogAction *action = &g_array_index (self->actions, M3DialogAction,
                                             self->actions->len - 1);
    action->primary = TRUE;
  }
}

gint
m3_dialog_run (M3Dialog *self, GtkWindow *parent)
{
  g_return_val_if_fail (M3_IS_DIALOG (self), GTK_RESPONSE_NONE);

  if (parent)
    gtk_window_set_transient_for (GTK_WINDOW (self), parent);

  self->response_id = GTK_RESPONSE_NONE;
  self->running = TRUE;

  gtk_widget_show_all (GTK_WIDGET (self));
  gtk_window_present (GTK_WINDOW (self));

  gtk_grab_add (GTK_WIDGET (self));

  while (self->running)
    gtk_main_iteration_do (TRUE);

  if (gtk_grab_get_current () == GTK_WIDGET (self))
    gtk_grab_remove (GTK_WIDGET (self));

  gtk_widget_hide (GTK_WIDGET (self));

  return self->response_id;
}

void
m3_dialog_close (M3Dialog *self)
{
  g_return_if_fail (M3_IS_DIALOG (self));

  dialog_finish (self, GTK_RESPONSE_CANCEL);
}

static gboolean
m3_dialog_delete (GtkWidget *widget, GdkEventAny *event)
{
  dialog_finish (M3_DIALOG (widget), GTK_RESPONSE_DELETE_EVENT);
  return TRUE;
}

static void
dialog_draw (M3Dialog *self, cairo_t *cr, gint w, gint h)
{
  gint y = DIALOG_PADDING;
  M3Color surface = m3c (M3_COLOR_SURFACE_CONTAINER_HIGH);
  gdouble radius = 28;

  /* Always opaque: X11 sessions without a compositor cannot blend ARGB. */
  m3_canvas_fill_rounded (cr, m3c (M3_COLOR_SURFACE), 0, 0, w, h, 0);

  m3_canvas_shadow (cr, 4, 4, w - 8, h - 8, radius, 3, m3c (M3_COLOR_SHADOW));
  m3_canvas_fill_rounded (cr, surface, 4, 4, w - 8, h - 8, radius);

  if (self->icon_name) {
    m3_canvas_icon (cr, self->icon_name, 24, m3c (M3_COLOR_SECONDARY),
                    (w - 24) / 2.0, y);
    y += 24 + 16;
  }

  if (self->title) {
    m3_canvas_text (cr, self->title, m3f (M3_TYPE_HEADLINE_SMALL),
                    m3c (M3_COLOR_ON_SURFACE), DIALOG_PADDING, y,
                    w - DIALOG_PADDING * 2, 32, PANGO_ALIGN_LEFT);
    y += 32;
  }

  if (self->text) {
    gint text_h = measure_wrapped_height (self->text, m3f (M3_TYPE_BODY_MEDIUM),
                                          w - DIALOG_PADDING * 2);
    m3_canvas_text_block (cr, self->text, m3f (M3_TYPE_BODY_MEDIUM),
                          m3c (M3_COLOR_ON_SURFACE_VARIANT),
                          DIALOG_PADDING, y + 8,
                          w - DIALOG_PADDING * 2, text_h, PANGO_ALIGN_LEFT);
    y += 8 + text_h;
  }

  if (self->actions->len > 0) {
    GArray *rects = g_array_new (FALSE, TRUE, sizeof (GdkRectangle));
    gint action_y = h - DIALOG_PADDING - DIALOG_ACTION_H;

    dialog_action_rects (self, rects, w, action_y);

    for (guint i = 0; i < rects->len && i < self->actions->len; i++) {
      GdkRectangle *r = &g_array_index (rects, GdkRectangle, i);
      M3DialogAction *action = &g_array_index (self->actions, M3DialogAction, i);
      M3Color fg = m3c (M3_COLOR_PRIMARY);

      if ((gint) i == self->hover_action || (gint) i == self->pressed_action) {
        gdouble alpha = (gint) i == self->pressed_action
                          ? M3_STATE_PRESSED : M3_STATE_HOVER;
        cairo_set_source_rgba (cr, fg.r, fg.g, fg.b, alpha);
        m3_canvas_fill_rounded (cr, m3_color_alpha (fg, alpha),
                                r->x, r->y, r->width, r->height, 20);
      }

      m3_canvas_text (cr, action->label, m3f (M3_TYPE_LABEL_LARGE), fg,
                      r->x, r->y, r->width, r->height, PANGO_ALIGN_CENTER);
    }

    g_array_free (rects, TRUE);
  }
}

static gboolean
m3_dialog_expose (GtkWidget *widget, GdkEventExpose *event)
{
  cairo_t *cr = gdk_cairo_create (widget->window);
  gint w = widget->allocation.width;
  gint h = widget->allocation.height;

  dialog_draw (M3_DIALOG (widget), cr, w, h);

  cairo_destroy (cr);
  return FALSE;
}

static gint
dialog_action_at (M3Dialog *self, gdouble x, gdouble y)
{
  GArray *rects;
  gint result = -1;
  gint w = GTK_WIDGET (self)->allocation.width;
  gint h = GTK_WIDGET (self)->allocation.height;

  if (self->actions->len == 0)
    return -1;

  rects = g_array_new (FALSE, TRUE, sizeof (GdkRectangle));
  dialog_action_rects (self, rects, w, h - DIALOG_PADDING - DIALOG_ACTION_H);

  for (guint i = 0; i < rects->len; i++) {
    GdkRectangle *r = &g_array_index (rects, GdkRectangle, i);
    if (x >= r->x && x <= r->x + r->width && y >= r->y && y <= r->y + r->height) {
      result = (gint) i;
      break;
    }
  }

  g_array_free (rects, TRUE);
  return result;
}

static gboolean
m3_dialog_press (GtkWidget *widget, GdkEventButton *event)
{
  M3Dialog *self = M3_DIALOG (widget);
  gint index;

  if (event->button != 1)
    return FALSE;

  index = dialog_action_at (self, event->x, event->y);
  self->pressed_action = index;

  if (index < 0) {
    /* click on the scrim area closes the dialog */
    dialog_finish (self, GTK_RESPONSE_CANCEL);
    return TRUE;
  }

  gtk_widget_queue_draw (widget);
  return TRUE;
}

static gboolean
m3_dialog_release (GtkWidget *widget, GdkEventButton *event)
{
  M3Dialog *self = M3_DIALOG (widget);
  gint index;

  if (event->button != 1)
    return FALSE;

  index = dialog_action_at (self, event->x, event->y);

  if (index >= 0 && index == self->pressed_action) {
    M3DialogAction *action = &g_array_index (self->actions, M3DialogAction, index);
    self->pressed_action = -1;
    dialog_finish (self, action->response_id);
    return TRUE;
  }

  self->pressed_action = -1;
  gtk_widget_queue_draw (widget);
  return TRUE;
}

static gboolean
m3_dialog_motion (GtkWidget *widget, GdkEventMotion *event)
{
  M3Dialog *self = M3_DIALOG (widget);
  gint index = dialog_action_at (self, event->x, event->y);

  if (index != self->hover_action) {
    self->hover_action = index;
    gtk_widget_queue_draw (widget);
  }

  return FALSE;
}

static gboolean
m3_dialog_leave (GtkWidget *widget, GdkEventCrossing *event)
{
  M3Dialog *self = M3_DIALOG (widget);

  if (self->hover_action != -1) {
    self->hover_action = -1;
    gtk_widget_queue_draw (widget);
  }

  return FALSE;
}

static gboolean
m3_dialog_key (GtkWidget *widget, GdkEventKey *event)
{
  M3Dialog *self = M3_DIALOG (widget);

  if (event->keyval == GDK_Escape) {
    dialog_finish (self, GTK_RESPONSE_CANCEL);
    return TRUE;
  }

  if (event->keyval == GDK_Return || event->keyval == GDK_KP_Enter) {
    for (guint i = 0; i < self->actions->len; i++) {
      M3DialogAction *action = &g_array_index (self->actions, M3DialogAction, i);
      if (action->primary) {
        dialog_finish (self, action->response_id);
        return TRUE;
      }
    }
  }

  return FALSE;
}

/* ====================================================================== */
/* M3Snackbar                                                             */
/* ====================================================================== */

static void m3_snackbar_class_init (M3SnackbarClass *klass);
static void m3_snackbar_init (M3Snackbar *self);
static void m3_snackbar_finalize (GObject *object);
static gboolean m3_snackbar_expose (GtkWidget *widget, GdkEventExpose *event);
static gboolean m3_snackbar_press (GtkWidget *widget, GdkEventButton *event);
static gboolean m3_snackbar_release (GtkWidget *widget, GdkEventButton *event);
static gboolean m3_snackbar_motion (GtkWidget *widget, GdkEventMotion *event);
static gboolean m3_snackbar_leave (GtkWidget *widget, GdkEventCrossing *event);

G_DEFINE_TYPE (M3Snackbar, m3_snackbar, GTK_TYPE_WINDOW)

static gboolean m3_snackbar_hide_timeout (gpointer data);

#define SNACKBAR_HEIGHT 48
#define SNACKBAR_MAX_WIDTH 560

static void
m3_snackbar_on_destroy (GtkObject *object, gpointer data)
{
  M3Snackbar *self = M3_SNACKBAR (object);

  m3_theme_unfollow (GTK_WIDGET (self));
  if (self->hide_timer) {
    g_source_remove (self->hide_timer);
    self->hide_timer = 0;
  }
}

static void
m3_snackbar_class_init (M3SnackbarClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->finalize = m3_snackbar_finalize;

  widget_class->expose_event = m3_snackbar_expose;
  widget_class->button_press_event = m3_snackbar_press;
  widget_class->button_release_event = m3_snackbar_release;
  widget_class->motion_notify_event = m3_snackbar_motion;
  widget_class->leave_notify_event = m3_snackbar_leave;
}

static void
m3_snackbar_init (M3Snackbar *self)
{
  self->message = NULL;
  self->action_label = NULL;
  self->action_cb = NULL;
  self->action_data = NULL;
  self->hover_action = -1;
  self->pressed_action = -1;
  self->action_hover = FALSE;
  self->hide_timer = 0;
  self->anchor = NULL;

  gtk_window_set_decorated (GTK_WINDOW (self), FALSE);
  gtk_window_set_resizable (GTK_WINDOW (self), FALSE);
  gtk_window_set_type_hint (GTK_WINDOW (self), GDK_WINDOW_TYPE_HINT_UTILITY);
  gtk_window_set_skip_taskbar_hint (GTK_WINDOW (self), TRUE);
  gtk_window_set_skip_pager_hint (GTK_WINDOW (self), TRUE);
  gtk_window_set_accept_focus (GTK_WINDOW (self), FALSE);
  gtk_window_set_focus_on_map (GTK_WINDOW (self), FALSE);

  gtk_widget_set_colormap (GTK_WIDGET (self), gdk_colormap_get_system ());
  m3_snackbar_apply_bg (self);

  gtk_widget_add_events (GTK_WIDGET (self),
                         GDK_POINTER_MOTION_MASK | GDK_LEAVE_NOTIFY_MASK |
                         GDK_BUTTON_PRESS_MASK | GDK_BUTTON_RELEASE_MASK);

  m3_theme_follow (GTK_WIDGET (self));

  g_signal_connect (self, "destroy", G_CALLBACK (m3_snackbar_on_destroy), NULL);
}

static void
m3_snackbar_finalize (GObject *object)
{
  M3Snackbar *self = M3_SNACKBAR (object);

  g_free (self->message);
  g_free (self->action_label);

  G_OBJECT_CLASS (m3_snackbar_parent_class)->finalize (object);
}

M3Snackbar *
m3_snackbar_new (GtkWidget *anchor)
{
  M3Snackbar *self = g_object_new (M3_TYPE_SNACKBAR, NULL);

  self->anchor = anchor;
  return self;
}

static gint
snackbar_action_x (M3Snackbar *self, gint w)
{
  gint x = w - 16;
  gdouble tw;

  if (!self->action_label)
    return -1;

  tw = m3_canvas_text_width (self->action_label, m3f (M3_TYPE_LABEL_LARGE));

  return x - (gint) ceil (tw) - 12;
}

static void
snackbar_reposition (M3Snackbar *self, gint w, gint h)
{
  GtkWidget *toplevel;
  gint tx = 0, ty = 0, tw = 800, th = 600;

  if (!self->anchor)
    return;

  toplevel = gtk_widget_get_toplevel (self->anchor);

  if (!toplevel || !GTK_IS_WINDOW (toplevel))
    return;

  gtk_window_get_position (GTK_WINDOW (toplevel), &tx, &ty);
  gtk_window_get_size (GTK_WINDOW (toplevel), &tw, &th);

  gtk_window_move (GTK_WINDOW (self),
                   tx + (tw - w) / 2,
                   ty + th - h - 16);
}

void
m3_snackbar_show (M3Snackbar *self, const gchar *message,
                  const gchar *action_label,
                  GCallback action_cb, gpointer action_data)
{
  gint text_w, width, height = SNACKBAR_HEIGHT;

  g_return_if_fail (M3_IS_SNACKBAR (self));

  g_free (self->message);
  self->message = g_strdup (message);
  g_free (self->action_label);
  self->action_label = g_strdup (action_label);
  self->action_cb = action_cb;
  self->action_data = action_data;

  text_w = (gint) ceil (m3_canvas_text_width (message, m3f (M3_TYPE_BODY_MEDIUM)));

  if (self->action_label) {
    width = text_w + 16 + 16 + (gint) ceil (m3_canvas_text_width (self->action_label,
                                                                  m3f (M3_TYPE_LABEL_LARGE))) + 24 + 16;
  } else {
    width = text_w + 32;
  }

  width = CLAMP (width, 200, SNACKBAR_MAX_WIDTH);
  height = MAX (height, SNACKBAR_HEIGHT);

  gtk_widget_set_size_request (GTK_WIDGET (self), width, height);
  gtk_window_resize (GTK_WINDOW (self), width, height);
  gtk_widget_realize (GTK_WIDGET (self));
  gtk_widget_show_all (GTK_WIDGET (self));
  snackbar_reposition (self, width, height);
  gtk_window_present (GTK_WINDOW (self));
  if (GTK_WIDGET (self)->window)
    gdk_window_raise (GTK_WIDGET (self)->window);

  if (self->hide_timer) {
    g_source_remove (self->hide_timer);
    self->hide_timer = 0;
  }

  self->hide_timer = g_timeout_add (4000, (GSourceFunc) m3_snackbar_hide_timeout, self);
}

static gboolean
m3_snackbar_hide_timeout (gpointer data)
{
  M3Snackbar *self = M3_SNACKBAR (data);

  self->hide_timer = 0;
  gtk_widget_hide (GTK_WIDGET (self));

  return FALSE;
}

void
m3_snackbar_hide (M3Snackbar *self)
{
  g_return_if_fail (M3_IS_SNACKBAR (self));

  if (self->hide_timer) {
    g_source_remove (self->hide_timer);
    self->hide_timer = 0;
  }

  gtk_widget_hide (GTK_WIDGET (self));
}

static gboolean
m3_snackbar_expose (GtkWidget *widget, GdkEventExpose *event)
{
  M3Snackbar *self = M3_SNACKBAR (widget);
  cairo_t *cr = gdk_cairo_create (widget->window);
  gint w = widget->allocation.width;
  gint h = widget->allocation.height;
  gboolean composited = gtk_widget_is_composited (widget);
  gint action_x = snackbar_action_x (self, w);

  cairo_rectangle (cr, event->area.x, event->area.y,
                   event->area.width, event->area.height);
  cairo_clip (cr);

  if (composited) {
    cairo_set_operator (cr, CAIRO_OPERATOR_SOURCE);
    cairo_set_source_rgba (cr, 0, 0, 0, 0);
    cairo_paint (cr);
    cairo_set_operator (cr, CAIRO_OPERATOR_OVER);
  } else {
    m3_canvas_fill_rounded (cr, m3c (M3_COLOR_SURFACE), 0, 0, w, h, 0);
  }

  m3_canvas_shadow (cr, 4, 4, w - 8, h - 4, 4, 3, m3c (M3_COLOR_SHADOW));
  m3_canvas_fill_rounded (cr, m3c (M3_COLOR_INVERSE_SURFACE),
                          4, 2, w - 8, h - 4, 4);

  if (action_x > 0) {
    if (self->action_hover) {
      M3Color fg = m3c (M3_COLOR_INVERSE_PRIMARY);
      cairo_set_source_rgba (cr, fg.r, fg.g, fg.b, M3_STATE_HOVER);
      m3_canvas_fill_rounded (cr, m3_color_alpha (fg, M3_STATE_HOVER),
                              action_x - 12, (h - 40) / 2.0,
                              w - action_x - 4, 40, 4);
    }

    m3_canvas_text (cr, self->action_label, m3f (M3_TYPE_LABEL_LARGE),
                    m3c (M3_COLOR_INVERSE_PRIMARY),
                    action_x, 0, w - action_x - 16, h, PANGO_ALIGN_LEFT);

    m3_canvas_text (cr, self->message, m3f (M3_TYPE_BODY_MEDIUM),
                    m3c (M3_COLOR_INVERSE_ON_SURFACE),
                    16, 0, action_x - 24, h, PANGO_ALIGN_LEFT);
  } else {
    m3_canvas_text (cr, self->message, m3f (M3_TYPE_BODY_MEDIUM),
                    m3c (M3_COLOR_INVERSE_ON_SURFACE),
                    16, 0, w - 32, h, PANGO_ALIGN_LEFT);
  }

  cairo_destroy (cr);
  return FALSE;
}

static gboolean
m3_snackbar_press (GtkWidget *widget, GdkEventButton *event)
{
  M3Snackbar *self = M3_SNACKBAR (widget);
  gint w = widget->allocation.width;
  gint action_x = snackbar_action_x (self, w);

  if (event->button != 1)
    return FALSE;

  if (action_x > 0 && event->x >= action_x - 12) {
    self->pressed_action = 0;
    gtk_widget_queue_draw (widget);
    return TRUE;
  }

  return FALSE;
}

static gboolean
m3_snackbar_release (GtkWidget *widget, GdkEventButton *event)
{
  M3Snackbar *self = M3_SNACKBAR (widget);
  gint w = widget->allocation.width;
  gint action_x = snackbar_action_x (self, w);

  if (event->button != 1)
    return FALSE;

  if (self->pressed_action == 0 && event->x >= action_x - 12) {
    GCallback cb = self->action_cb;
    gpointer cb_data = self->action_data;

    self->pressed_action = -1;
    m3_snackbar_hide (self);

    if (cb)
      ((void (*) (gpointer)) cb) (cb_data);

    return TRUE;
  }

  self->pressed_action = -1;
  return FALSE;
}

static gboolean
m3_snackbar_motion (GtkWidget *widget, GdkEventMotion *event)
{
  M3Snackbar *self = M3_SNACKBAR (widget);
  gint action_x = snackbar_action_x (self, widget->allocation.width);
  gboolean hover = action_x > 0 && event->x >= action_x - 12;

  if (hover != self->action_hover) {
    self->action_hover = hover;
    gtk_widget_queue_draw (widget);
  }

  return FALSE;
}

static gboolean
m3_snackbar_leave (GtkWidget *widget, GdkEventCrossing *event)
{
  M3Snackbar *self = M3_SNACKBAR (widget);

  if (self->action_hover) {
    self->action_hover = FALSE;
    gtk_widget_queue_draw (widget);
  }

  return FALSE;
}
