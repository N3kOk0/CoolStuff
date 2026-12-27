/* m3-button.c - M3Button, M3IconButton and M3Fab */

#include "m3/m3-buttons.h"
#include "m3/m3-theme.h"
#include "m3/m3-canvas.h"
#include "m3/m3-interaction.h"

#include "m3-private.h"

#include <math.h>

/* ====================================================================== */
/* M3Button                                                               */
/* ====================================================================== */

enum {
  BTN_SIGNAL_CLICKED,
  BTN_SIGNAL_TOGGLED,
  BTN_SIGNAL_LAST
};

static guint btn_signals[BTN_SIGNAL_LAST] = { 0 };

static void m3_button_class_init (M3ButtonClass *klass);
static void m3_button_init       (M3Button *self);
static void m3_button_finalize   (GObject *object);
static void m3_button_size_request (GtkWidget *widget, GtkRequisition *requisition);
static gboolean m3_button_expose (GtkWidget *widget, GdkEventExpose *event);

G_DEFINE_TYPE (M3Button, m3_button, GTK_TYPE_WIDGET)

static gint
button_height (M3Button *self)
{
  return self->compact ? 32 : 40;
}

static gint
button_padding (M3Button *self)
{
  return self->compact ? 16 : 24;
}

static gint
button_icon_size (M3Button *self)
{
  return self->compact ? 16 : 18;
}

static PangoFontDescription *
button_font (M3Button *self)
{
  return m3f (self->compact ? M3_TYPE_LABEL_MEDIUM : M3_TYPE_LABEL_LARGE);
}

static void
button_colors (M3Button *self, gboolean enabled,
               M3Color *bg, M3Color *fg, M3Color *state)
{
  M3Color on_surface = m3c (M3_COLOR_ON_SURFACE);
  gboolean selected = self->toggle_mode && self->active;

  *bg = m3c_a (M3_COLOR_PRIMARY, 0.0);
  *fg = m3c_a (M3_COLOR_ON_SURFACE, 0.0);
  *state = m3c (M3_COLOR_PRIMARY);

  switch (self->variant) {
    case M3_BUTTON_FILLED:
      *bg = enabled ? m3c (M3_COLOR_PRIMARY) : m3c_a (M3_COLOR_ON_SURFACE, 0.12);
      *fg = enabled ? m3c (M3_COLOR_ON_PRIMARY) : m3c_a (M3_COLOR_ON_SURFACE, 0.38);
      *state = enabled ? m3c (M3_COLOR_ON_PRIMARY) : m3c_a (M3_COLOR_ON_SURFACE, 0.0);
      break;

    case M3_BUTTON_TONAL:
      *bg = enabled ? m3c (M3_COLOR_SECONDARY_CONTAINER) : m3c_a (M3_COLOR_ON_SURFACE, 0.12);
      *fg = enabled ? m3c (M3_COLOR_ON_SECONDARY_CONTAINER) : m3c_a (M3_COLOR_ON_SURFACE, 0.38);
      *state = enabled ? m3c (M3_COLOR_ON_SECONDARY_CONTAINER) : m3c_a (M3_COLOR_ON_SURFACE, 0.0);
      break;

    case M3_BUTTON_ELEVATED:
      *bg = enabled ? m3c (M3_COLOR_SURFACE_CONTAINER_LOW) : m3c_a (M3_COLOR_ON_SURFACE, 0.12);
      *fg = enabled ? m3c (M3_COLOR_PRIMARY) : m3c_a (M3_COLOR_ON_SURFACE, 0.38);
      *state = m3c (M3_COLOR_PRIMARY);
      break;

    case M3_BUTTON_OUTLINED:
      *bg = selected ? (enabled ? m3c (M3_COLOR_SECONDARY_CONTAINER)
                                : m3c_a (M3_COLOR_ON_SURFACE, 0.12))
                     : m3c_a (M3_COLOR_PRIMARY, 0.0);
      *fg = enabled ? (selected ? m3c (M3_COLOR_ON_SECONDARY_CONTAINER)
                                : m3c (M3_COLOR_PRIMARY))
                    : m3c_a (M3_COLOR_ON_SURFACE, 0.38);
      *state = m3c (M3_COLOR_PRIMARY);
      break;

    case M3_BUTTON_TEXT:
    default:
      *bg = selected ? (enabled ? m3c (M3_COLOR_SECONDARY_CONTAINER)
                                : m3c_a (M3_COLOR_ON_SURFACE, 0.12))
                     : m3c_a (M3_COLOR_PRIMARY, 0.0);
      *fg = enabled ? (selected ? m3c (M3_COLOR_ON_SECONDARY_CONTAINER)
                                : m3c (M3_COLOR_PRIMARY))
                    : m3c_a (M3_COLOR_ON_SURFACE, 0.38);
      *state = m3c (M3_COLOR_PRIMARY);
      break;
  }

  if (!enabled)
    *state = m3c_a (M3_COLOR_ON_SURFACE, 0.0);

  (void) on_surface;
}

