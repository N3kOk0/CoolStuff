/* m3-surface.c - card, chip, divider and badge */

#include "m3/m3-surfaces.h"
#include "m3/m3-theme.h"
#include "m3/m3-canvas.h"
#include "m3/m3-interaction.h"

#include "m3-private.h"

#include <math.h>

/* ====================================================================== */
/* M3Card                                                                 */
/* ====================================================================== */

enum {
  CARD_SIGNAL_CLICKED,
  CARD_SIGNAL_LAST
};

static guint card_signals[CARD_SIGNAL_LAST] = { 0 };

static void m3_card_class_init (M3CardClass *klass);
static void m3_card_init (M3Card *self);
static void m3_card_size_request (GtkWidget *widget, GtkRequisition *requisition);
static void m3_card_size_allocate (GtkWidget *widget, GtkAllocation *allocation);
static gboolean m3_card_expose (GtkWidget *widget, GdkEventExpose *event);

G_DEFINE_TYPE (M3Card, m3_card, GTK_TYPE_BIN)

static void
card_activate (gpointer data)
{
  M3Card *self = M3_CARD (data);

  if (m3_widget_enabled (GTK_WIDGET (self)))
    g_signal_emit (self, card_signals[CARD_SIGNAL_CLICKED], 0);
}

static void
m3_card_on_destroy (GtkObject *object, gpointer data)
{
  M3Card *self = M3_CARD (object);

  m3_theme_unfollow (GTK_WIDGET (self));
  if (self->inter) {
    m3_interaction_destroy (self->inter);
    g_free (self->inter);
    self->inter = NULL;
  }
}

static void
m3_card_class_init (M3CardClass *klass)
{
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  widget_class->size_request = m3_card_size_request;
  widget_class->size_allocate = m3_card_size_allocate;
  widget_class->expose_event = m3_card_expose;

  card_signals[CARD_SIGNAL_CLICKED] =
    g_signal_new ("clicked",
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (M3CardClass, clicked),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__VOID,
                  G_TYPE_NONE, 0);
}

static void
m3_card_init (M3Card *self)
{
  self->variant = M3_CARD_ELEVATED;
  self->padding = 16;
  self->clickable = FALSE;

  m3_widget_init_visual (GTK_WIDGET (self));

  self->inter = g_new0 (M3Interaction, 1);
  m3_interaction_init (self->inter, GTK_WIDGET (self));
  m3_interaction_add_events (self->inter);

  m3_theme_follow (GTK_WIDGET (self));

  g_signal_connect (self, "destroy", G_CALLBACK (m3_card_on_destroy), NULL);
}

M3Card *
m3_card_new (void)
{
  return g_object_new (M3_TYPE_CARD, NULL);
}

