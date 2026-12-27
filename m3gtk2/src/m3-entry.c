/* m3-entry.c - Material 3 filled and outlined text fields */

#include "m3/m3-entry.h"
#include "m3/m3-theme.h"
#include "m3/m3-canvas.h"
#include "m3/m3-interaction.h"

#include "m3-private.h"

#include <math.h>

static void m3_entry_class_init (M3EntryClass *klass);
static void m3_entry_init (M3Entry *self);
static void m3_entry_finalize (GObject *object);
static void m3_entry_size_request (GtkWidget *widget, GtkRequisition *requisition);
static void m3_entry_size_allocate (GtkWidget *widget, GtkAllocation *allocation);
static gboolean m3_entry_expose (GtkWidget *widget, GdkEventExpose *event);
static gboolean m3_entry_button_press (GtkWidget *widget, GdkEventButton *event, gpointer data);

G_DEFINE_TYPE (M3Entry, m3_entry, GTK_TYPE_BIN)

enum {
  ENTRY_SIGNAL_CHANGED,
  ENTRY_SIGNAL_ACTIVATE,
  ENTRY_SIGNAL_LAST
};

static guint entry_signals[ENTRY_SIGNAL_LAST] = { 0 };

#define FIELD_HEIGHT 56
#define SUPPORT_HEIGHT 20

static gboolean
entry_has_text (M3Entry *self)
{
  const gchar *text = gtk_entry_get_text (GTK_ENTRY (self->entry));
  return text && *text;
}

static void entry_sync_float (M3Entry *self);

static void
entry_on_map (GtkWidget *widget, gpointer data)
{
  entry_sync_float (M3_ENTRY (widget));
}

static gboolean
entry_tick (gpointer data)
{
  M3Entry *self = M3_ENTRY (data);
  gdouble now = m3_now ();

  self->float_progress = m3_anim_update (&self->float_anim, now);
  gtk_widget_queue_draw (GTK_WIDGET (self));

  if (!m3_anim_is_running (&self->float_anim, now)) {
    self->anim_ticker = 0;
    return FALSE;
  }

  return TRUE;
}

static void
entry_sync_float (M3Entry *self)
{
  gboolean floated = entry_has_text (self) ||
                     gtk_widget_has_focus (self->entry);

  m3_anim_set_target (&self->float_anim, floated ? 1.0f : 0.0f, 0.16);

  /* While the label rests inside the field it acts as the placeholder, so
   * the real GtkEntry must not paint over it. */
  if (self->entry && self->label && *self->label) {
    if (gtk_widget_get_visible (self->entry) != floated) {
      if (floated)
        gtk_widget_show (self->entry);
      else
        gtk_widget_hide (self->entry);
      gtk_widget_queue_resize (GTK_WIDGET (self));
    }
  }

  if (self->anim_ticker == 0)
    self->anim_ticker = g_timeout_add (16, entry_tick, self);
}

static void
entry_apply_style (M3Entry *self)
{
  M3Color base = self->variant == M3_ENTRY_FILLED
                   ? m3c (M3_COLOR_SURFACE_CONTAINER_HIGHEST)
                   : m3c (M3_COLOR_SURFACE);
  M3Color text = m3c (M3_COLOR_ON_SURFACE);
  M3Color sel_bg = m3c (M3_COLOR_PRIMARY);
  M3Color sel_fg = m3c (M3_COLOR_ON_PRIMARY);
  GdkColor g_base, g_text, g_sel_bg, g_sel_fg;

  g_base.red = (guint16) (base.r * 65535);
  g_base.green = (guint16) (base.g * 65535);
  g_base.blue = (guint16) (base.b * 65535);
  g_base.pixel = 0;

  g_text.red = (guint16) (text.r * 65535);
  g_text.green = (guint16) (text.g * 65535);
  g_text.blue = (guint16) (text.b * 65535);
  g_text.pixel = 0;

  g_sel_bg.red = (guint16) (sel_bg.r * 65535);
  g_sel_bg.green = (guint16) (sel_bg.g * 65535);
  g_sel_bg.blue = (guint16) (sel_bg.b * 65535);
  g_sel_bg.pixel = 0;

  g_sel_fg.red = (guint16) (sel_fg.r * 65535);
  g_sel_fg.green = (guint16) (sel_fg.g * 65535);
  g_sel_fg.blue = (guint16) (sel_fg.b * 65535);
  g_sel_fg.pixel = 0;

  gtk_widget_modify_base (self->entry, GTK_STATE_NORMAL, &g_base);
  gtk_widget_modify_base (self->entry, GTK_STATE_INSENSITIVE, &g_base);
  gtk_widget_modify_text (self->entry, GTK_STATE_NORMAL, &g_text);
  gtk_widget_modify_base (self->entry, GTK_STATE_SELECTED, &g_sel_bg);
  gtk_widget_modify_text (self->entry, GTK_STATE_SELECTED, &g_sel_fg);
  gtk_widget_modify_cursor (self->entry, &g_text, &g_text);
  gtk_widget_modify_font (self->entry, m3f (M3_TYPE_BODY_LARGE));
}

