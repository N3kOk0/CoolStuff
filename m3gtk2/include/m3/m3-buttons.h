/*
 * m3-buttons.h - common buttons, icon buttons and FABs.
 */

#ifndef M3_BUTTONS_H
#define M3_BUTTONS_H

#include <gtk/gtk.h>

G_BEGIN_DECLS

/* == M3Button ========================================================== */

#define M3_TYPE_BUTTON            (m3_button_get_type ())
#define M3_BUTTON(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), M3_TYPE_BUTTON, M3Button))
#define M3_IS_BUTTON(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), M3_TYPE_BUTTON))
#define M3_BUTTON_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), M3_TYPE_BUTTON, M3ButtonClass))

typedef struct _M3Button      M3Button;
typedef struct _M3ButtonClass M3ButtonClass;

typedef enum {
  M3_BUTTON_FILLED,
  M3_BUTTON_TONAL,
  M3_BUTTON_ELEVATED,
  M3_BUTTON_OUTLINED,
  M3_BUTTON_TEXT
} M3ButtonVariant;

struct _M3Button {
  GtkWidget parent_instance;

  gchar           *label;
  gchar           *icon_name;
  M3ButtonVariant  variant;
  gboolean         compact;
  gboolean         toggle_mode;
  gboolean         active;

  PangoLayout     *layout;      /* cached label layout */
  gint             layout_width;

  struct _M3Interaction *inter; /* M3Interaction */
};

struct _M3ButtonClass {
  GtkWidgetClass parent_class;

  void (*clicked) (M3Button *button);
  void (*toggled) (M3Button *button);
};

GType           m3_button_get_type        (void) G_GNUC_CONST;
M3Button       *m3_button_new             (const gchar *label);
M3Button       *m3_button_new_with_icon   (const gchar *icon_name, const gchar *label);
void            m3_button_set_label       (M3Button *button, const gchar *label);
const gchar    *m3_button_get_label       (M3Button *button);
void            m3_button_set_icon        (M3Button *button, const gchar *icon_name);
void            m3_button_set_variant     (M3Button *button, M3ButtonVariant variant);
M3ButtonVariant m3_button_get_variant     (M3Button *button);
void            m3_button_set_compact     (M3Button *button, gboolean compact);
void            m3_button_set_toggle_mode (M3Button *button, gboolean toggle_mode);
void            m3_button_set_active      (M3Button *button, gboolean active);
gboolean        m3_button_get_active      (M3Button *button);

/* == M3IconButton ====================================================== */

#define M3_TYPE_ICON_BUTTON            (m3_icon_button_get_type ())
#define M3_ICON_BUTTON(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), M3_TYPE_ICON_BUTTON, M3IconButton))
#define M3_IS_ICON_BUTTON(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), M3_TYPE_ICON_BUTTON))
#define M3_ICON_BUTTON_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), M3_TYPE_ICON_BUTTON, M3IconButtonClass))

typedef struct _M3IconButton      M3IconButton;
typedef struct _M3IconButtonClass M3IconButtonClass;

typedef enum {
  M3_ICON_BUTTON_STANDARD,
  M3_ICON_BUTTON_FILLED,
  M3_ICON_BUTTON_TONAL,
  M3_ICON_BUTTON_OUTLINED
} M3IconButtonVariant;

struct _M3IconButton {
  GtkWidget parent_instance;

  gchar              *icon_name;
  M3IconButtonVariant variant;
  gboolean            toggle_mode;
  gboolean            active;
  gint                size;

  struct _M3Interaction *inter;
};

struct _M3IconButtonClass {
  GtkWidgetClass parent_class;

  void (*clicked) (M3IconButton *button);
  void (*toggled) (M3IconButton *button);
};

GType         m3_icon_button_get_type    (void) G_GNUC_CONST;
M3IconButton *m3_icon_button_new         (const gchar *icon_name);
void          m3_icon_button_set_icon    (M3IconButton *button, const gchar *icon_name);
void          m3_icon_button_set_variant (M3IconButton *button, M3IconButtonVariant variant);
void          m3_icon_button_set_toggle_mode (M3IconButton *button, gboolean toggle_mode);
void          m3_icon_button_set_active  (M3IconButton *button, gboolean active);
gboolean      m3_icon_button_get_active  (M3IconButton *button);
void          m3_icon_button_set_size    (M3IconButton *button, gint size);

/* == M3Fab ============================================================= */

#define M3_TYPE_FAB            (m3_fab_get_type ())
#define M3_FAB(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), M3_TYPE_FAB, M3Fab))
#define M3_IS_FAB(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), M3_TYPE_FAB))
#define M3_FAB_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), M3_TYPE_FAB, M3FabClass))

typedef struct _M3Fab      M3Fab;
typedef struct _M3FabClass M3FabClass;

typedef enum {
  M3_FAB_SMALL,
  M3_FAB_REGULAR,
  M3_FAB_LARGE,
  M3_FAB_EXTENDED
} M3FabSize;

typedef enum {
  M3_FAB_PRIMARY,
  M3_FAB_SECONDARY,
  M3_FAB_TERTIARY,
  M3_FAB_SURFACE
} M3FabVariant;

struct _M3Fab {
  GtkWidget parent_instance;

  gchar      *icon_name;
  gchar      *label;
  M3FabSize   size;
  M3FabVariant variant;
  gboolean    lowered;

  struct _M3Interaction *inter;
};

struct _M3FabClass {
  GtkWidgetClass parent_class;

  void (*clicked) (M3Fab *fab);
};

GType   m3_fab_get_type     (void) G_GNUC_CONST;
M3Fab  *m3_fab_new          (const gchar *icon_name);
M3Fab  *m3_fab_new_extended (const gchar *icon_name, const gchar *label);
void    m3_fab_set_size     (M3Fab *fab, M3FabSize size);
void    m3_fab_set_variant  (M3Fab *fab, M3FabVariant variant);
void    m3_fab_set_label    (M3Fab *fab, const gchar *label);
void    m3_fab_set_icon     (M3Fab *fab, const gchar *icon_name);
void    m3_fab_set_lowered  (M3Fab *fab, gboolean lowered);

G_END_DECLS

#endif /* M3_BUTTONS_H */
