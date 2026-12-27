/*
 * m3-entry.h - filled / outlined Material 3 text field.
 *
 * The widget is a GtkBin hosting a real GtkEntry, so selection, clipboard,
 * IME and accessibility keep working; the M3 chrome (floating label,
 * supporting text, error state, leading/trailing icons) is drawn around it.
 */

#ifndef M3_ENTRY_H
#define M3_ENTRY_H

#include <gtk/gtk.h>

#include "m3-interaction.h"

G_BEGIN_DECLS

#define M3_TYPE_ENTRY            (m3_entry_get_type ())
#define M3_ENTRY(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), M3_TYPE_ENTRY, M3Entry))
#define M3_IS_ENTRY(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), M3_TYPE_ENTRY))
#define M3_ENTRY_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), M3_TYPE_ENTRY, M3EntryClass))

typedef struct _M3Entry      M3Entry;
typedef struct _M3EntryClass M3EntryClass;

typedef enum {
  M3_ENTRY_FILLED,
  M3_ENTRY_OUTLINED
} M3EntryVariant;

struct _M3Entry {
  GtkBin parent_instance;

  M3EntryVariant variant;
  gchar         *label;
  gchar         *supporting_text;
  gchar         *leading_icon;
  gchar         *trailing_icon;
  gboolean       error;
  gboolean       show_counter;
  gboolean       password;

  GtkWidget     *entry;      /* GtkEntry */

  M3Anim         float_anim; /* label float 0..1 */
  gfloat         float_progress;
  gboolean       hovering;
  guint          anim_ticker;
};

struct _M3EntryClass {
  GtkBinClass parent_class;

  void (*changed)  (M3Entry *entry);
  void (*activate) (M3Entry *entry);
};

GType      m3_entry_get_type            (void) G_GNUC_CONST;
M3Entry   *m3_entry_new                 (const gchar *label);
void       m3_entry_set_label           (M3Entry *entry, const gchar *label);
const gchar *m3_entry_get_label         (M3Entry *entry);
void       m3_entry_set_text            (M3Entry *entry, const gchar *text);
const gchar *m3_entry_get_text          (M3Entry *entry);
void       m3_entry_set_variant         (M3Entry *entry, M3EntryVariant variant);
M3EntryVariant m3_entry_get_variant     (M3Entry *entry);
void       m3_entry_set_supporting_text (M3Entry *entry, const gchar *text);
void       m3_entry_set_error           (M3Entry *entry, gboolean error);
gboolean   m3_entry_get_error           (M3Entry *entry);
void       m3_entry_set_leading_icon    (M3Entry *entry, const gchar *icon_name);
void       m3_entry_set_trailing_icon   (M3Entry *entry, const gchar *icon_name);
void       m3_entry_set_password        (M3Entry *entry, gboolean password);
void       m3_entry_set_max_length      (M3Entry *entry, gint max_length);
void       m3_entry_set_show_counter    (M3Entry *entry, gboolean show);
GtkWidget *m3_entry_get_entry           (M3Entry *entry);

G_END_DECLS

#endif /* M3_ENTRY_H */
