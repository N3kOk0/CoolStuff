/*
 * m3-navigation.h - app bar, tabs, navigation bar/rail and lists.
 */

#ifndef M3_NAVIGATION_H
#define M3_NAVIGATION_H

#include <gtk/gtk.h>

#include "m3-interaction.h"

G_BEGIN_DECLS

/* == M3AppBar ========================================================== */

#define M3_TYPE_APP_BAR            (m3_app_bar_get_type ())
#define M3_APP_BAR(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), M3_TYPE_APP_BAR, M3AppBar))
#define M3_IS_APP_BAR(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), M3_TYPE_APP_BAR))
#define M3_APP_BAR_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), M3_TYPE_APP_BAR, M3AppBarClass))

typedef struct _M3AppBar      M3AppBar;
typedef struct _M3AppBarClass M3AppBarClass;

struct _M3AppBar {
  GtkBin parent_instance;

  gchar    *title;
  gchar    *leading_icon;
  gboolean  center_title;
  gint      height;

  GtkWidget *actions;      /* GtkHBox with packed widgets */
  struct _M3Interaction *leading_inter;
};

struct _M3AppBarClass {
  GtkBinClass parent_class;

  void (*leading_clicked) (M3AppBar *bar);
};

GType    m3_app_bar_get_type        (void) G_GNUC_CONST;
M3AppBar *m3_app_bar_new            (const gchar *title);
void     m3_app_bar_set_title       (M3AppBar *bar, const gchar *title);
void     m3_app_bar_set_leading_icon (M3AppBar *bar, const gchar *icon_name);
void     m3_app_bar_set_center_title (M3AppBar *bar, gboolean center);
void     m3_app_bar_pack_end        (M3AppBar *bar, GtkWidget *widget);

/* == M3Tabs ============================================================ */

#define M3_TYPE_TABS            (m3_tabs_get_type ())
#define M3_TABS(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), M3_TYPE_TABS, M3Tabs))
#define M3_IS_TABS(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), M3_TYPE_TABS))
#define M3_TABS_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), M3_TYPE_TABS, M3TabsClass))

typedef struct _M3Tabs      M3Tabs;
typedef struct _M3TabsClass M3TabsClass;

struct _M3Tabs {
  GtkWidget parent_instance;

  GPtrArray *labels;      /* gchar* */
  gint       active;
  gint       hover_index;

  struct _M3Interaction *inter;
};

struct _M3TabsClass {
  GtkWidgetClass parent_class;

  void (*changed) (M3Tabs *tabs, gint index);
};

GType   m3_tabs_get_type        (void) G_GNUC_CONST;
M3Tabs *m3_tabs_new             (void);
void    m3_tabs_append          (M3Tabs *tabs, const gchar *label);
void    m3_tabs_set_active      (M3Tabs *tabs, gint index);
gint    m3_tabs_get_active      (M3Tabs *tabs);
gint    m3_tabs_get_count       (M3Tabs *tabs);

/* == M3NavigationBar =================================================== */

#define M3_TYPE_NAV_BAR            (m3_nav_bar_get_type ())
#define M3_NAV_BAR(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), M3_TYPE_NAV_BAR, M3NavigationBar))
#define M3_IS_NAV_BAR(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), M3_TYPE_NAV_BAR))
#define M3_NAV_BAR_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), M3_TYPE_NAV_BAR, M3NavigationBarClass))

typedef struct _M3NavigationBar      M3NavigationBar;
typedef struct _M3NavigationBarClass M3NavigationBarClass;

typedef struct {
  gchar *icon;
  gchar *label;
} M3NavItem;

struct _M3NavigationBar {
  GtkWidget parent_instance;

  GPtrArray *items;     /* M3NavItem* */
  gint       active;
  gint       hover_index;

  struct _M3Interaction *inter;
};

struct _M3NavigationBarClass {
  GtkWidgetClass parent_class;

  void (*changed) (M3NavigationBar *bar, gint index);
};

GType             m3_nav_bar_get_type   (void) G_GNUC_CONST;
M3NavigationBar  *m3_nav_bar_new        (void);
void              m3_nav_bar_add_item   (M3NavigationBar *bar,
                                         const gchar *icon, const gchar *label);
void              m3_nav_bar_set_active (M3NavigationBar *bar, gint index);
gint              m3_nav_bar_get_active (M3NavigationBar *bar);
GtkWidget        *m3_nav_bar_get_widget (M3NavigationBar *bar);