static void
entry_theme_changed (M3Theme *theme, gpointer data)
{
  M3Entry *self = M3_ENTRY (data);

  if (self->entry)
    entry_apply_style (self);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

static void
entry_on_changed (GtkEditable *editable, gpointer data)
{
  M3Entry *self = M3_ENTRY (data);

  entry_sync_float (self);
  g_signal_emit (self, entry_signals[ENTRY_SIGNAL_CHANGED], 0);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

static void
entry_on_activate (GtkEntry *entry, gpointer data)
{
  M3Entry *self = M3_ENTRY (data);

  g_signal_emit (self, entry_signals[ENTRY_SIGNAL_ACTIVATE], 0);
}

static gboolean
entry_on_focus_in (GtkWidget *widget, GdkEventFocus *event, gpointer data)
{
  M3Entry *self = M3_ENTRY (data);

  entry_sync_float (self);
  gtk_widget_queue_draw (GTK_WIDGET (self));
  return FALSE;
}

static gboolean
entry_on_focus_out (GtkWidget *widget, GdkEventFocus *event, gpointer data)
{
  M3Entry *self = M3_ENTRY (data);

  entry_sync_float (self);
  gtk_widget_queue_draw (GTK_WIDGET (self));
  return FALSE;
}

static void
m3_entry_on_destroy (GtkObject *object, gpointer data)
{
  M3Entry *self = M3_ENTRY (object);

  if (self->anim_ticker) {
    g_source_remove (self->anim_ticker);
    self->anim_ticker = 0;
  }

  g_signal_handlers_disconnect_by_data (m3_theme_get_default (), self);
  if (self->entry)
    g_signal_handlers_disconnect_by_data (self->entry, self);
}

static void
m3_entry_class_init (M3EntryClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->finalize = m3_entry_finalize;

  widget_class->size_request = m3_entry_size_request;
  widget_class->size_allocate = m3_entry_size_allocate;
  widget_class->expose_event = m3_entry_expose;

  entry_signals[ENTRY_SIGNAL_CHANGED] =
    g_signal_new ("changed",
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (M3EntryClass, changed),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__VOID,
                  G_TYPE_NONE, 0);

  entry_signals[ENTRY_SIGNAL_ACTIVATE] =
    g_signal_new ("activate",
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (M3EntryClass, activate),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__VOID,
                  G_TYPE_NONE, 0);
}

static void
m3_entry_init (M3Entry *self)
{
  self->variant = M3_ENTRY_FILLED;
  self->label = NULL;
  self->supporting_text = NULL;
  self->leading_icon = NULL;
  self->trailing_icon = NULL;
  self->error = FALSE;
  self->show_counter = FALSE;
  self->password = FALSE;
  self->hovering = FALSE;
  self->anim_ticker = 0;

  m3_anim_init (&self->float_anim);
  self->float_progress = 0;

  m3_widget_init_visual (GTK_WIDGET (self));

  /* the real text field, stripped down to plain text */
  self->entry = gtk_entry_new ();
  gtk_entry_set_has_frame (GTK_ENTRY (self->entry), FALSE);
  gtk_widget_set_can_focus (self->entry, TRUE);
  gtk_container_add (GTK_CONTAINER (self), self->entry);
  gtk_widget_show (self->entry);

  g_signal_connect (self->entry, "changed", G_CALLBACK (entry_on_changed), self);
  g_signal_connect (self->entry, "activate", G_CALLBACK (entry_on_activate), self);
  g_signal_connect (self->entry, "focus-in-event", G_CALLBACK (entry_on_focus_in), self);
  g_signal_connect (self->entry, "focus-out-event", G_CALLBACK (entry_on_focus_out), self);

  g_signal_connect (self, "button-press-event",
                    G_CALLBACK (m3_entry_button_press), self);

  gtk_widget_add_events (GTK_WIDGET (self),
                         GDK_BUTTON_PRESS_MASK | GDK_ENTER_NOTIFY_MASK |
                         GDK_LEAVE_NOTIFY_MASK);

  g_signal_connect (m3_theme_get_default (), "changed",
                    G_CALLBACK (entry_theme_changed), self);

  g_signal_connect (self, "destroy", G_CALLBACK (m3_entry_on_destroy), NULL);
  g_signal_connect (self, "map", G_CALLBACK (entry_on_map), NULL);

  gtk_widget_set_size_request (GTK_WIDGET (self), 200, FIELD_HEIGHT);
  gtk_widget_set_can_focus (GTK_WIDGET (self), FALSE);

  entry_apply_style (self);
  entry_sync_float (self);
}

static void
m3_entry_finalize (GObject *object)
{
  M3Entry *self = M3_ENTRY (object);

  g_free (self->label);
  g_free (self->supporting_text);
  g_free (self->leading_icon);
  g_free (self->trailing_icon);

  G_OBJECT_CLASS (m3_entry_parent_class)->finalize (object);
}

M3Entry *
m3_entry_new (const gchar *label)
{
  M3Entry *self = g_object_new (M3_TYPE_ENTRY, NULL);

  m3_entry_set_label (self, label);
  return self;
}

void
m3_entry_set_label (M3Entry *self, const gchar *label)
{
  g_return_if_fail (M3_IS_ENTRY (self));

  g_free (self->label);
  self->label = g_strdup (label);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

const gchar *
m3_entry_get_label (M3Entry *self)
{
  g_return_val_if_fail (M3_IS_ENTRY (self), NULL);
  return self->label;
}

void
m3_entry_set_text (M3Entry *self, const gchar *text)
{
  g_return_if_fail (M3_IS_ENTRY (self));

  gtk_entry_set_text (GTK_ENTRY (self->entry), text ? text : "");
  entry_sync_float (self);
}

const gchar *
m3_entry_get_text (M3Entry *self)
{
  g_return_val_if_fail (M3_IS_ENTRY (self), NULL);
  return gtk_entry_get_text (GTK_ENTRY (self->entry));
}

void
m3_entry_set_variant (M3Entry *self, M3EntryVariant variant)
{
  g_return_if_fail (M3_IS_ENTRY (self));

  self->variant = variant;
  entry_apply_style (self);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

M3EntryVariant
m3_entry_get_variant (M3Entry *self)
{
  g_return_val_if_fail (M3_IS_ENTRY (self), M3_ENTRY_FILLED);
  return self->variant;
}

void
m3_entry_set_supporting_text (M3Entry *self, const gchar *text)
{
  g_return_if_fail (M3_IS_ENTRY (self));

  g_free (self->supporting_text);
  self->supporting_text = g_strdup (text);
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

void
m3_entry_set_error (M3Entry *self, gboolean error)
{
  g_return_if_fail (M3_IS_ENTRY (self));

  self->error = error;
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

gboolean
m3_entry_get_error (M3Entry *self)
{
  g_return_val_if_fail (M3_IS_ENTRY (self), FALSE);
  return self->error;
}

void
m3_entry_set_leading_icon (M3Entry *self, const gchar *icon_name)
{
  g_return_if_fail (M3_IS_ENTRY (self));

  g_free (self->leading_icon);
  self->leading_icon = g_strdup (icon_name);
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

void
m3_entry_set_trailing_icon (M3Entry *self, const gchar *icon_name)
{
  g_return_if_fail (M3_IS_ENTRY (self));

  g_free (self->trailing_icon);
  self->trailing_icon = g_strdup (icon_name);
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

void
m3_entry_set_password (M3Entry *self, gboolean password)
{
  g_return_if_fail (M3_IS_ENTRY (self));

  self->password = password;
  gtk_entry_set_visibility (GTK_ENTRY (self->entry), !password);
  gtk_widget_queue_resize (GTK_WIDGET (self));
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

void
m3_entry_set_max_length (M3Entry *self, gint max_length)
{
  g_return_if_fail (M3_IS_ENTRY (self));

  gtk_entry_set_max_length (GTK_ENTRY (self->entry), max_length);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

void
m3_entry_set_show_counter (M3Entry *self, gboolean show)
{
  g_return_if_fail (M3_IS_ENTRY (self));

  self->show_counter = show;
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

GtkWidget *
m3_entry_get_entry (M3Entry *self)
{
  g_return_val_if_fail (M3_IS_ENTRY (self), NULL);
  return self->entry;
}

/* Outlined fields need 8px of headroom so the floated label can sit on the
 * border without being clipped by the widget allocation. */
static gint
entry_field_top (M3Entry *self)
{
  return self->variant == M3_ENTRY_OUTLINED ? 8 : 0;
}

static gint
entry_left_padding (M3Entry *self)
{
  return (self->leading_icon && *self->leading_icon) ? 48 : 16;
}

static gint
entry_right_padding (M3Entry *self)
{
  if ((self->trailing_icon && *self->trailing_icon) || self->password)
    return 48;
  return 16;
}

static void
m3_entry_size_request (GtkWidget *widget, GtkRequisition *requisition)
{
  M3Entry *self = M3_ENTRY (widget);

  requisition->width = 200;
  requisition->height = entry_field_top (self) + FIELD_HEIGHT +
                        (self->supporting_text || self->show_counter
                           ? SUPPORT_HEIGHT : 0);
}

static void
m3_entry_size_allocate (GtkWidget *widget, GtkAllocation *allocation)
{
  M3Entry *self = M3_ENTRY (widget);
  GtkAllocation child;
  gint left = entry_left_padding (self);
  gint right = entry_right_padding (self);

  widget->allocation = *allocation;

  if (!self->entry)
    return;

  child.x = allocation->x + left;
  if (self->variant == M3_ENTRY_FILLED) {
    child.y = allocation->y + 24;
    child.height = FIELD_HEIGHT - 24;
  } else {
    child.y = allocation->y + entry_field_top (self) + 12;
    child.height = FIELD_HEIGHT - 24;
  }

  child.width = MAX (allocation->width - left - right, 10);

  if (self->entry->requisition.width != child.width ||
      self->entry->requisition.height != child.height)
    gtk_widget_set_size_request (self->entry, child.width, child.height);

  gtk_widget_size_allocate (self->entry, &child);
}

/* Draws the floating label at interpolation p (0 = resting, 1 = floated). */
static void
entry_draw_label (M3Entry *self, cairo_t *cr, gint w, gint h, gdouble p,
                  gint top)
{
  PangoFontDescription *desc;
  M3Color color;
  gdouble size = 16.0 + (12.0 - 16.0) * p;
  gdouble box_y, box_h;
  gint x = entry_left_padding (self);
  gint avail;

  if (!self->label || !*self->label)
    return;

  desc = pango_font_description_copy (m3f (M3_TYPE_BODY_LARGE));
  pango_font_description_set_absolute_size (desc, size * PANGO_SCALE);

  if (self->error)
    color = m3c (M3_COLOR_ERROR);
  else if (gtk_widget_has_focus (self->entry))
    color = m3c (M3_COLOR_PRIMARY);
  else
    color = m3c (M3_COLOR_ON_SURFACE_VARIANT);

  if (p < 0.5) {
    box_y = top + (FIELD_HEIGHT - 24) / 2.0;
    box_h = 24;
  } else {
    box_y = top + 6;
    box_h = 16;
  }

  avail = w - x - 16;

  if (self->variant == M3_ENTRY_OUTLINED && p > 0.5) {
    /* punch a hole in the outline behind the floated label */
    gdouble tw = m3_canvas_text_width (self->label, desc);
    M3Color bg = m3c (M3_COLOR_SURFACE);

    cairo_set_source_rgba (cr, bg.r, bg.g, bg.b, 1.0);
    cairo_rectangle (cr, x - 4, top - 1, tw + 8, 2);
    cairo_fill (cr);

    box_y = top - 8;
    box_h = 16;
  }

  m3_canvas_text (cr, self->label, desc, color, x, box_y, avail, box_h, PANGO_ALIGN_LEFT);

  pango_font_description_free (desc);
}

static gboolean
m3_entry_expose (GtkWidget *widget, GdkEventExpose *event)
{
  M3Entry *self = M3_ENTRY (widget);
  cairo_t *cr;
  gint w = widget->allocation.width;
  gboolean enabled = m3_widget_enabled (widget);
  gboolean focused = gtk_widget_has_focus (self->entry);
  gint top = entry_field_top (self);
  gdouble p;

  /* keep the label in sync when text was set programmatically */
  {
    gboolean want = entry_has_text (self) || focused;
    gdouble target = want ? 1.0 : 0.0;

    if (!m3_anim_is_running (&self->float_anim, g_get_monotonic_time () / 1000) &&
        fabs (self->float_anim.value - target) > 0.001) {
      self->float_anim.value = self->float_anim.from = self->float_anim.to = target;
    }
  }

  self->float_progress = self->float_anim.value;
  p = self->float_progress;
  M3Color accent, on_surface_variant;
  M3Color bg;

  cr = m3_widget_cairo (widget, event);

  accent = self->error ? m3c (M3_COLOR_ERROR)
                       : (focused ? m3c (M3_COLOR_PRIMARY)
                                  : m3c (M3_COLOR_ON_SURFACE_VARIANT));
  on_surface_variant = m3c (M3_COLOR_ON_SURFACE_VARIANT);
  bg = self->variant == M3_ENTRY_FILLED
         ? m3c (M3_COLOR_SURFACE_CONTAINER_HIGHEST)
         : m3c (M3_COLOR_SURFACE);

  if (self->variant == M3_ENTRY_FILLED) {
    gdouble line = focused ? 2.0 : 1.0;

    m3_canvas_fill_rounded_varying (cr, bg, 0, top, w, FIELD_HEIGHT, 4, 4, 0, 0);

    /* active / resting indicator line */
    if (focused || self->error) {
      m3_canvas_fill_rounded (cr, accent, 0, top + FIELD_HEIGHT - line, w, line, 0);
    } else {
      cairo_set_source_rgba (cr, on_surface_variant.r, on_surface_variant.g,
                             on_surface_variant.b, 0.7);
      cairo_rectangle (cr, 0, top + FIELD_HEIGHT - 1, w, 1);
      cairo_fill (cr);
    }
  } else {
    gdouble line = focused || self->error ? 2.0 : 1.0;

    m3_canvas_fill_rounded (cr, bg, 0, top, w, FIELD_HEIGHT, 4);
    m3_canvas_stroke_rounded (cr, accent, line, line / 2.0, top + line / 2.0,
                              w - line, FIELD_HEIGHT - line, 4);
  }

  /* leading icon */
  if (self->leading_icon && *self->leading_icon) {
    M3Color icon_color = enabled ? (focused ? m3c (M3_COLOR_PRIMARY)
                                            : on_surface_variant)
                                 : m3c_a (M3_COLOR_ON_SURFACE, 0.38);
    m3_canvas_icon (cr, self->leading_icon, 24, icon_color,
                    12, top + (FIELD_HEIGHT - 24) / 2.0);
  }

  /* trailing icon (password visibility toggle or plain icon) */
  if (self->password) {
    gboolean visible = gtk_entry_get_visibility (GTK_ENTRY (self->entry));
    const gchar *icon = visible ? "visibility" : "visibility_off";

    m3_canvas_icon (cr, icon, 24,
                    enabled ? on_surface_variant : m3c_a (M3_COLOR_ON_SURFACE, 0.38),
                    w - 44, top + (FIELD_HEIGHT - 24) / 2.0);
  } else if (self->trailing_icon && *self->trailing_icon) {
    m3_canvas_icon (cr, self->trailing_icon, 24,
                    enabled ? on_surface_variant : m3c_a (M3_COLOR_ON_SURFACE, 0.38),
                    w - 44, top + (FIELD_HEIGHT - 24) / 2.0);
  }

  entry_draw_label (self, cr, w, FIELD_HEIGHT, p, top);

  /* supporting text / counter */
  if (self->supporting_text || self->show_counter) {
    gdouble ty = top + FIELD_HEIGHT + 2;
    gint counter_w = 0;

    if (self->show_counter) {
      gint max_len = gtk_entry_get_max_length (GTK_ENTRY (self->entry));
      if (max_len > 0) {
        gchar *counter = g_strdup_printf ("%d/%d",
                                          gtk_entry_get_text_length (GTK_ENTRY (self->entry)),
                                          max_len);
        counter_w = 56;
        m3_canvas_text (cr, counter, m3f (M3_TYPE_BODY_SMALL),
                        on_surface_variant, w - counter_w - 4, ty,
                        counter_w, SUPPORT_HEIGHT, PANGO_ALIGN_RIGHT);
        g_free (counter);
      }
    }

    if (self->supporting_text && *self->supporting_text) {
      m3_canvas_text (cr, self->supporting_text, m3f (M3_TYPE_BODY_SMALL),
                      self->error ? m3c (M3_COLOR_ERROR) : on_surface_variant,
                      16, ty, w - 16 - 8 - counter_w, SUPPORT_HEIGHT, PANGO_ALIGN_LEFT);
    }
  }

  cairo_destroy (cr);
  return FALSE;
}

static gboolean
m3_entry_button_press (GtkWidget *widget, GdkEventButton *event, gpointer data)
{
  M3Entry *self = M3_ENTRY (data);
  gint w = widget->allocation.width;

  if (event->button != 1)
    return FALSE;

  /* trailing icon area: toggle password visibility, otherwise focus text */
  if (self->password && event->x > w - 48) {
    gboolean visible = gtk_entry_get_visibility (GTK_ENTRY (self->entry));
    gtk_entry_set_visibility (GTK_ENTRY (self->entry), !visible);
    gtk_widget_queue_draw (widget);
    return TRUE;
  }

  gtk_widget_grab_focus (self->entry);
  return TRUE;
}