static void
button_activate (gpointer data)
{
  M3Button *self = M3_BUTTON (data);

  if (!m3_widget_enabled (GTK_WIDGET (self)))
    return;

  if (self->toggle_mode) {
    self->active = !self->active;
    g_signal_emit (self, btn_signals[BTN_SIGNAL_TOGGLED], 0);
    gtk_widget_queue_draw (GTK_WIDGET (self));
  }

  g_signal_emit (self, btn_signals[BTN_SIGNAL_CLICKED], 0);
}

static void
m3_button_on_destroy (GtkObject *object, gpointer data)
{
  M3Button *self = M3_BUTTON (object);

  m3_theme_unfollow (GTK_WIDGET (self));
  m3_interaction_destroy (self->inter);
  g_free (self->inter);
  self->inter = NULL;
}

static void
m3_button_class_init (M3ButtonClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->finalize = m3_button_finalize;

  widget_class->size_request = m3_button_size_request;
  widget_class->expose_event = m3_button_expose;

  btn_signals[BTN_SIGNAL_CLICKED] =
    g_signal_new ("clicked",
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_FIRST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (M3ButtonClass, clicked),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__VOID,
                  G_TYPE_NONE, 0);

  btn_signals[BTN_SIGNAL_TOGGLED] =
    g_signal_new ("toggled",
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (M3ButtonClass, toggled),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__VOID,
                  G_TYPE_NONE, 0);
}

static void
m3_button_init (M3Button *self)
{
  self->label = NULL;
  self->icon_name = NULL;
  self->variant = M3_BUTTON_FILLED;
  self->compact = FALSE;
  self->toggle_mode = FALSE;
  self->active = FALSE;
  self->layout = NULL;
  self->layout_width = 0;

  m3_widget_init_visual (GTK_WIDGET (self));

  self->inter = g_new0 (M3Interaction, 1);
  m3_interaction_init (self->inter, GTK_WIDGET (self));
  m3_interaction_add_events (self->inter);
  m3_interaction_bind_click (self->inter, button_activate, self);

  m3_theme_follow (GTK_WIDGET (self));

  g_signal_connect (self, "destroy",
                    G_CALLBACK (m3_button_on_destroy), NULL);

  gtk_widget_set_size_request (GTK_WIDGET (self), -1, button_height (self));
}

static void
m3_button_finalize (GObject *object)
{
  M3Button *self = M3_BUTTON (object);

  g_free (self->label);
  g_free (self->icon_name);

  G_OBJECT_CLASS (m3_button_parent_class)->finalize (object);
}

M3Button *
m3_button_new (const gchar *label)
{
  M3Button *self = g_object_new (M3_TYPE_BUTTON, NULL);
  m3_button_set_label (self, label);
  return self;
}

M3Button *
m3_button_new_with_icon (const gchar *icon_name, const gchar *label)
{
  M3Button *self = m3_button_new (label);
  m3_button_set_icon (self, icon_name);
  return self;
}

