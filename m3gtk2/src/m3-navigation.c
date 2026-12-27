/* m3-navigation.c - app bar, tabs, navigation bar/rail and lists */

#include "m3/m3-navigation.h"
#include "m3/m3-theme.h"
#include "m3/m3-canvas.h"
#include "m3/m3-interaction.h"

#include "m3-private.h"

#include <gdk/gdkkeysyms.h>
#include <math.h>

static void nav_item_free (gpointer data)
{
  M3NavItem *item = data;

  g_free (item->icon);
  g_free (item->label);
  g_free (item);
}

/* ====================================================================== */
/* M3AppBar                                                               */
/* ====================================================================== */

enum {
  APP_BAR_SIGNAL_LEADING,
  APP_BAR_SIGNAL_LAST
};

static guint app_bar_signals[APP_BAR_SIGNAL_LAST] = { 0 };

static void m3_app_bar_class_init (M3AppBarClass *klass);
static void m3_app_bar_init (M3AppBar *self);
static void m3_app_bar_finalize (GObject *object);
static void m3_app_bar_size_request (GtkWidget *widget, GtkRequisition *requisition);
static void m3_app_bar_size_allocate (GtkWidget *widget, GtkAllocation *allocation);
static gboolean m3_app_bar_expose (GtkWidget *widget, GdkEventExpose *event);

G_DEFINE_TYPE (M3AppBar, m3_app_bar, GTK_TYPE_BIN)

#define APP_BAR_HEIGHT 64
#define APP_BAR_LEADING 56

static gboolean
app_bar_enter (GtkWidget *widget, GdkEventCrossing *event, gpointer data)
{
  M3AppBar *self = M3_APP_BAR (widget);

  if (event->detail == GDK_NOTIFY_INFERIOR)
    return FALSE;

  if (self->leading_icon && event->x < APP_BAR_LEADING)
    m3_interaction_set_hover (self->leading_inter, TRUE);
  return FALSE;
}

static gboolean
app_bar_leave (GtkWidget *widget, GdkEventCrossing *event, gpointer data)
{
  M3AppBar *self = M3_APP_BAR (widget);

  if (event->detail == GDK_NOTIFY_INFERIOR)
    return FALSE;

  m3_interaction_set_hover (self->leading_inter, FALSE);
  return FALSE;
}

static gboolean
app_bar_press (GtkWidget *widget, GdkEventButton *event, gpointer data)
{
  M3AppBar *self = M3_APP_BAR (widget);

  if (event->button != 1 || event->x >= APP_BAR_LEADING || !self->leading_icon)
    return FALSE;

  m3_interaction_press (self->leading_inter,
                        APP_BAR_LEADING / 2.0, APP_BAR_HEIGHT / 2.0);
  gtk_grab_add (widget);
  return TRUE;
}

static gboolean
app_bar_release (GtkWidget *widget, GdkEventButton *event, gpointer data)
{
  M3AppBar *self = M3_APP_BAR (widget);
  gboolean inside = event->x >= 0 && event->x < APP_BAR_LEADING &&
                    event->y >= 0 && event->y < APP_BAR_HEIGHT;

  if (event->button != 1)
    return FALSE;

  m3_interaction_release (self->leading_inter);

  if (gtk_grab_get_current () == widget)
    gtk_grab_remove (widget);

  if (inside)
    g_signal_emit (self, app_bar_signals[APP_BAR_SIGNAL_LEADING], 0);

  return TRUE;
}

static void
m3_app_bar_on_destroy (GtkObject *object, gpointer data)
{
  M3AppBar *self = M3_APP_BAR (object);

  m3_theme_unfollow (GTK_WIDGET (self));
  if (self->leading_inter) {
    m3_interaction_destroy (self->leading_inter);
    g_free (self->leading_inter);
    self->leading_inter = NULL;
  }
}

static void
m3_app_bar_class_init (M3AppBarClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->finalize = m3_app_bar_finalize;

  widget_class->size_request = m3_app_bar_size_request;
  widget_class->size_allocate = m3_app_bar_size_allocate;
  widget_class->expose_event = m3_app_bar_expose;

  app_bar_signals[APP_BAR_SIGNAL_LEADING] =
    g_signal_new ("leading-clicked",
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (M3AppBarClass, leading_clicked),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__VOID,
                  G_TYPE_NONE, 0);
}

static void
m3_app_bar_init (M3AppBar *self)
{
  GtkWidget *alignment;
  GtkWidget *box;

  self->title = NULL;
  self->leading_icon = NULL;
  self->center_title = FALSE;
  self->height = APP_BAR_HEIGHT;

  m3_widget_init_visual (GTK_WIDGET (self));

  box = gtk_hbox_new (FALSE, 0);
  alignment = gtk_alignment_new (1.0, 0.5, 0.0, 0.0);
  gtk_container_add (GTK_CONTAINER (alignment), box);
  gtk_container_add (GTK_CONTAINER (self), alignment);
  gtk_widget_show (box);
  gtk_widget_show (alignment);

  self->actions = box;

  self->leading_inter = g_new0 (M3Interaction, 1);
  m3_interaction_init (self->leading_inter, GTK_WIDGET (self));

  g_signal_connect (self, "enter-notify-event", G_CALLBACK (app_bar_enter), self);
  g_signal_connect (self, "leave-notify-event", G_CALLBACK (app_bar_leave), self);
  g_signal_connect (self, "button-press-event", G_CALLBACK (app_bar_press), self);
  g_signal_connect (self, "button-release-event", G_CALLBACK (app_bar_release), self);

  gtk_widget_add_events (GTK_WIDGET (self),
                         GDK_ENTER_NOTIFY_MASK | GDK_LEAVE_NOTIFY_MASK |
                         GDK_BUTTON_PRESS_MASK | GDK_BUTTON_RELEASE_MASK);

  m3_theme_follow (GTK_WIDGET (self));

  g_signal_connect (self, "destroy", G_CALLBACK (m3_app_bar_on_destroy), NULL);

  gtk_widget_set_size_request (GTK_WIDGET (self), -1, APP_BAR_HEIGHT);
}

static void
m3_app_bar_finalize (GObject *object)
{
  M3AppBar *self = M3_APP_BAR (object);

  g_free (self->title);
  g_free (self->leading_icon);

  G_OBJECT_CLASS (m3_app_bar_parent_class)->finalize (object);
}