/* == M3NavigationRail ================================================== */

#define M3_TYPE_NAV_RAIL            (m3_nav_rail_get_type ())
#define M3_NAV_RAIL(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), M3_TYPE_NAV_RAIL, M3NavigationRail))
#define M3_IS_NAV_RAIL(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), M3_TYPE_NAV_RAIL))
#define M3_NAV_RAIL_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), M3_TYPE_NAV_RAIL, M3NavigationRailClass))

typedef struct _M3NavigationRail      M3NavigationRail;
typedef struct _M3NavigationRailClass M3NavigationRailClass;

struct _M3NavigationRail {
  GtkBin parent_instance;

  GPtrArray *items;      /* M3NavItem* */
  gint       active;
  gint       hover_index;
  gboolean   extended;
  GtkWidget *fab;
  GtkWidget *header;

  struct _M3Interaction *inter;
};

struct _M3NavigationRailClass {
  GtkBinClass parent_class;

  void (*changed) (M3NavigationRail *rail, gint index);
};

GType             m3_nav_rail_get_type     (void) G_GNUC_CONST;
M3NavigationRail *m3_nav_rail_new          (void);
void              m3_nav_rail_add_item     (M3NavigationRail *rail,
                                            const gchar *icon, const gchar *label);
void              m3_nav_rail_set_active   (M3NavigationRail *rail, gint index);
gint              m3_nav_rail_get_active   (M3NavigationRail *rail);
void              m3_nav_rail_set_extended (M3NavigationRail *rail, gboolean extended);
void              m3_nav_rail_set_fab      (M3NavigationRail *rail, GtkWidget *fab);

/* == M3List / M3ListItem =============================================== */

#define M3_TYPE_LIST            (m3_list_get_type ())
#define M3_LIST(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), M3_TYPE_LIST, M3List))
#define M3_IS_LIST(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), M3_TYPE_LIST))
#define M3_LIST_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), M3_TYPE_LIST, M3ListClass))

typedef struct _M3List      M3List;
typedef struct _M3ListClass M3ListClass;

struct _M3List {
  GtkVBox parent_instance;
  gboolean dividers;
  GList   *items;
};

struct _M3ListClass {
  GtkVBoxClass parent_class;
};

GType    m3_list_get_type    (void) G_GNUC_CONST;
M3List  *m3_list_new         (void);
void     m3_list_add         (M3List *list, GtkWidget *item);
void     m3_list_set_dividers (M3List *list, gboolean dividers);
void     m3_list_clear       (M3List *list);

#define M3_TYPE_LIST_ITEM            (m3_list_item_get_type ())
#define M3_LIST_ITEM(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), M3_TYPE_LIST_ITEM, M3ListItem))
#define M3_IS_LIST_ITEM(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), M3_TYPE_LIST_ITEM))
#define M3_LIST_ITEM_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), M3_TYPE_LIST_ITEM, M3ListItemClass))

typedef struct _M3ListItem      M3ListItem;
typedef struct _M3ListItemClass M3ListItemClass;

struct _M3ListItem {
  GtkWidget parent_instance;

  gchar    *headline;
  gchar    *supporting;
  gchar    *leading_icon;
  gchar    *avatar_text;
  gchar    *trailing_text;
  gchar    *trailing_icon;
  gboolean  clickable;
  gboolean  divider;

  struct _M3Interaction *inter;
};

struct _M3ListItemClass {
  GtkWidgetClass parent_class;

  void (*clicked) (M3ListItem *item);
};

GType       m3_list_item_get_type      (void) G_GNUC_CONST;
M3ListItem *m3_list_item_new           (const gchar *headline, const gchar *supporting);
void        m3_list_item_set_headline  (M3ListItem *item, const gchar *headline);
void        m3_list_item_set_supporting (M3ListItem *item, const gchar *supporting);
void        m3_list_item_set_leading_icon (M3ListItem *item, const gchar *icon);
void        m3_list_item_set_avatar_text (M3ListItem *item, const gchar *text);
void        m3_list_item_set_trailing_text (M3ListItem *item, const gchar *text);
void        m3_list_item_set_trailing_icon (M3ListItem *item, const gchar *icon);
void        m3_list_item_set_clickable (M3ListItem *item, gboolean clickable);
void        m3_list_item_set_divider   (M3ListItem *item, gboolean divider);

G_END_DECLS

#endif /* M3_NAVIGATION_H */