void
m3_button_set_label (M3Button *self, const gchar *label)
{
  g_return_if_fail (M3_IS_BUTTON (self));

  g_free (self->label);
  self->label = g_strdup (label);

  gtk_widget_queue_resize (GTK_WIDGET (self));
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

const gchar *
m3_button_get_label (M3Button *self)
{
  g_return_val_if_fail (M3_IS_BUTTON (self), NULL);
  return self->label;
}

void
m3_button_set_icon (M3Button *self, const gchar *icon_name)
{
  g_return_if_fail (M3_IS_BUTTON (self));

  g_free (self->icon_name);
  self->icon_name = g_strdup (icon_name);

  gtk_widget_queue_resize (GTK_WIDGET (self));
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

void
m3_button_set_variant (M3Button *self, M3ButtonVariant variant)
{
  g_return_if_fail (M3_IS_BUTTON (self));

  if (self->variant == variant)
    return;

  self->variant = variant;
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

M3ButtonVariant
m3_button_get_variant (M3Button *self)
{
  g_return_val_if_fail (M3_IS_BUTTON (self), M3_BUTTON_FILLED);
  return self->variant;
}

void
m3_button_set_compact (M3Button *self, gboolean compact)
{
  g_return_if_fail (M3_IS_BUTTON (self));

  self->compact = compact;
  gtk_widget_set_size_request (GTK_WIDGET (self), -1, button_height (self));
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

void
m3_button_set_toggle_mode (M3Button *self, gboolean toggle_mode)
{
  g_return_if_fail (M3_IS_BUTTON (self));
  self->toggle_mode = toggle_mode;
}

void
m3_button_set_active (M3Button *self, gboolean active)
{
  g_return_if_fail (M3_IS_BUTTON (self));

  if (self->active == active)
    return;

  self->active = active;

  if (self->toggle_mode)
    g_signal_emit (self, btn_signals[BTN_SIGNAL_TOGGLED], 0);

  gtk_widget_queue_draw (GTK_WIDGET (self));
}

gboolean
m3_button_get_active (M3Button *self)
{
  g_return_val_if_fail (M3_IS_BUTTON (self), FALSE);
  return self->active;
}

static void
m3_button_size_request (GtkWidget *widget, GtkRequisition *requisition)
{
  M3Button *self = M3_BUTTON (widget);
  gint h = button_height (self);
  gint pad = button_padding (self);
  gint text_w = 0;
  gboolean has_icon = self->icon_name && *self->icon_name;
  gboolean has_label = self->label && *self->label;

  if (has_label)
    text_w = (gint) ceil (m3_canvas_text_width (self->label, button_font (self)));

  if (!has_label && !has_icon) {
    requisition->width = pad * 2;
    requisition->height = h;
    return;
  }

  if (!has_label) {
    requisition->width = h;
    requisition->height = h;
    return;
  }

  requisition->width = pad * 2 + text_w +
                       (has_icon ? button_icon_size (self) + 8 : 0) +
                       (self->toggle_mode && self->active
                          ? button_icon_size (self) + 8 : 0);
  requisition->height = h;
}

static gboolean
m3_button_expose (GtkWidget *widget, GdkEventExpose *event)
{
  M3Button *self = M3_BUTTON (widget);
  cairo_t *cr;
  gint w = widget->allocation.width;
  gint h = widget->allocation.height;
  gboolean enabled = m3_widget_enabled (widget);
  gdouble radius = h / 2.0;
  M3Color bg, fg, state;
  gint icon_size = button_icon_size (self);
  gboolean has_icon = self->icon_name && *self->icon_name;
  gboolean has_label = self->label && *self->label;
  gint gap = (has_icon && has_label) ? 8 : 0;
  gint check_w = (self->toggle_mode && self->active) ? icon_size + 8 : 0;
  gdouble text_w = has_label ? m3_canvas_text_width (self->label, button_font (self)) : 0;
  gint content_w;
  gint x;

  cr = m3_widget_cairo (widget, event);
  button_colors (self, enabled, &bg, &fg, &state);

  if (self->variant == M3_BUTTON_ELEVATED && enabled) {
    gint level = self->inter->hover.value > 0.5f ? 2 : 1;
    m3_canvas_shadow (cr, 0, 0, w, h, radius, level, m3c (M3_COLOR_SHADOW));
  }

  if (bg.a > 0.01)
    m3_canvas_fill_rounded (cr, bg, 0, 0, w, h, radius);

  if (self->variant == M3_BUTTON_OUTLINED) {
    M3Color border = enabled ? m3c (M3_COLOR_OUTLINE)
                             : m3c_a (M3_COLOR_ON_SURFACE, 0.12);
    m3_canvas_stroke_rounded (cr, border, 1.0, 0.5, 0.5, w - 1, h - 1, radius);
  }

  m3_interaction_draw_state (self->inter, cr, 0, 0, w, h, radius, state);
  m3_interaction_draw_ripple (self->inter, cr, 0, 0, w, h, radius, state);

  content_w = (gint) ceil (text_w) + (has_icon ? icon_size + gap : 0) + check_w;
  x = (gint) ((w - content_w) / 2.0);

  if (check_w > 0) {
    m3_canvas_icon (cr, "object-select", icon_size, fg, x, (h - icon_size) / 2.0);
    x += check_w;
  }

  if (has_icon) {
    m3_canvas_icon (cr, self->icon_name, icon_size, fg, x, (h - icon_size) / 2.0);
    x += icon_size + gap;
  }

  if (has_label) {
    gint avail = w - x - button_padding (self);
    if (avail < 8)
      avail = w - x - 4;
    m3_canvas_text (cr, self->label, button_font (self), fg,
                    x, 0, MAX (avail, 4), h, PANGO_ALIGN_LEFT);
  }

  if (self->inter->focused && enabled)
    m3_draw_focus_ring (cr, 1, 1, w - 2, h - 2, radius - 1);

  cairo_destroy (cr);
  return FALSE;
}

/* ====================================================================== */
/* M3IconButton                                                           */
/* ====================================================================== */

enum {
  ICON_BTN_SIGNAL_CLICKED,
  ICON_BTN_SIGNAL_TOGGLED,
  ICON_BTN_SIGNAL_LAST
};

static guint icon_btn_signals[ICON_BTN_SIGNAL_LAST] = { 0 };

static void m3_icon_button_class_init (M3IconButtonClass *klass);
static void m3_icon_button_init (M3IconButton *self);
static void m3_icon_button_finalize (GObject *object);
static void m3_icon_button_size_request (GtkWidget *widget, GtkRequisition *requisition);
static gboolean m3_icon_button_expose (GtkWidget *widget, GdkEventExpose *event);

G_DEFINE_TYPE (M3IconButton, m3_icon_button, GTK_TYPE_WIDGET)

static void
icon_button_activate (gpointer data)
{
  M3IconButton *self = M3_ICON_BUTTON (data);

  if (!m3_widget_enabled (GTK_WIDGET (self)))
    return;

  if (self->toggle_mode) {
    self->active = !self->active;
    g_signal_emit (self, icon_btn_signals[ICON_BTN_SIGNAL_TOGGLED], 0);
    gtk_widget_queue_draw (GTK_WIDGET (self));
  }

  g_signal_emit (self, icon_btn_signals[ICON_BTN_SIGNAL_CLICKED], 0);
}

static void
m3_icon_button_on_destroy (GtkObject *object, gpointer data)
{
  M3IconButton *self = M3_ICON_BUTTON (object);

  m3_theme_unfollow (GTK_WIDGET (self));
  m3_interaction_destroy (self->inter);
  g_free (self->inter);
  self->inter = NULL;
}

static void
m3_icon_button_class_init (M3IconButtonClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->finalize = m3_icon_button_finalize;

  widget_class->size_request = m3_icon_button_size_request;
  widget_class->expose_event = m3_icon_button_expose;

  icon_btn_signals[ICON_BTN_SIGNAL_CLICKED] =
    g_signal_new ("clicked",
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_FIRST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (M3IconButtonClass, clicked),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__VOID,
                  G_TYPE_NONE, 0);

  icon_btn_signals[ICON_BTN_SIGNAL_TOGGLED] =
    g_signal_new ("toggled",
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (M3IconButtonClass, toggled),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__VOID,
                  G_TYPE_NONE, 0);
}

static void
m3_icon_button_init (M3IconButton *self)
{
  self->icon_name = NULL;
  self->variant = M3_ICON_BUTTON_STANDARD;
  self->toggle_mode = FALSE;
  self->active = FALSE;
  self->size = 40;

  m3_widget_init_visual (GTK_WIDGET (self));

  self->inter = g_new0 (M3Interaction, 1);
  m3_interaction_init (self->inter, GTK_WIDGET (self));
  m3_interaction_add_events (self->inter);
  m3_interaction_bind_click (self->inter, icon_button_activate, self);

  m3_theme_follow (GTK_WIDGET (self));

  g_signal_connect (self, "destroy",
                    G_CALLBACK (m3_icon_button_on_destroy), NULL);

  gtk_widget_set_size_request (GTK_WIDGET (self), 40, 40);
}

static void
m3_icon_button_finalize (GObject *object)
{
  M3IconButton *self = M3_ICON_BUTTON (object);

  g_free (self->icon_name);

  G_OBJECT_CLASS (m3_icon_button_parent_class)->finalize (object);
}

M3IconButton *
m3_icon_button_new (const gchar *icon_name)
{
  M3IconButton *self = g_object_new (M3_TYPE_ICON_BUTTON, NULL);
  m3_icon_button_set_icon (self, icon_name);
  return self;
}

void
m3_icon_button_set_icon (M3IconButton *self, const gchar *icon_name)
{
  g_return_if_fail (M3_IS_ICON_BUTTON (self));

  g_free (self->icon_name);
  self->icon_name = g_strdup (icon_name);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

void
m3_icon_button_set_variant (M3IconButton *self, M3IconButtonVariant variant)
{
  g_return_if_fail (M3_IS_ICON_BUTTON (self));

  self->variant = variant;
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

void
m3_icon_button_set_toggle_mode (M3IconButton *self, gboolean toggle_mode)
{
  g_return_if_fail (M3_IS_ICON_BUTTON (self));
  self->toggle_mode = toggle_mode;
}

void
m3_icon_button_set_active (M3IconButton *self, gboolean active)
{
  g_return_if_fail (M3_IS_ICON_BUTTON (self));

  if (self->active == active)
    return;

  self->active = active;

  if (self->toggle_mode)
    g_signal_emit (self, icon_btn_signals[ICON_BTN_SIGNAL_TOGGLED], 0);

  gtk_widget_queue_draw (GTK_WIDGET (self));
}

gboolean
m3_icon_button_get_active (M3IconButton *self)
{
  g_return_val_if_fail (M3_IS_ICON_BUTTON (self), FALSE);
  return self->active;
}

void
m3_icon_button_set_size (M3IconButton *self, gint size)
{
  g_return_if_fail (M3_IS_ICON_BUTTON (self));

  self->size = CLAMP (size, 24, 96);
  gtk_widget_set_size_request (GTK_WIDGET (self), self->size, self->size);
}

static void
m3_icon_button_size_request (GtkWidget *widget, GtkRequisition *requisition)
{
  M3IconButton *self = M3_ICON_BUTTON (widget);

  requisition->width = self->size;
  requisition->height = self->size;
}

static gboolean
m3_icon_button_expose (GtkWidget *widget, GdkEventExpose *event)
{
  M3IconButton *self = M3_ICON_BUTTON (widget);
  cairo_t *cr;
  gint w = widget->allocation.width;
  gint h = widget->allocation.height;
  gint size = MIN (w, h);
  gboolean enabled = m3_widget_enabled (widget);
  gdouble radius = size / 2.0;
  M3Color bg = m3c_a (M3_COLOR_PRIMARY, 0.0);
  M3Color fg, state;
  gboolean selected = self->toggle_mode && self->active;
  gint icon = MIN (24, (gint) (size * 0.6));

  cr = m3_widget_cairo (widget, event);

  switch (self->variant) {
    case M3_ICON_BUTTON_FILLED:
      bg = enabled ? m3c (M3_COLOR_PRIMARY) : m3c_a (M3_COLOR_ON_SURFACE, 0.12);
      fg = enabled ? m3c (M3_COLOR_ON_PRIMARY) : m3c_a (M3_COLOR_ON_SURFACE, 0.38);
      state = enabled ? m3c (M3_COLOR_ON_PRIMARY) : m3c_a (M3_COLOR_ON_SURFACE, 0.0);
      break;

    case M3_ICON_BUTTON_TONAL:
      bg = enabled ? m3c (M3_COLOR_SECONDARY_CONTAINER) : m3c_a (M3_COLOR_ON_SURFACE, 0.12);
      fg = enabled ? m3c (M3_COLOR_ON_SECONDARY_CONTAINER) : m3c_a (M3_COLOR_ON_SURFACE, 0.38);
      state = enabled ? m3c (M3_COLOR_ON_SECONDARY_CONTAINER) : m3c_a (M3_COLOR_ON_SURFACE, 0.0);
      break;

    case M3_ICON_BUTTON_OUTLINED:
      fg = enabled ? m3c (M3_COLOR_ON_SURFACE_VARIANT) : m3c_a (M3_COLOR_ON_SURFACE, 0.38);
      state = m3c (M3_COLOR_ON_SURFACE_VARIANT);
      break;

    case M3_ICON_BUTTON_STANDARD:
    default:
      bg = m3c_a (M3_COLOR_PRIMARY, 0.0);
      fg = enabled ? (selected ? m3c (M3_COLOR_PRIMARY)
                               : m3c (M3_COLOR_ON_SURFACE_VARIANT))
                   : m3c_a (M3_COLOR_ON_SURFACE, 0.38);
      state = selected ? m3c (M3_COLOR_PRIMARY) : m3c (M3_COLOR_ON_SURFACE_VARIANT);
      break;
  }

  if (bg.a > 0.01)
    m3_canvas_fill_rounded (cr, bg, 0, 0, size, size, radius);

  if (self->variant == M3_ICON_BUTTON_OUTLINED)
    m3_canvas_stroke_rounded (cr, enabled ? m3c (M3_COLOR_OUTLINE)
                                          : m3c_a (M3_COLOR_ON_SURFACE, 0.12),
                              1.0, 0.5, 0.5, size - 1, size - 1, radius);

  m3_interaction_draw_state (self->inter, cr, 0, 0, size, size, radius, state);
  m3_interaction_draw_ripple (self->inter, cr, 0, 0, size, size, radius, state);

  if (selected && self->variant == M3_ICON_BUTTON_STANDARD)
    m3_canvas_fill_rounded (cr, m3c (M3_COLOR_SECONDARY_CONTAINER),
                            0, 0, size, size, radius);

  if (selected && self->variant == M3_ICON_BUTTON_STANDARD)
    fg = m3c (M3_COLOR_ON_SECONDARY_CONTAINER);

  if (self->icon_name)
    m3_canvas_icon (cr, self->icon_name, icon, fg,
                    (w - icon) / 2.0, (h - icon) / 2.0);

  if (self->inter->focused && enabled)
    m3_draw_focus_ring (cr, 1, 1, size - 2, size - 2, radius - 1);

  cairo_destroy (cr);
  return FALSE;
}

/* ====================================================================== */
/* M3Fab                                                                  */
/* ====================================================================== */

enum {
  FAB_SIGNAL_CLICKED,
  FAB_SIGNAL_LAST
};

static guint fab_signals[FAB_SIGNAL_LAST] = { 0 };

static void m3_fab_class_init (M3FabClass *klass);
static void m3_fab_init (M3Fab *self);
static void m3_fab_finalize (GObject *object);
static void m3_fab_size_request (GtkWidget *widget, GtkRequisition *requisition);
static gboolean m3_fab_expose (GtkWidget *widget, GdkEventExpose *event);

G_DEFINE_TYPE (M3Fab, m3_fab, GTK_TYPE_WIDGET)

static gint
fab_size (M3Fab *self)
{
  switch (self->size) {
    case M3_FAB_SMALL:    return 40;
    case M3_FAB_LARGE:    return 96;
    case M3_FAB_EXTENDED: return 56;
    case M3_FAB_REGULAR:
    default:              return 56;
  }
}

static gint
fab_icon_size (M3Fab *self)
{
  switch (self->size) {
    case M3_FAB_SMALL:    return 24;
    case M3_FAB_LARGE:    return 36;
    default:              return 24;
  }
}

static gdouble
fab_radius (M3Fab *self)
{
  switch (self->size) {
    case M3_FAB_SMALL:    return 12;
    case M3_FAB_LARGE:    return 28;
    default:              return 16;
  }
}

static void
fab_colors (M3Fab *self, gboolean enabled, M3Color *bg, M3Color *fg, M3Color *state)
{
  if (!enabled) {
    *bg = m3c_a (M3_COLOR_ON_SURFACE, 0.12);
    *fg = m3c_a (M3_COLOR_ON_SURFACE, 0.38);
    *state = m3c_a (M3_COLOR_ON_SURFACE, 0.0);
    return;
  }

  switch (self->variant) {
    case M3_FAB_SECONDARY:
      *bg = m3c (M3_COLOR_SECONDARY_CONTAINER);
      *fg = m3c (M3_COLOR_ON_SECONDARY_CONTAINER);
      break;
    case M3_FAB_TERTIARY:
      *bg = m3c (M3_COLOR_TERTIARY_CONTAINER);
      *fg = m3c (M3_COLOR_ON_TERTIARY_CONTAINER);
      break;
    case M3_FAB_SURFACE:
      *bg = m3c (M3_COLOR_SURFACE_CONTAINER_HIGH);
      *fg = m3c (M3_COLOR_PRIMARY);
      break;
    case M3_FAB_PRIMARY:
    default:
      *bg = m3c (M3_COLOR_PRIMARY_CONTAINER);
      *fg = m3c (M3_COLOR_ON_PRIMARY_CONTAINER);
      break;
  }
  *state = *fg;
}

static void
fab_activate (gpointer data)
{
  M3Fab *self = M3_FAB (data);

  if (!m3_widget_enabled (GTK_WIDGET (self)))
    return;

  g_signal_emit (self, fab_signals[FAB_SIGNAL_CLICKED], 0);
}

static void
m3_fab_on_destroy (GtkObject *object, gpointer data)
{
  M3Fab *self = M3_FAB (object);

  m3_theme_unfollow (GTK_WIDGET (self));
  m3_interaction_destroy (self->inter);
  g_free (self->inter);
  self->inter = NULL;
}

static void
m3_fab_class_init (M3FabClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->finalize = m3_fab_finalize;

  widget_class->size_request = m3_fab_size_request;
  widget_class->expose_event = m3_fab_expose;

  fab_signals[FAB_SIGNAL_CLICKED] =
    g_signal_new ("clicked",
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_FIRST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (M3FabClass, clicked),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__VOID,
                  G_TYPE_NONE, 0);
}

static void
m3_fab_init (M3Fab *self)
{
  self->icon_name = NULL;
  self->label = NULL;
  self->size = M3_FAB_REGULAR;
  self->variant = M3_FAB_PRIMARY;
  self->lowered = FALSE;

  m3_widget_init_visual (GTK_WIDGET (self));

  self->inter = g_new0 (M3Interaction, 1);
  m3_interaction_init (self->inter, GTK_WIDGET (self));
  m3_interaction_add_events (self->inter);
  m3_interaction_bind_click (self->inter, fab_activate, self);

  m3_theme_follow (GTK_WIDGET (self));

  g_signal_connect (self, "destroy", G_CALLBACK (m3_fab_on_destroy), NULL);

  gtk_widget_set_size_request (GTK_WIDGET (self), 56, 56);
}

static void
m3_fab_finalize (GObject *object)
{
  M3Fab *self = M3_FAB (object);

  g_free (self->icon_name);
  g_free (self->label);

  G_OBJECT_CLASS (m3_fab_parent_class)->finalize (object);
}

M3Fab *
m3_fab_new (const gchar *icon_name)
{
  M3Fab *self = g_object_new (M3_TYPE_FAB, NULL);
  m3_fab_set_icon (self, icon_name);
  return self;
}

M3Fab *
m3_fab_new_extended (const gchar *icon_name, const gchar *label)
{
  M3Fab *self = m3_fab_new (icon_name);

  self->size = M3_FAB_EXTENDED;
  m3_fab_set_label (self, label);

  return self;
}

void
m3_fab_set_size (M3Fab *self, M3FabSize size)
{
  g_return_if_fail (M3_IS_FAB (self));

  self->size = size;
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

void
m3_fab_set_variant (M3Fab *self, M3FabVariant variant)
{
  g_return_if_fail (M3_IS_FAB (self));

  self->variant = variant;
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

void
m3_fab_set_label (M3Fab *self, const gchar *label)
{
  g_return_if_fail (M3_IS_FAB (self));

  g_free (self->label);
  self->label = g_strdup (label);
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

void
m3_fab_set_icon (M3Fab *self, const gchar *icon_name)
{
  g_return_if_fail (M3_IS_FAB (self));

  g_free (self->icon_name);
  self->icon_name = g_strdup (icon_name);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

void
m3_fab_set_lowered (M3Fab *self, gboolean lowered)
{
  g_return_if_fail (M3_IS_FAB (self));

  self->lowered = lowered;
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

static void
m3_fab_size_request (GtkWidget *widget, GtkRequisition *requisition)
{
  M3Fab *self = M3_FAB (widget);
  gint size = fab_size (self);

  requisition->height = size;

  if (self->size == M3_FAB_EXTENDED && self->label && *self->label) {
    gdouble text_w = m3_canvas_text_width (self->label, m3f (M3_TYPE_TITLE_MEDIUM));
    requisition->width = (gint) ceil (text_w) + 24 + fab_icon_size (self) + 12 + 20;
  } else {
    requisition->width = size;
  }
}

static gboolean
m3_fab_expose (GtkWidget *widget, GdkEventExpose *event)
{
  M3Fab *self = M3_FAB (widget);
  cairo_t *cr;
  gint w = widget->allocation.width;
  gint h = widget->allocation.height;
  gboolean enabled = m3_widget_enabled (widget);
  gdouble radius = (self->size == M3_FAB_EXTENDED) ? 16 : fab_radius (self);
  M3Color bg, fg, state;
  gint icon = fab_icon_size (self);
  gboolean extended = self->size == M3_FAB_EXTENDED && self->label && *self->label;
  gint level;

  cr = m3_widget_cairo (widget, event);
  fab_colors (self, enabled, &bg, &fg, &state);

  level = self->lowered ? 1 : 3;
  if (self->inter->hover.value > 0.5f && !self->lowered)
    level = 4;

  if (enabled)
    m3_canvas_shadow (cr, 0, 0, w, h, radius, level, m3c (M3_COLOR_SHADOW));

  m3_canvas_fill_rounded (cr, bg, 0, 0, w, h, radius);
  m3_interaction_draw_state (self->inter, cr, 0, 0, w, h, radius, state);
  m3_interaction_draw_ripple (self->inter, cr, 0, 0, w, h, radius, state);

  if (extended) {
    gdouble text_w = m3_canvas_text_width (self->label, m3f (M3_TYPE_TITLE_MEDIUM));
    gint total = (gint) ceil (text_w) + 12 + icon;
    gint x = (gint) ((w - total) / 2.0);

    m3_canvas_icon (cr, self->icon_name, icon, fg, x, (h - icon) / 2.0);
    m3_canvas_text (cr, self->label, m3f (M3_TYPE_TITLE_MEDIUM), fg,
                    x + icon + 12, 0, w - x - icon - 12 - 16, h, PANGO_ALIGN_LEFT);
  } else if (self->icon_name) {
    m3_canvas_icon (cr, self->icon_name, icon, fg,
                    (w - icon) / 2.0, (h - icon) / 2.0);
  }

  if (self->inter->focused && enabled)
    m3_draw_focus_ring (cr, 1, 1, w - 2, h - 2, radius - 1);

  cairo_destroy (cr);
  return FALSE;
}
