/*
 * m3-feedback.h - modal dialogs and snackbars.
 */

#ifndef M3_FEEDBACK_H
#define M3_FEEDBACK_H

#include <gtk/gtk.h>

G_BEGIN_DECLS

/* == M3Dialog ========================================================== */

#define M3_TYPE_DIALOG            (m3_dialog_get_type ())
#define M3_DIALOG(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), M3_TYPE_DIALOG, M3Dialog))
#define M3_IS_DIALOG(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), M3_TYPE_DIALOG))
#define M3_DIALOG_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), M3_TYPE_DIALOG, M3DialogClass))

typedef struct _M3Dialog      M3Dialog;
typedef struct _M3DialogClass M3DialogClass;

typedef struct {
  gchar *label;
  gint   response_id;
  gboolean primary;
} M3DialogAction;

struct _M3Dialog {
  GtkWindow parent_instance;

  gchar     *title;
  gchar     *text;
  gchar     *icon_name;
  GArray    *actions;      /* M3DialogAction */
  gint       hover_action;
  gint       pressed_action;
  gint       response_id;
  gboolean   running;
  guint      close_timer;
};

struct _M3DialogClass {
  GtkWindowClass parent_class;

  void (*response) (M3Dialog *dialog, gint response_id);
};

GType     m3_dialog_get_type   (void) G_GNUC_CONST;
M3Dialog *m3_dialog_new        (const gchar *title, const gchar *text);
void      m3_dialog_set_icon   (M3Dialog *dialog, const gchar *icon_name);
void      m3_dialog_add_action (M3Dialog *dialog, const gchar *label, gint response_id);
void      m3_dialog_set_primary_action (M3Dialog *dialog, const gchar *label);
gint      m3_dialog_run        (M3Dialog *dialog, GtkWindow *parent);
void      m3_dialog_close      (M3Dialog *dialog);

/* == M3Snackbar ======================================================== */

#define M3_TYPE_SNACKBAR            (m3_snackbar_get_type ())
#define M3_SNACKBAR(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), M3_TYPE_SNACKBAR, M3Snackbar))
#define M3_IS_SNACKBAR(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), M3_TYPE_SNACKBAR))

typedef struct _M3Snackbar      M3Snackbar;
typedef struct _M3SnackbarClass M3SnackbarClass;

struct _M3Snackbar {
  GtkWindow parent_instance;

  gchar    *message;
  gchar    *action_label;
  GCallback action_cb;
  gpointer  action_data;

  gint      hover_action;
  gint      pressed_action;
  gboolean  action_hover;
  guint     hide_timer;
  GtkWidget *anchor;
};

struct _M3SnackbarClass {
  GtkWindowClass parent_class;
};

GType       m3_snackbar_get_type (void) G_GNUC_CONST;
M3Snackbar *m3_snackbar_new      (GtkWidget *anchor);
void        m3_snackbar_show     (M3Snackbar *snackbar,
                                  const gchar *message,
                                  const gchar *action_label,
                                  GCallback action_cb,
                                  gpointer action_data);
void        m3_snackbar_hide     (M3Snackbar *snackbar);

G_END_DECLS

#endif /* M3_FEEDBACK_H */