M3AppBar *
m3_app_bar_new (const gchar *title)
{
  M3AppBar *self = g_object_new (M3_TYPE_APP_BAR, NULL);

  m3_app_bar_set_title (self, title);
  return self;
}

void
m3_app_bar_set_title (M3AppBar *self, const gchar *title)
{
  g_return_if_fail (M3_IS_APP_BAR (self));

  g_free (self->title);
  self->title = g_strdup (title);
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

void
m3_app_bar_set_leading_icon (M3AppBar *self, const gchar *icon_name)
{
  g_return_if_fail (M3_IS_APP_BAR (self));

  g_free (self->leading_icon);
  self->leading_icon = g_strdup (icon_name);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

void
m3_app_bar_set_center_title (M3AppBar *self, gboolean center)
{
  g_return_if_fail (M3_IS_APP_BAR (self));

  self->center_title = center;
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

void
m3_app_bar_pack_end (M3AppBar *self, GtkWidget *widget)
{
  g_return_if_fail (M3_IS_APP_BAR (self));
  g_return_if_fail (GTK_IS_WIDGET (widget));

  gtk_box_pack_end (GTK_BOX (self->actions), widget, FALSE, FALSE, 4);
}

static void
m3_app_bar_size_request (GtkWidget *widget, GtkRequisition *requisition)
{
  M3AppBar *self = M3_APP_BAR (widget);
  gint title_w = 0;
  GtkRequisition actions_req;
  gdouble w = 0;

  if (self->title && *self->title)
    title_w = (gint) ceil (m3_canvas_text_width (self->title,
                                                 m3f (M3_TYPE_TITLE_LARGE)));

  if (self->actions)
    gtk_widget_size_request (self->actions, &actions_req);
  else
    actions_req.width = 0;

  w = title_w + (self->leading_icon ? APP_BAR_LEADING : 16) + 16;
  w += actions_req.width + 8;

  requisition->width = MAX ((gint) w, 200);
  requisition->height = self->height;
}

static void
m3_app_bar_size_allocate (GtkWidget *widget, GtkAllocation *allocation)
{
  M3AppBar *self = M3_APP_BAR (widget);
  GtkRequisition actions_req;

  widget->allocation = *allocation;

  if (!GTK_BIN (self)->child)
    return;

  gtk_widget_size_request (GTK_BIN (self)->child, &actions_req);

  GtkAllocation child;
  child.x = allocation->x + allocation->width - MAX (actions_req.width, 8) - 4;
  child.y = allocation->y;
  child.width = MAX (actions_req.width, 8);
  child.height = allocation->height;

  gtk_widget_size_allocate (GTK_BIN (self)->child, &child);
}

static gboolean
m3_app_bar_expose (GtkWidget *widget, GdkEventExpose *event)
{
  M3AppBar *self = M3_APP_BAR (widget);
  cairo_t *cr;
  gint w = widget->allocation.width;
  gint h = widget->allocation.height;
  gint title_x = self->leading_icon ? APP_BAR_LEADING : 16;
  gint actions_w = 0;

  cr = m3_widget_cairo (widget, event);

  m3_canvas_fill_rounded (cr, m3c (M3_COLOR_SURFACE), 0, 0, w, h, 0);

  if (self->leading_icon) {
    M3Color icon_color = m3c (M3_COLOR_ON_SURFACE);
    gdouble alpha = self->leading_inter->hover.value * M3_STATE_HOVER +
                    self->leading_inter->press.value * M3_STATE_PRESSED;

    if (alpha > 0.002) {
      cairo_set_source_rgba (cr, icon_color.r, icon_color.g, icon_color.b, alpha);
      cairo_arc (cr, APP_BAR_LEADING / 2.0, h / 2.0, 20, 0, 2 * M_PI);
      cairo_fill (cr);
    }

    m3_canvas_icon (cr, self->leading_icon, 24, icon_color,
                    (APP_BAR_LEADING - 24) / 2.0, (h - 24) / 2.0);
  }

  if (GTK_BIN (self)->child) {
    GtkRequisition req;
    gtk_widget_size_request (GTK_BIN (self)->child, &req);
    actions_w = req.width + 8;
  }

  if (self->title && *self->title) {
    gint avail = w - title_x - actions_w - 16;
    PangoAlignment align = PANGO_ALIGN_LEFT;
    gint x = title_x;

    if (self->center_title) {
      align = PANGO_ALIGN_CENTER;
      x = 0;
      avail = w - 16;
    }

    m3_canvas_text (cr, self->title, m3f (M3_TYPE_TITLE_LARGE),
                    m3c (M3_COLOR_ON_SURFACE), x, 0, MAX (avail, 16), h, align);
  }

  cairo_destroy (cr);

  return GTK_WIDGET_CLASS (m3_app_bar_parent_class)->expose_event (widget, event);
}

/* ====================================================================== */
/* M3Tabs                                                                 */
/* ====================================================================== */

enum {
  TABS_SIGNAL_CHANGED,
  TABS_SIGNAL_LAST
};

static guint tabs_signals[TABS_SIGNAL_LAST] = { 0 };

static void m3_tabs_class_init (M3TabsClass *klass);
static void m3_tabs_init (M3Tabs *self);
static void m3_tabs_finalize (GObject *object);
static void m3_tabs_size_request (GtkWidget *widget, GtkRequisition *requisition);
static gboolean m3_tabs_expose (GtkWidget *widget, GdkEventExpose *event);
static gboolean m3_tabs_press (GtkWidget *widget, GdkEventButton *event, gpointer data);
static gboolean m3_tabs_key (GtkWidget *widget, GdkEventKey *event, gpointer data);

G_DEFINE_TYPE (M3Tabs, m3_tabs, GTK_TYPE_WIDGET)

#define TABS_HEIGHT 48

static void
m3_tabs_real_change (M3Tabs *self, gint index)
{
  if (index < 0 || index >= (gint) self->labels->len || index == self->active)
    return;

  self->active = index;
  g_signal_emit (self, tabs_signals[TABS_SIGNAL_CHANGED], 0, index);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

static void
m3_tabs_on_destroy (GtkObject *object, gpointer data)
{
  M3Tabs *self = M3_TABS (object);

  m3_theme_unfollow (GTK_WIDGET (self));
  m3_interaction_destroy (self->inter);
  g_free (self->inter);
  self->inter = NULL;
}

static void
m3_tabs_class_init (M3TabsClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->finalize = m3_tabs_finalize;
  widget_class->size_request = m3_tabs_size_request;
  widget_class->expose_event = m3_tabs_expose;

  tabs_signals[TABS_SIGNAL_CHANGED] =
    g_signal_new ("changed",
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (M3TabsClass, changed),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__INT,
                  G_TYPE_NONE, 1, G_TYPE_INT);
}

static void
m3_tabs_init (M3Tabs *self)
{
  self->labels = g_ptr_array_new_with_free_func (g_free);
  self->active = 0;
  self->hover_index = -1;

  m3_widget_init_visual (GTK_WIDGET (self));

  self->inter = g_new0 (M3Interaction, 1);
  m3_interaction_init (self->inter, GTK_WIDGET (self));
  m3_interaction_add_events (self->inter);

  g_signal_connect (self, "button-press-event", G_CALLBACK (m3_tabs_press), self);
  g_signal_connect (self, "key-press-event", G_CALLBACK (m3_tabs_key), self);

  m3_theme_follow (GTK_WIDGET (self));

  g_signal_connect (self, "destroy", G_CALLBACK (m3_tabs_on_destroy), NULL);

  gtk_widget_set_size_request (GTK_WIDGET (self), 240, TABS_HEIGHT);
}

static void
m3_tabs_finalize (GObject *object)
{
  M3Tabs *self = M3_TABS (object);

  g_ptr_array_free (self->labels, TRUE);

  G_OBJECT_CLASS (m3_tabs_parent_class)->finalize (object);
}

M3Tabs *
m3_tabs_new (void)
{
  return g_object_new (M3_TYPE_TABS, NULL);
}

void
m3_tabs_append (M3Tabs *self, const gchar *label)
{
  g_return_if_fail (M3_IS_TABS (self));

  g_ptr_array_add (self->labels, g_strdup (label));
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

void
m3_tabs_set_active (M3Tabs *self, gint index)
{
  g_return_if_fail (M3_IS_TABS (self));

  m3_tabs_real_change (self, index);
}

gint
m3_tabs_get_active (M3Tabs *self)
{
  g_return_val_if_fail (M3_IS_TABS (self), 0);
  return self->active;
}

gint
m3_tabs_get_count (M3Tabs *self)
{
  g_return_val_if_fail (M3_IS_TABS (self), 0);
  return (gint) self->labels->len;
}

static void
m3_tabs_size_request (GtkWidget *widget, GtkRequisition *requisition)
{
  M3Tabs *self = M3_TABS (widget);
  gint width = 0;

  for (guint i = 0; i < self->labels->len; i++) {
    gdouble tw = m3_canvas_text_width (g_ptr_array_index (self->labels, i),
                                       m3f (M3_TYPE_TITLE_SMALL));
    width += MAX ((gint) ceil (tw) + 48, 72);
  }

  requisition->width = MAX (width, 120);
  requisition->height = TABS_HEIGHT;
}

static gboolean
m3_tabs_expose (GtkWidget *widget, GdkEventExpose *event)
{
  M3Tabs *self = M3_TABS (widget);
  cairo_t *cr;
  gint w = widget->allocation.width;
  gint h = widget->allocation.height;
  gint n = (gint) self->labels->len;
  gdouble tab_w = n > 0 ? (gdouble) w / n : w;

  cr = m3_widget_cairo (widget, event);

  /* baseline */
  cairo_set_source_rgba (cr, m3c (M3_COLOR_OUTLINE_VARIANT).r,
                         m3c (M3_COLOR_OUTLINE_VARIANT).g,
                         m3c (M3_COLOR_OUTLINE_VARIANT).b, 0.6);
  cairo_rectangle (cr, 0, h - 1, w, 1);
  cairo_fill (cr);

  for (gint i = 0; i < n; i++) {
    gdouble x = i * tab_w;
    const gchar *label = g_ptr_array_index (self->labels, i);
    M3Color fg = (i == self->active) ? m3c (M3_COLOR_PRIMARY)
                                     : m3c (M3_COLOR_ON_SURFACE_VARIANT);
    M3Color layer = (i == self->active) ? m3c (M3_COLOR_PRIMARY)
                                        : m3c (M3_COLOR_ON_SURFACE);

    if (i == self->hover_index) {
      cairo_set_source_rgba (cr, layer.r, layer.g, layer.b, M3_STATE_HOVER);
      cairo_rectangle (cr, x, 0, tab_w, h - 1);
      cairo_fill (cr);
    }

    if (i == self->active) {
      m3_canvas_fill_rounded (cr, m3c (M3_COLOR_PRIMARY),
                              x + 8, h - 3, MAX (tab_w - 16, 4), 3, 3);
    }

    m3_canvas_text (cr, label, m3f (M3_TYPE_TITLE_SMALL), fg,
                    x, 0, tab_w, h - 4, PANGO_ALIGN_CENTER);
  }

  cairo_destroy (cr);
  return FALSE;
}

static gboolean
m3_tabs_press (GtkWidget *widget, GdkEventButton *event, gpointer data)
{
  M3Tabs *self = M3_TABS (widget);
  gint n = (gint) self->labels->len;
  gdouble tab_w;

  if (event->button != 1 || n == 0)
    return FALSE;

  tab_w = (gdouble) widget->allocation.width / n;

  gtk_widget_grab_focus (widget);
  m3_interaction_press (self->inter, event->x, event->y);
  m3_tabs_real_change (self, (gint) (event->x / tab_w));

  return TRUE;
}

static gboolean
m3_tabs_key (GtkWidget *widget, GdkEventKey *event, gpointer data)
{
  M3Tabs *self = M3_TABS (widget);

  if (event->keyval == GDK_Left || event->keyval == GDK_Right) {
    gint next = self->active + (event->keyval == GDK_Right ? 1 : -1);
    m3_tabs_real_change (self, CLAMP (next, 0, (gint) self->labels->len - 1));
    return TRUE;
  }

  return FALSE;
}

/* ====================================================================== */
/* M3NavigationBar                                                        */
/* ====================================================================== */

enum {
  NAV_BAR_SIGNAL_CHANGED,
  NAV_BAR_SIGNAL_LAST
};

static guint nav_bar_signals[NAV_BAR_SIGNAL_LAST] = { 0 };

static void m3_nav_bar_class_init (M3NavigationBarClass *klass);
static void m3_nav_bar_init (M3NavigationBar *self);
static void m3_nav_bar_finalize (GObject *object);
static void m3_nav_bar_size_request (GtkWidget *widget, GtkRequisition *requisition);
static gboolean m3_nav_bar_expose (GtkWidget *widget, GdkEventExpose *event);
static gboolean m3_nav_bar_press (GtkWidget *widget, GdkEventButton *event, gpointer data);
static gboolean m3_nav_bar_motion (GtkWidget *widget, GdkEventMotion *event, gpointer data);
static gboolean m3_nav_bar_leave (GtkWidget *widget, GdkEventCrossing *event, gpointer data);

G_DEFINE_TYPE (M3NavigationBar, m3_nav_bar, GTK_TYPE_WIDGET)

#define NAV_BAR_HEIGHT 80

static void
nav_bar_change (M3NavigationBar *self, gint index)
{
  if (index < 0 || index >= (gint) self->items->len || index == self->active)
    return;

  self->active = index;
  g_signal_emit (self, nav_bar_signals[NAV_BAR_SIGNAL_CHANGED], 0, index);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

static void
m3_nav_bar_on_destroy (GtkObject *object, gpointer data)
{
  M3NavigationBar *self = M3_NAV_BAR (object);

  m3_theme_unfollow (GTK_WIDGET (self));
  if (self->inter) {
    m3_interaction_destroy (self->inter);
    g_free (self->inter);
    self->inter = NULL;
  }
}

static void
m3_nav_bar_class_init (M3NavigationBarClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->finalize = m3_nav_bar_finalize;
  widget_class->size_request = m3_nav_bar_size_request;
  widget_class->expose_event = m3_nav_bar_expose;

  nav_bar_signals[NAV_BAR_SIGNAL_CHANGED] =
    g_signal_new ("changed",
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (M3NavigationBarClass, changed),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__INT,
                  G_TYPE_NONE, 1, G_TYPE_INT);
}

static void
m3_nav_bar_init (M3NavigationBar *self)
{
  self->items = g_ptr_array_new_with_free_func (nav_item_free);
  self->active = 0;
  self->hover_index = -1;

  m3_widget_init_visual (GTK_WIDGET (self));

  self->inter = g_new0 (M3Interaction, 1);
  m3_interaction_init (self->inter, GTK_WIDGET (self));
  m3_interaction_add_events (self->inter);

  g_signal_connect (self, "button-press-event", G_CALLBACK (m3_nav_bar_press), self);
  g_signal_connect (self, "motion-notify-event", G_CALLBACK (m3_nav_bar_motion), self);
  g_signal_connect (self, "leave-notify-event", G_CALLBACK (m3_nav_bar_leave), self);

  m3_theme_follow (GTK_WIDGET (self));

  g_signal_connect (self, "destroy", G_CALLBACK (m3_nav_bar_on_destroy), NULL);

  gtk_widget_set_size_request (GTK_WIDGET (self), 320, NAV_BAR_HEIGHT);
}

static void
m3_nav_bar_finalize (GObject *object)
{
  M3NavigationBar *self = M3_NAV_BAR (object);

  g_ptr_array_free (self->items, TRUE);

  G_OBJECT_CLASS (m3_nav_bar_parent_class)->finalize (object);
}

M3NavigationBar *
m3_nav_bar_new (void)
{
  return g_object_new (M3_TYPE_NAV_BAR, NULL);
}

void
m3_nav_bar_add_item (M3NavigationBar *self, const gchar *icon, const gchar *label)
{
  M3NavItem *item;

  g_return_if_fail (M3_IS_NAV_BAR (self));

  item = g_new0 (M3NavItem, 1);
  item->icon = g_strdup (icon);
  item->label = g_strdup (label);

  g_ptr_array_add (self->items, item);
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

void
m3_nav_bar_set_active (M3NavigationBar *self, gint index)
{
  g_return_if_fail (M3_IS_NAV_BAR (self));

  nav_bar_change (self, index);
}

gint
m3_nav_bar_get_active (M3NavigationBar *self)
{
  g_return_val_if_fail (M3_IS_NAV_BAR (self), 0);
  return self->active;
}

GtkWidget *
m3_nav_bar_get_widget (M3NavigationBar *self)
{
  return GTK_WIDGET (self);
}

static gint
nav_bar_index_at (M3NavigationBar *self, gdouble x)
{
  gint n = (gint) self->items->len;
  gdouble item_w;

  if (n == 0)
    return -1;

  item_w = (gdouble) GTK_WIDGET (self)->allocation.width / n;
  return CLAMP ((gint) (x / item_w), 0, n - 1);
}

static void
m3_nav_bar_size_request (GtkWidget *widget, GtkRequisition *requisition)
{
  requisition->width = 320;
  requisition->height = NAV_BAR_HEIGHT;
}

static gboolean
m3_nav_bar_expose (GtkWidget *widget, GdkEventExpose *event)
{
  M3NavigationBar *self = M3_NAV_BAR (widget);
  cairo_t *cr;
  gint w = widget->allocation.width;
  gint h = widget->allocation.height;
  gint n = (gint) self->items->len;
  gdouble item_w = n > 0 ? (gdouble) w / n : w;

  cr = m3_widget_cairo (widget, event);

  m3_canvas_fill_rounded (cr, m3c (M3_COLOR_SURFACE_CONTAINER), 0, 0, w, h, 0);

  for (gint i = 0; i < n; i++) {
    M3NavItem *item = g_ptr_array_index (self->items, i);
    gdouble cx = i * item_w + item_w / 2.0;
    gboolean active = i == self->active;
    M3Color icon_color = active ? m3c (M3_COLOR_ON_SECONDARY_CONTAINER)
                                : m3c (M3_COLOR_ON_SURFACE_VARIANT);
    M3Color label_color = active ? m3c (M3_COLOR_ON_SURFACE)
                                 : m3c (M3_COLOR_ON_SURFACE_VARIANT);

    if (i == self->hover_index) {
      M3Color layer = m3c (M3_COLOR_ON_SURFACE);
      cairo_set_source_rgba (cr, layer.r, layer.g, layer.b, M3_STATE_HOVER);
      cairo_rectangle (cr, i * item_w, 0, item_w, h);
      cairo_fill (cr);
    }

    if (active) {
      m3_canvas_fill_rounded (cr, m3c (M3_COLOR_SECONDARY_CONTAINER),
                              cx - 32, 12, 64, 32, 16);
    }

    if (item->icon)
      m3_canvas_icon (cr, item->icon, 24, icon_color, cx - 12, 16);

    if (item->label)
      m3_canvas_text (cr, item->label, m3f (M3_TYPE_LABEL_MEDIUM), label_color,
                      i * item_w, 48, item_w, 20, PANGO_ALIGN_CENTER);
  }

  cairo_destroy (cr);
  return FALSE;
}

static gboolean
m3_nav_bar_press (GtkWidget *widget, GdkEventButton *event, gpointer data)
{
  M3NavigationBar *self = M3_NAV_BAR (widget);
  gint index;

  if (event->button != 1)
    return FALSE;

  index = nav_bar_index_at (self, event->x);
  if (index >= 0)
    nav_bar_change (self, index);

  gtk_widget_grab_focus (widget);
  return TRUE;
}

static gboolean
m3_nav_bar_motion (GtkWidget *widget, GdkEventMotion *event, gpointer data)
{
  M3NavigationBar *self = M3_NAV_BAR (widget);
  gint index = nav_bar_index_at (self, event->x);

  if (index != self->hover_index) {
    self->hover_index = index;
    gtk_widget_queue_draw (widget);
  }

  return FALSE;
}

static gboolean
m3_nav_bar_leave (GtkWidget *widget, GdkEventCrossing *event, gpointer data)
{
  M3NavigationBar *self = M3_NAV_BAR (widget);

  if (self->hover_index != -1) {
    self->hover_index = -1;
    gtk_widget_queue_draw (widget);
  }

  return FALSE;
}

/* ====================================================================== */
/* M3NavigationRail                                                       */
/* ====================================================================== */

enum {
  NAV_RAIL_SIGNAL_CHANGED,
  NAV_RAIL_SIGNAL_LAST
};

static guint nav_rail_signals[NAV_RAIL_SIGNAL_LAST] = { 0 };

static void m3_nav_rail_class_init (M3NavigationRailClass *klass);
static void m3_nav_rail_init (M3NavigationRail *self);
static void m3_nav_rail_finalize (GObject *object);
static void m3_nav_rail_size_request (GtkWidget *widget, GtkRequisition *requisition);
static void m3_nav_rail_size_allocate (GtkWidget *widget, GtkAllocation *allocation);
static gboolean m3_nav_rail_expose (GtkWidget *widget, GdkEventExpose *event);
static gboolean m3_nav_rail_press (GtkWidget *widget, GdkEventButton *event, gpointer data);
static gboolean m3_nav_rail_motion (GtkWidget *widget, GdkEventMotion *event, gpointer data);
static gboolean m3_nav_rail_leave (GtkWidget *widget, GdkEventCrossing *event, gpointer data);

G_DEFINE_TYPE (M3NavigationRail, m3_nav_rail, GTK_TYPE_BIN)

#define RAIL_WIDTH 80
#define RAIL_EXTENDED_WIDTH 220
#define RAIL_TOP 8
#define RAIL_ITEM_H 56

static void
nav_rail_change (M3NavigationRail *self, gint index)
{
  if (index < 0 || index >= (gint) self->items->len || index == self->active)
    return;

  self->active = index;
  g_signal_emit (self, nav_rail_signals[NAV_RAIL_SIGNAL_CHANGED], 0, index);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

static void
m3_nav_rail_on_destroy (GtkObject *object, gpointer data)
{
  M3NavigationRail *self = M3_NAV_RAIL (object);

  m3_theme_unfollow (GTK_WIDGET (self));
  if (self->inter) {
    m3_interaction_destroy (self->inter);
    g_free (self->inter);
    self->inter = NULL;
  }
}

static void
m3_nav_rail_class_init (M3NavigationRailClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->finalize = m3_nav_rail_finalize;
  widget_class->size_request = m3_nav_rail_size_request;
  widget_class->size_allocate = m3_nav_rail_size_allocate;
  widget_class->expose_event = m3_nav_rail_expose;

  nav_rail_signals[NAV_RAIL_SIGNAL_CHANGED] =
    g_signal_new ("changed",
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (M3NavigationRailClass, changed),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__INT,
                  G_TYPE_NONE, 1, G_TYPE_INT);
}

static void
m3_nav_rail_init (M3NavigationRail *self)
{
  self->items = g_ptr_array_new_with_free_func (nav_item_free);
  self->active = 0;
  self->hover_index = -1;
  self->extended = FALSE;
  self->fab = NULL;
  self->header = NULL;

  m3_widget_init_visual (GTK_WIDGET (self));

  self->inter = g_new0 (M3Interaction, 1);
  m3_interaction_init (self->inter, GTK_WIDGET (self));
  m3_interaction_add_events (self->inter);

  g_signal_connect (self, "button-press-event", G_CALLBACK (m3_nav_rail_press), self);
  g_signal_connect (self, "motion-notify-event", G_CALLBACK (m3_nav_rail_motion), self);
  g_signal_connect (self, "leave-notify-event", G_CALLBACK (m3_nav_rail_leave), self);

  m3_theme_follow (GTK_WIDGET (self));

  g_signal_connect (self, "destroy", G_CALLBACK (m3_nav_rail_on_destroy), NULL);

  gtk_widget_set_size_request (GTK_WIDGET (self), RAIL_WIDTH, 400);
}

static void
m3_nav_rail_finalize (GObject *object)
{
  M3NavigationRail *self = M3_NAV_RAIL (object);

  g_ptr_array_free (self->items, TRUE);

  G_OBJECT_CLASS (m3_nav_rail_parent_class)->finalize (object);
}

M3NavigationRail *
m3_nav_rail_new (void)
{
  return g_object_new (M3_TYPE_NAV_RAIL, NULL);
}

void
m3_nav_rail_add_item (M3NavigationRail *self, const gchar *icon, const gchar *label)
{
  M3NavItem *item;

  g_return_if_fail (M3_IS_NAV_RAIL (self));

  item = g_new0 (M3NavItem, 1);
  item->icon = g_strdup (icon);
  item->label = g_strdup (label);

  g_ptr_array_add (self->items, item);
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

void
m3_nav_rail_set_active (M3NavigationRail *self, gint index)
{
  g_return_if_fail (M3_IS_NAV_RAIL (self));

  nav_rail_change (self, index);
}

gint
m3_nav_rail_get_active (M3NavigationRail *self)
{
  g_return_val_if_fail (M3_IS_NAV_RAIL (self), 0);
  return self->active;
}

void
m3_nav_rail_set_extended (M3NavigationRail *self, gboolean extended)
{
  g_return_if_fail (M3_IS_NAV_RAIL (self));

  self->extended = extended;
  gtk_widget_set_size_request (GTK_WIDGET (self),
                               extended ? RAIL_EXTENDED_WIDTH : RAIL_WIDTH, -1);
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

void
m3_nav_rail_set_fab (M3NavigationRail *self, GtkWidget *fab)
{
  g_return_if_fail (M3_IS_NAV_RAIL (self));

  if (self->fab == fab)
    return;

  if (self->fab) {
    gtk_container_remove (GTK_CONTAINER (self), self->fab);
    self->fab = NULL;
  }

  if (fab) {
    gtk_container_add (GTK_CONTAINER (self), fab);
    self->fab = fab;
  }

  gtk_widget_queue_resize (GTK_WIDGET (self));
}

static void
m3_nav_rail_size_request (GtkWidget *widget, GtkRequisition *requisition)
{
  M3NavigationRail *self = M3_NAV_RAIL (widget);
  gint width = self->extended ? RAIL_EXTENDED_WIDTH : RAIL_WIDTH;
  gint height = RAIL_TOP * 2;

  if (self->fab)
    height += 56 + 12;
  else
    height += 56;

  height += (gint) self->items->len * RAIL_ITEM_H;

  requisition->width = width;
  requisition->height = height;
}

static void
m3_nav_rail_size_allocate (GtkWidget *widget, GtkAllocation *allocation)
{
  M3NavigationRail *self = M3_NAV_RAIL (widget);

  widget->allocation = *allocation;

  if (self->fab) {
    GtkAllocation child;
    gint top = RAIL_TOP;

    child.x = allocation->x + (allocation->width - 56) / 2;
    child.y = allocation->y + top;
    child.width = 56;
    child.height = 56;

    gtk_widget_size_allocate (self->fab, &child);
  }
}

static gint
nav_rail_item_top (M3NavigationRail *self, gint index)
{
  gint top = RAIL_TOP + (self->fab ? 56 + 12 : 56);

  return top + index * RAIL_ITEM_H;
}

static gboolean
m3_nav_rail_expose (GtkWidget *widget, GdkEventExpose *event)
{
  M3NavigationRail *self = M3_NAV_RAIL (widget);
  cairo_t *cr;
  gint w = widget->allocation.width;
  gint h = widget->allocation.height;
  gint n = (gint) self->items->len;

  cr = m3_widget_cairo (widget, event);

  m3_canvas_fill_rounded (cr, m3c (M3_COLOR_SURFACE), 0, 0, w, h, 0);

  for (gint i = 0; i < n; i++) {
    M3NavItem *item = g_ptr_array_index (self->items, i);
    gint top = nav_rail_item_top (self, i);
    gboolean active = i == self->active;
    M3Color icon_color = active ? m3c (M3_COLOR_ON_SECONDARY_CONTAINER)
                                : m3c (M3_COLOR_ON_SURFACE_VARIANT);
    M3Color label_color = active ? m3c (M3_COLOR_ON_SURFACE)
                                 : m3c (M3_COLOR_ON_SURFACE_VARIANT);

    if (i == self->hover_index) {
      M3Color layer = m3c (M3_COLOR_ON_SURFACE);
      cairo_set_source_rgba (cr, layer.r, layer.g, layer.b, M3_STATE_HOVER);
      cairo_rectangle (cr, 0, top, w, RAIL_ITEM_H);
      cairo_fill (cr);
    }

    if (self->extended) {
      if (active)
        m3_canvas_fill_rounded (cr, m3c (M3_COLOR_SECONDARY_CONTAINER),
                                12, top + 12, 56, 32, 16);

      if (item->icon)
        m3_canvas_icon (cr, item->icon, 24, icon_color, 28, top + 16);

      if (item->label)
        m3_canvas_text (cr, item->label, m3f (M3_TYPE_LABEL_LARGE), label_color,
                        76, top, w - 84, RAIL_ITEM_H, PANGO_ALIGN_LEFT);
    } else {
      if (active)
        m3_canvas_fill_rounded (cr, m3c (M3_COLOR_SECONDARY_CONTAINER),
                                (w - 56) / 2.0, top + 4, 56, 32, 16);

      if (item->icon)
        m3_canvas_icon (cr, item->icon, 24, icon_color,
                        (w - 24) / 2.0, top + 8);

      if (item->label)
        m3_canvas_text (cr, item->label, m3f (M3_TYPE_LABEL_MEDIUM), label_color,
                        0, top + 36, w, 16, PANGO_ALIGN_CENTER);
    }
  }

  cairo_destroy (cr);

  return GTK_WIDGET_CLASS (m3_nav_rail_parent_class)->expose_event (widget, event);

}

static gint
nav_rail_index_at (M3NavigationRail *self, gdouble y)
{
  gint n = (gint) self->items->len;
  gint top = RAIL_TOP + (self->fab ? 56 + 12 : 56);

  if (n == 0 || y < top)
    return -1;

  gint index = (gint) ((y - top) / RAIL_ITEM_H);

  return index < n ? index : -1;
}

static gboolean
m3_nav_rail_press (GtkWidget *widget, GdkEventButton *event, gpointer data)
{
  M3NavigationRail *self = M3_NAV_RAIL (widget);
  gint index;

  if (event->button != 1)
    return FALSE;

  index = nav_rail_index_at (self, event->y);
  if (index >= 0)
    nav_rail_change (self, index);

  return TRUE;
}

static gboolean
m3_nav_rail_motion (GtkWidget *widget, GdkEventMotion *event, gpointer data)
{
  M3NavigationRail *self = M3_NAV_RAIL (widget);
  gint index = nav_rail_index_at (self, event->y);

  if (index != self->hover_index) {
    self->hover_index = index;
    gtk_widget_queue_draw (widget);
  }

  return FALSE;
}

static gboolean
m3_nav_rail_leave (GtkWidget *widget, GdkEventCrossing *event, gpointer data)
{
  M3NavigationRail *self = M3_NAV_RAIL (widget);

  if (self->hover_index != -1) {
    self->hover_index = -1;
    gtk_widget_queue_draw (widget);
  }

  return FALSE;
}

/* ====================================================================== */
/* M3List                                                                 */
/* ====================================================================== */

static void m3_list_class_init (M3ListClass *klass);
static void m3_list_init (M3List *self);
static void m3_list_finalize (GObject *object);

G_DEFINE_TYPE (M3List, m3_list, GTK_TYPE_VBOX)

static void
m3_list_class_init (M3ListClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->finalize = m3_list_finalize;
}

static void
m3_list_init (M3List *self)
{
  self->dividers = TRUE;
  self->items = NULL;

  m3_theme_follow (GTK_WIDGET (self));
}

static void
m3_list_finalize (GObject *object)
{
  M3List *self = M3_LIST (object);

  g_list_free (self->items);

  G_OBJECT_CLASS (m3_list_parent_class)->finalize (object);
}

M3List *
m3_list_new (void)
{
  return g_object_new (M3_TYPE_LIST, NULL);
}

void
m3_list_add (M3List *self, GtkWidget *item)
{
  g_return_if_fail (M3_IS_LIST (self));

  if (!self->items && M3_IS_LIST_ITEM (item))
    m3_list_item_set_divider (M3_LIST_ITEM (item), self->dividers);

  gtk_box_pack_start (GTK_BOX (self), item, FALSE, FALSE, 0);
  self->items = g_list_append (self->items, item);
}

void
m3_list_set_dividers (M3List *self, gboolean dividers)
{
  g_return_if_fail (M3_IS_LIST (self));

  self->dividers = dividers;
}

void
m3_list_clear (M3List *self)
{
  GList *l;

  g_return_if_fail (M3_IS_LIST (self));

  for (l = self->items; l != NULL; l = l->next)
    gtk_widget_destroy (GTK_WIDGET (l->data));

  g_list_free (self->items);
  self->items = NULL;
}

/* ====================================================================== */
/* M3ListItem                                                             */
/* ====================================================================== */

enum {
  LIST_ITEM_SIGNAL_CLICKED,
  LIST_ITEM_SIGNAL_LAST
};

static guint list_item_signals[LIST_ITEM_SIGNAL_LAST] = { 0 };

static void m3_list_item_class_init (M3ListItemClass *klass);
static void m3_list_item_init (M3ListItem *self);
static void m3_list_item_finalize (GObject *object);
static void m3_list_item_size_request (GtkWidget *widget, GtkRequisition *requisition);
static gboolean m3_list_item_expose (GtkWidget *widget, GdkEventExpose *event);

G_DEFINE_TYPE (M3ListItem, m3_list_item, GTK_TYPE_WIDGET)

static void
list_item_activate (gpointer data)
{
  M3ListItem *self = M3_LIST_ITEM (data);

  if (m3_widget_enabled (GTK_WIDGET (self)))
    g_signal_emit (self, list_item_signals[LIST_ITEM_SIGNAL_CLICKED], 0);
}

static void
m3_list_item_on_destroy (GtkObject *object, gpointer data)
{
  M3ListItem *self = M3_LIST_ITEM (object);

  m3_theme_unfollow (GTK_WIDGET (self));
  if (self->inter) {
    m3_interaction_destroy (self->inter);
    g_free (self->inter);
    self->inter = NULL;
  }
}

static void
m3_list_item_class_init (M3ListItemClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->finalize = m3_list_item_finalize;
  widget_class->size_request = m3_list_item_size_request;
  widget_class->expose_event = m3_list_item_expose;

  list_item_signals[LIST_ITEM_SIGNAL_CLICKED] =
    g_signal_new ("clicked",
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (M3ListItemClass, clicked),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__VOID,
                  G_TYPE_NONE, 0);
}

static void
m3_list_item_init (M3ListItem *self)
{
  self->headline = NULL;
  self->supporting = NULL;
  self->leading_icon = NULL;
  self->avatar_text = NULL;
  self->trailing_text = NULL;
  self->trailing_icon = NULL;
  self->clickable = TRUE;
  self->divider = TRUE;

  m3_widget_init_visual (GTK_WIDGET (self));

  self->inter = g_new0 (M3Interaction, 1);
  m3_interaction_init (self->inter, GTK_WIDGET (self));
  m3_interaction_add_events (self->inter);
  m3_interaction_bind_click (self->inter, list_item_activate, self);

  m3_theme_follow (GTK_WIDGET (self));

  g_signal_connect (self, "destroy", G_CALLBACK (m3_list_item_on_destroy), NULL);
}

static void
m3_list_item_finalize (GObject *object)
{
  M3ListItem *self = M3_LIST_ITEM (object);

  g_free (self->headline);
  g_free (self->supporting);
  g_free (self->leading_icon);
  g_free (self->avatar_text);
  g_free (self->trailing_text);
  g_free (self->trailing_icon);

  G_OBJECT_CLASS (m3_list_item_parent_class)->finalize (object);
}

M3ListItem *
m3_list_item_new (const gchar *headline, const gchar *supporting)
{
  M3ListItem *self = g_object_new (M3_TYPE_LIST_ITEM, NULL);

  m3_list_item_set_headline (self, headline);
  m3_list_item_set_supporting (self, supporting);

  return self;
}

void
m3_list_item_set_headline (M3ListItem *self, const gchar *headline)
{
  g_return_if_fail (M3_IS_LIST_ITEM (self));

  g_free (self->headline);
  self->headline = g_strdup (headline);
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

void
m3_list_item_set_supporting (M3ListItem *self, const gchar *supporting)
{
  g_return_if_fail (M3_IS_LIST_ITEM (self));

  g_free (self->supporting);
  self->supporting = g_strdup (supporting);
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

void
m3_list_item_set_leading_icon (M3ListItem *self, const gchar *icon)
{
  g_return_if_fail (M3_IS_LIST_ITEM (self));

  g_free (self->leading_icon);
  self->leading_icon = g_strdup (icon);
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

void
m3_list_item_set_avatar_text (M3ListItem *self, const gchar *text)
{
  g_return_if_fail (M3_IS_LIST_ITEM (self));

  g_free (self->avatar_text);
  self->avatar_text = g_strdup (text);
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

void
m3_list_item_set_trailing_text (M3ListItem *self, const gchar *text)
{
  g_return_if_fail (M3_IS_LIST_ITEM (self));

  g_free (self->trailing_text);
  self->trailing_text = g_strdup (text);
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

void
m3_list_item_set_trailing_icon (M3ListItem *self, const gchar *icon)
{
  g_return_if_fail (M3_IS_LIST_ITEM (self));

  g_free (self->trailing_icon);
  self->trailing_icon = g_strdup (icon);
  gtk_widget_queue_resize (GTK_WIDGET (self));
}

void
m3_list_item_set_clickable (M3ListItem *self, gboolean clickable)
{
  g_return_if_fail (M3_IS_LIST_ITEM (self));

  self->clickable = clickable;
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

void
m3_list_item_set_divider (M3ListItem *self, gboolean divider)
{
  g_return_if_fail (M3_IS_LIST_ITEM (self));

  self->divider = divider;
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

static void
m3_list_item_size_request (GtkWidget *widget, GtkRequisition *requisition)
{
  M3ListItem *self = M3_LIST_ITEM (widget);
  gint height = self->supporting ? 72 : 56;
  gint width = 16;

  if (self->avatar_text)
    width += 40 + 16;
  else if (self->leading_icon)
    width += 24 + 16;

  if (self->headline)
    width += (gint) ceil (m3_canvas_text_width (self->headline,
                                                m3f (M3_TYPE_BODY_LARGE)));
  if (self->supporting) {
    gdouble sw = m3_canvas_text_width (self->supporting, m3f (M3_TYPE_BODY_MEDIUM));
    width = MAX (width, (gint) ceil (sw) + 16);
  }

  if (self->trailing_text)
    width += (gint) ceil (m3_canvas_text_width (self->trailing_text,
                                                m3f (M3_TYPE_LABEL_SMALL))) + 32;
  else if (self->trailing_icon)
    width += 24 + 32;

  requisition->width = MAX (width + 48, 200);
  requisition->height = height;
}

static gboolean
m3_list_item_expose (GtkWidget *widget, GdkEventExpose *event)
{
  M3ListItem *self = M3_LIST_ITEM (widget);
  cairo_t *cr;
  gint w = widget->allocation.width;
  gint h = widget->allocation.height;
  gboolean enabled = m3_widget_enabled (widget);
  gint x = 16;
  gint text_right = 16;
  gint text_y, text_h;
  gboolean has_leading = self->avatar_text || self->leading_icon;

  cr = m3_widget_cairo (widget, event);

  if (self->clickable && enabled) {
    M3Color state = m3c (M3_COLOR_ON_SURFACE);
    m3_interaction_draw_state (self->inter, cr, 0, 0, w, h, 0, state);
    m3_interaction_draw_ripple (self->inter, cr, 0, 0, w, h, 0, state);
  }

  if (has_leading) {
    if (self->avatar_text) {
      M3Color av = m3c (M3_COLOR_PRIMARY);
      cairo_set_source_rgba (cr, av.r, av.g, av.b, av.a);
      cairo_arc (cr, x + 20, h / 2.0, 20, 0, 2 * M_PI);
      cairo_fill (cr);
      m3_canvas_text (cr, self->avatar_text, m3f (M3_TYPE_TITLE_MEDIUM),
                      m3c (M3_COLOR_ON_PRIMARY), x, 0, 40, h, PANGO_ALIGN_CENTER);
      x += 56;
    } else {
      m3_canvas_icon (cr, self->leading_icon, 24,
                      enabled ? m3c (M3_COLOR_ON_SURFACE_VARIANT)
                              : m3c_a (M3_COLOR_ON_SURFACE, 0.38),
                      x, (h - 24) / 2.0);
      x += 40;
    }
  }

  /* trailing */
  if (self->trailing_icon) {
    m3_canvas_icon (cr, self->trailing_icon, 24,
                    enabled ? m3c (M3_COLOR_ON_SURFACE_VARIANT)
                            : m3c_a (M3_COLOR_ON_SURFACE, 0.38),
                    w - 16 - 24, (h - 24) / 2.0);
    text_right = 16 + 24 + 16;
  } else if (self->trailing_text) {
    gdouble tw = m3_canvas_text_width (self->trailing_text, m3f (M3_TYPE_LABEL_SMALL));
    m3_canvas_text (cr, self->trailing_text, m3f (M3_TYPE_LABEL_SMALL),
                    enabled ? m3c (M3_COLOR_ON_SURFACE_VARIANT)
                            : m3c_a (M3_COLOR_ON_SURFACE, 0.38),
                    w - 16 - tw - 4, 0, tw + 4, h, PANGO_ALIGN_RIGHT);
    text_right = 16 + (gint) tw + 16;
  }

  if (self->supporting) {
    text_y = 16;
    text_h = 24;
  } else {
    text_y = 0;
    text_h = h;
  }

  if (self->headline)
    m3_canvas_text (cr, self->headline, m3f (M3_TYPE_BODY_LARGE),
                    enabled ? m3c (M3_COLOR_ON_SURFACE)
                            : m3c_a (M3_COLOR_ON_SURFACE, 0.38),
                    x, text_y, w - x - text_right, text_h, PANGO_ALIGN_LEFT);

  if (self->supporting)
    m3_canvas_text (cr, self->supporting, m3f (M3_TYPE_BODY_MEDIUM),
                    enabled ? m3c (M3_COLOR_ON_SURFACE_VARIANT)
                            : m3c_a (M3_COLOR_ON_SURFACE, 0.38),
                    x, 40, w - x - text_right, 20, PANGO_ALIGN_LEFT);

  if (self->divider) {
    M3Color d = m3c (M3_COLOR_OUTLINE_VARIANT);
    cairo_set_source_rgba (cr, d.r, d.g, d.b, d.a);
    cairo_rectangle (cr, 16, h - 1, w - 32, 1);
    cairo_fill (cr);
  }

  if (self->clickable && self->inter->focused && enabled)
    m3_draw_focus_ring (cr, 1, 1, w - 2, h - 2, 2);

  cairo_destroy (cr);
  return FALSE;
}