void
m3_card_set_variant (M3Card *self, M3CardVariant variant)
{
  g_return_if_fail (M3_IS_CARD (self));

  self->variant = variant;
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

void
m3_card_set_padding (M3Card *self, gint padding)
{
  g_return_if_fail (M3_IS_CARD (self));

  self->padding = MAX (padding, 0);
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

void
m3_card_set_clickable (M3Card *self, gboolean clickable)
{
  g_return_if_fail (M3_IS_CARD (self));

  if (self->clickable == clickable)
    return;

  self->clickable = clickable;

  if (clickable) {
    m3_interaction_bind_click (self->inter, card_activate, self);
    gtk_widget_set_can_focus (GTK_WIDGET (self), TRUE);
  }

  gtk_widget_queue_draw (GTK_WIDGET (self));
}

static void
m3_card_size_request (GtkWidget *widget, GtkRequisition *requisition)
{
  M3Card *self = M3_CARD (widget);
  GtkRequisition child_req;

  requisition->width = self->padding * 2;
  requisition->height = self->padding * 2;

  if (self->variant == M3_CARD_ELEVATED) {
    requisition->width += 8;
    requisition->height += 8;
  }

  if (GTK_BIN (self)->child) {
    gtk_widget_size_request (GTK_BIN (self)->child, &child_req);
    requisition->width += child_req.width;
    requisition->height += child_req.height;
  }
}

static void
m3_card_size_allocate (GtkWidget *widget, GtkAllocation *allocation)
{
  M3Card *self = M3_CARD (widget);

  widget->allocation = *allocation;

  if (GTK_BIN (self)->child) {
    GtkAllocation child;
    gint shadow = self->variant == M3_CARD_ELEVATED ? 4 : 0;

    child.x = allocation->x + self->padding;
    child.y = allocation->y + self->padding;
    child.width = MAX (allocation->width - self->padding * 2 - shadow, 1);
    child.height = MAX (allocation->height - self->padding * 2 - shadow, 1);

    gtk_widget_size_allocate (GTK_BIN (self)->child, &child);
  }
}

static gboolean
m3_card_expose (GtkWidget *widget, GdkEventExpose *event)
{
  M3Card *self = M3_CARD (widget);
  cairo_t *cr;
  gint w = widget->allocation.width;
  gint h = widget->allocation.height;
  M3Color bg;
  gdouble radius = 12;

  if (self->variant == M3_CARD_ELEVATED) {
    /* reserve a margin for the shadow */
    w -= 4;
    h -= 4;
  }

  cr = m3_widget_cairo (widget, event);

  switch (self->variant) {
    case M3_CARD_FILLED:
      bg = m3c (M3_COLOR_SURFACE_CONTAINER_HIGHEST);
      break;
    case M3_CARD_OUTLINED:
      bg = m3c (M3_COLOR_SURFACE);
      break;
    case M3_CARD_ELEVATED:
    default:
      bg = m3c (M3_COLOR_SURFACE_CONTAINER_LOW);
      break;
  }

  if (self->variant == M3_CARD_ELEVATED) {
    gint level = self->clickable && self->inter->hover.value > 0.5f ? 2 : 1;
    m3_canvas_shadow (cr, 0, 0, w, h, radius, level, m3c (M3_COLOR_SHADOW));
  }

  m3_canvas_fill_rounded (cr, bg, 0, 0, w, h, radius);

  if (self->variant == M3_CARD_OUTLINED)
    m3_canvas_stroke_rounded (cr, m3c (M3_COLOR_OUTLINE_VARIANT), 1.0,
                              0.5, 0.5, w - 1, h - 1, radius);

  if (self->clickable) {
    M3Color state = m3c (M3_COLOR_ON_SURFACE);
    m3_interaction_draw_state (self->inter, cr, 0, 0, w, h, radius, state);
    m3_interaction_draw_ripple (self->inter, cr, 0, 0, w, h, radius, state);
  }

  cairo_destroy (cr);

  /* let GtkBin paint the child */
  return GTK_WIDGET_CLASS (m3_card_parent_class)->expose_event (widget, event);
}

/* ====================================================================== */
/* M3Chip                                                                 */
/* ====================================================================== */

enum {
  CHIP_SIGNAL_CLICKED,
  CHIP_SIGNAL_REMOVED,
  CHIP_SIGNAL_TOGGLED,
  CHIP_SIGNAL_LAST
};

static guint chip_signals[CHIP_SIGNAL_LAST] = { 0 };

static void m3_chip_class_init (M3ChipClass *klass);
static void m3_chip_init (M3Chip *self);
static void m3_chip_finalize (GObject *object);
static void m3_chip_size_request (GtkWidget *widget, GtkRequisition *requisition);
static gboolean m3_chip_expose (GtkWidget *widget, GdkEventExpose *event);
static gboolean m3_chip_press (GtkWidget *widget, GdkEventButton *event, gpointer data);
static gboolean m3_chip_release (GtkWidget *widget, GdkEventButton *event, gpointer data);
static gboolean m3_chip_enter (GtkWidget *widget, GdkEventCrossing *event, gpointer data);
static gboolean m3_chip_leave (GtkWidget *widget, GdkEventCrossing *event, gpointer data);

G_DEFINE_TYPE (M3Chip, m3_chip, GTK_TYPE_WIDGET)

#define CHIP_HEIGHT 32
#define CHIP_CLOSE_W 32

static void
m3_chip_on_destroy (GtkObject *object, gpointer data)
{
  M3Chip *self = M3_CHIP (object);

  m3_theme_unfollow (GTK_WIDGET (self));
  m3_interaction_destroy (self->inter);
  g_free (self->inter);
  self->inter = NULL;
}

static void
m3_chip_class_init (M3ChipClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->finalize = m3_chip_finalize;

  widget_class->size_request = m3_chip_size_request;
  widget_class->expose_event = m3_chip_expose;

  chip_signals[CHIP_SIGNAL_CLICKED] =
    g_signal_new ("clicked", G_TYPE_FROM_CLASS (klass), G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (M3ChipClass, clicked),
                  NULL, NULL, g_cclosure_marshal_VOID__VOID, G_TYPE_NONE, 0);

  chip_signals[CHIP_SIGNAL_REMOVED] =
    g_signal_new ("removed", G_TYPE_FROM_CLASS (klass), G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (M3ChipClass, removed),
                  NULL, NULL, g_cclosure_marshal_VOID__VOID, G_TYPE_NONE, 0);

  chip_signals[CHIP_SIGNAL_TOGGLED] =
    g_signal_new ("toggled", G_TYPE_FROM_CLASS (klass), G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (M3ChipClass, toggled),
                  NULL, NULL, g_cclosure_marshal_VOID__VOID, G_TYPE_NONE, 0);
}

static void
m3_chip_init (M3Chip *self)
{
  self->label = NULL;
  self->icon_name = NULL;
  self->avatar_text = NULL;
  self->variant = M3_CHIP_ASSIST;
  self->selected = FALSE;
  self->removable = FALSE;
  self->elevated = FALSE;

  m3_widget_init_visual (GTK_WIDGET (self));

  self->inter = g_new0 (M3Interaction, 1);
  m3_interaction_init (self->inter, GTK_WIDGET (self));
  m3_interaction_add_events (self->inter);

  g_signal_connect (self, "button-press-event", G_CALLBACK (m3_chip_press), self);
  g_signal_connect (self, "button-release-event", G_CALLBACK (m3_chip_release), self);
  g_signal_connect (self, "enter-notify-event",
                    G_CALLBACK (m3_chip_enter), self);
  g_signal_connect (self, "leave-notify-event",
                    G_CALLBACK (m3_chip_leave), self);

  m3_theme_follow (GTK_WIDGET (self));

  g_signal_connect (self, "destroy", G_CALLBACK (m3_chip_on_destroy), NULL);

  gtk_widget_set_size_request (GTK_WIDGET (self), -1, CHIP_HEIGHT);
  gtk_widget_set_can_focus (GTK_WIDGET (self), TRUE);
}

static void
m3_chip_finalize (GObject *object)
{
  M3Chip *self = M3_CHIP (object);

  g_free (self->label);
  g_free (self->icon_name);
  g_free (self->avatar_text);

  G_OBJECT_CLASS (m3_chip_parent_class)->finalize (object);
}

M3Chip *
m3_chip_new (const gchar *label)
{
  M3Chip *self = g_object_new (M3_TYPE_CHIP, NULL);

  m3_chip_set_label (self, label);
  return self;
}

void
m3_chip_set_label (M3Chip *self, const gchar *label)
{
  g_return_if_fail (M3_IS_CHIP (self));

  g_free (self->label);
  self->label = g_strdup (label);
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

void
m3_chip_set_variant (M3Chip *self, M3ChipVariant variant)
{
  g_return_if_fail (M3_IS_CHIP (self));

  self->variant = variant;
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

void
m3_chip_set_icon (M3Chip *self, const gchar *icon_name)
{
  g_return_if_fail (M3_IS_CHIP (self));

  g_free (self->icon_name);
  self->icon_name = g_strdup (icon_name);
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

void
m3_chip_set_avatar_text (M3Chip *self, const gchar *text)
{
  g_return_if_fail (M3_IS_CHIP (self));

  g_free (self->avatar_text);
  self->avatar_text = g_strdup (text);
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

void
m3_chip_set_selected (M3Chip *self, gboolean selected)
{
  g_return_if_fail (M3_IS_CHIP (self));

  if (self->selected == selected)
    return;

  self->selected = selected;
  g_signal_emit (self, chip_signals[CHIP_SIGNAL_TOGGLED], 0);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

gboolean
m3_chip_get_selected (M3Chip *self)
{
  g_return_val_if_fail (M3_IS_CHIP (self), FALSE);
  return self->selected;
}

void
m3_chip_set_removable (M3Chip *self, gboolean removable)
{
  g_return_if_fail (M3_IS_CHIP (self));

  self->removable = removable;
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

void
m3_chip_set_elevated (M3Chip *self, gboolean elevated)
{
  g_return_if_fail (M3_IS_CHIP (self));

  self->elevated = elevated;
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

static void
m3_chip_size_request (GtkWidget *widget, GtkRequisition *requisition)
{
  M3Chip *self = M3_CHIP (widget);
  gint width = 16;
  gint label_w = 0;

  if (self->label && *self->label)
    label_w = (gint) ceil (m3_canvas_text_width (self->label,
                                                 m3f (M3_TYPE_LABEL_LARGE)));

  if (self->selected && self->variant == M3_CHIP_FILTER)
    width += 18 + 8;

  if (self->avatar_text)
    width += 24 + 8;
  else if (self->icon_name && *self->icon_name)
    width += 18 + 8;

  width += label_w;
  width += self->removable ? 12 + CHIP_CLOSE_W : 16;

  requisition->width = width;
  requisition->height = CHIP_HEIGHT;
}

static gboolean
m3_chip_expose (GtkWidget *widget, GdkEventExpose *event)
{
  M3Chip *self = M3_CHIP (widget);
  cairo_t *cr;
  gint w = widget->allocation.width;
  gint h = widget->allocation.height;
  gboolean enabled = m3_widget_enabled (widget);
  gdouble radius = 8;
  M3Color bg, fg, state;
  gboolean selected = self->selected;
  gboolean show_check = selected && self->variant == M3_CHIP_FILTER;
  gint x, close_w;

  cr = m3_widget_cairo (widget, event);

  if (selected) {
    bg = enabled ? m3c (M3_COLOR_SECONDARY_CONTAINER)
                 : m3c_a (M3_COLOR_ON_SURFACE, 0.12);
    fg = enabled ? m3c (M3_COLOR_ON_SECONDARY_CONTAINER)
                 : m3c_a (M3_COLOR_ON_SURFACE, 0.38);
    state = m3c (M3_COLOR_ON_SECONDARY_CONTAINER);
  } else {
    bg = self->elevated && enabled ? m3c (M3_COLOR_SURFACE_CONTAINER_LOW)
                                   : m3c_a (M3_COLOR_SURFACE, 0.0);
    fg = enabled ? m3c (M3_COLOR_ON_SURFACE_VARIANT)
                 : m3c_a (M3_COLOR_ON_SURFACE, 0.38);
    state = m3c (M3_COLOR_ON_SURFACE_VARIANT);
  }

  if (self->elevated && enabled)
    m3_canvas_shadow (cr, 0, 0, w, h, radius, 1, m3c (M3_COLOR_SHADOW));

  if (bg.a > 0.01)
    m3_canvas_fill_rounded (cr, bg, 0, 0, w, h, radius);

  if (!selected && !self->elevated)
    m3_canvas_stroke_rounded (cr, enabled ? m3c (M3_COLOR_OUTLINE_VARIANT)
                                          : m3c_a (M3_COLOR_ON_SURFACE, 0.12),
                              1.0, 0.5, 0.5, w - 1, h - 1, radius);

  m3_interaction_draw_state (self->inter, cr, 0, 0, w, h, radius,
                             enabled ? state : m3c_a (M3_COLOR_ON_SURFACE, 0.0));
  m3_interaction_draw_ripple (self->inter, cr, 0, 0, w, h, radius, state);

  x = 16;

  if (show_check) {
    m3_canvas_icon (cr, "object-select", 18, fg, x, (h - 18) / 2.0);
    x += 18 + 8;
  } else if (self->avatar_text && *self->avatar_text) {
    M3Color av = enabled ? m3c (M3_COLOR_PRIMARY) : m3c_a (M3_COLOR_ON_SURFACE, 0.38);
    cairo_set_source_rgba (cr, av.r, av.g, av.b, av.a);
    cairo_arc (cr, x + 12, h / 2.0, 12, 0, 2 * M_PI);
    cairo_fill (cr);
    m3_canvas_text (cr, self->avatar_text, m3f (M3_TYPE_LABEL_MEDIUM),
                    m3c (M3_COLOR_ON_PRIMARY), x, 0, 24, h, PANGO_ALIGN_CENTER);
    x += 24 + 8;
  } else if (self->icon_name && *self->icon_name) {
    m3_canvas_icon (cr, self->icon_name, 18, fg, x, (h - 18) / 2.0);
    x += 18 + 8;
  }

  close_w = self->removable ? CHIP_CLOSE_W : 0;

  if (self->label && *self->label)
    m3_canvas_text (cr, self->label, m3f (M3_TYPE_LABEL_LARGE), fg,
                    x, 0, w - x - 12 - close_w, h, PANGO_ALIGN_LEFT);

  if (self->removable) {
    gint cx = w - 16 - 9;

    cairo_save (cr);
    cairo_set_source_rgba (cr, fg.r, fg.g, fg.b, fg.a);
    cairo_set_line_width (cr, 1.6);
    cairo_set_line_cap (cr, CAIRO_LINE_CAP_ROUND);
    cairo_move_to (cr, cx - 4, h / 2.0 - 4);
    cairo_line_to (cr, cx + 4, h / 2.0 + 4);
    cairo_move_to (cr, cx + 4, h / 2.0 - 4);
    cairo_line_to (cr, cx - 4, h / 2.0 + 4);
    cairo_stroke (cr);
    cairo_restore (cr);
  }

  if (self->inter->focused && enabled)
    m3_draw_focus_ring (cr, 1, 1, w - 2, h - 2, radius - 1);

  cairo_destroy (cr);
  return FALSE;
}

static gboolean
m3_chip_enter (GtkWidget *widget, GdkEventCrossing *event, gpointer data)
{
  M3Chip *self = M3_CHIP (widget);

  if (event->detail != GDK_NOTIFY_INFERIOR)
    m3_interaction_set_hover (self->inter, TRUE);
  return FALSE;
}

static gboolean
m3_chip_leave (GtkWidget *widget, GdkEventCrossing *event, gpointer data)
{
  M3Chip *self = M3_CHIP (widget);

  if (event->detail != GDK_NOTIFY_INFERIOR)
    m3_interaction_set_hover (self->inter, FALSE);
  return FALSE;
}

static gboolean
m3_chip_press (GtkWidget *widget, GdkEventButton *event, gpointer data)
{
  M3Chip *self = M3_CHIP (widget);

  if (event->button != 1 || !m3_widget_enabled (widget))
    return FALSE;

  gtk_widget_grab_focus (widget);
  m3_interaction_press (self->inter, event->x, event->y);
  gtk_grab_add (widget);

  self->close_armed = self->removable &&
                     event->x > widget->allocation.width - CHIP_CLOSE_W;

  return TRUE;
}

static gboolean
m3_chip_release (GtkWidget *widget, GdkEventButton *event, gpointer data)
{
  M3Chip *self = M3_CHIP (widget);
  gboolean inside = event->x >= 0 && event->y >= 0 &&
                    event->x < widget->allocation.width &&
                    event->y < widget->allocation.height;

  if (event->button != 1)
    return FALSE;

  m3_interaction_release (self->inter);

  if (gtk_grab_get_current () == widget)
    gtk_grab_remove (widget);

  if (inside && self->close_armed) {
    g_signal_emit (self, chip_signals[CHIP_SIGNAL_REMOVED], 0);
  } else if (inside) {
    if (self->variant == M3_CHIP_FILTER) {
      self->selected = !self->selected;
      g_signal_emit (self, chip_signals[CHIP_SIGNAL_TOGGLED], 0);
    }
    g_signal_emit (self, chip_signals[CHIP_SIGNAL_CLICKED], 0);
    gtk_widget_queue_draw (widget);
  }

  self->close_armed = FALSE;
  return TRUE;
}

/* ====================================================================== */
/* M3Divider                                                              */
/* ====================================================================== */

static void m3_divider_class_init (M3DividerClass *klass);
static void m3_divider_init (M3Divider *self);
static void m3_divider_size_request (GtkWidget *widget, GtkRequisition *requisition);
static gboolean m3_divider_expose (GtkWidget *widget, GdkEventExpose *event);

G_DEFINE_TYPE (M3Divider, m3_divider, GTK_TYPE_WIDGET)

static void
m3_divider_class_init (M3DividerClass *klass)
{
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  widget_class->size_request = m3_divider_size_request;
  widget_class->expose_event = m3_divider_expose;
}

static void
m3_divider_init (M3Divider *self)
{
  self->vertical = FALSE;
  self->inset = 0;

  m3_widget_init_visual (GTK_WIDGET (self));
  m3_theme_follow (GTK_WIDGET (self));
}

GtkWidget *
m3_divider_new (void)
{
  return g_object_new (M3_TYPE_DIVIDER, NULL);
}

void
m3_divider_set_vertical (M3Divider *self, gboolean vertical)
{
  g_return_if_fail (M3_IS_DIVIDER (self));

  self->vertical = vertical;
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

void
m3_divider_set_inset (M3Divider *self, gint inset)
{
  g_return_if_fail (M3_IS_DIVIDER (self));

  self->inset = MAX (inset, 0);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

static void
m3_divider_size_request (GtkWidget *widget, GtkRequisition *requisition)
{
  M3Divider *self = M3_DIVIDER (widget);

  requisition->width = self->vertical ? 1 : 1;
  requisition->height = self->vertical ? 1 : 1;
}

static gboolean
m3_divider_expose (GtkWidget *widget, GdkEventExpose *event)
{
  M3Divider *self = M3_DIVIDER (widget);
  cairo_t *cr = m3_widget_cairo (widget, event);
  M3Color color = m3c (M3_COLOR_OUTLINE_VARIANT);
  gint w = widget->allocation.width;
  gint h = widget->allocation.height;

  cairo_set_source_rgba (cr, color.r, color.g, color.b, color.a);

  if (self->vertical) {
    cairo_rectangle (cr, w / 2.0, self->inset, 1, MAX (h - 2 * self->inset, 0));
  } else {
    cairo_rectangle (cr, self->inset, h / 2.0, MAX (w - 2 * self->inset, 0), 1);
  }

  cairo_fill (cr);
  cairo_destroy (cr);
  return FALSE;
}

/* ====================================================================== */
/* M3Badge                                                                */
/* ====================================================================== */

static void m3_badge_class_init (M3BadgeClass *klass);
static void m3_badge_init (M3Badge *self);
static void m3_badge_finalize (GObject *object);
static void m3_badge_size_request (GtkWidget *widget, GtkRequisition *requisition);
static gboolean m3_badge_expose (GtkWidget *widget, GdkEventExpose *event);

G_DEFINE_TYPE (M3Badge, m3_badge, GTK_TYPE_WIDGET)

static void
m3_badge_class_init (M3BadgeClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->finalize = m3_badge_finalize;
  widget_class->size_request = m3_badge_size_request;
  widget_class->expose_event = m3_badge_expose;
}

static void
m3_badge_init (M3Badge *self)
{
  self->label = NULL;

  m3_widget_init_visual (GTK_WIDGET (self));
  m3_theme_follow (GTK_WIDGET (self));

  gtk_widget_set_size_request (GTK_WIDGET (self), 16, 16);
}

static void
m3_badge_finalize (GObject *object)
{
  M3Badge *self = M3_BADGE (object);

  g_free (self->label);

  G_OBJECT_CLASS (m3_badge_parent_class)->finalize (object);
}

GtkWidget *
m3_badge_new (const gchar *label)
{
  M3Badge *self = g_object_new (M3_TYPE_BADGE, NULL);

  m3_badge_set_label (self, label);
  return GTK_WIDGET (self);
}

void
m3_badge_set_label (M3Badge *self, const gchar *label)
{
  g_return_if_fail (M3_IS_BADGE (self));

  g_free (self->label);
  self->label = g_strdup (label);
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

static void
m3_badge_size_request (GtkWidget *widget, GtkRequisition *requisition)
{
  M3Badge *self = M3_BADGE (widget);
  gint w = 16;

  if (self->label && *self->label) {
    gdouble tw = m3_canvas_text_width (self->label, m3f (M3_TYPE_LABEL_SMALL));
    w = MAX (16, (gint) ceil (tw) + 10);
  }

  requisition->width = w;
  requisition->height = 16;
}

static gboolean
m3_badge_expose (GtkWidget *widget, GdkEventExpose *event)
{
  M3Badge *self = M3_BADGE (widget);
  cairo_t *cr = m3_widget_cairo (widget, event);
  gint w = widget->allocation.width;
  gint h = widget->allocation.height;

  m3_canvas_fill_rounded (cr, m3c (M3_COLOR_ERROR), 0, 0, w, h, h / 2.0);

  if (self->label && *self->label)
    m3_canvas_text (cr, self->label, m3f (M3_TYPE_LABEL_SMALL),
                    m3c (M3_COLOR_ON_ERROR), 0, 0, w, h, PANGO_ALIGN_CENTER);

  cairo_destroy (cr);
  return FALSE;
}
