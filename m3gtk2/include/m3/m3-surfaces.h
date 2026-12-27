/*
 * m3-surfaces.h - cards, chips, dividers and badges.
 */

#ifndef M3_SURFACES_H
#define M3_SURFACES_H

#include <gtk/gtk.h>

G_BEGIN_DECLS

/* == M3Card ============================================================ */

#define M3_TYPE_CARD            (m3_card_get_type ())
#define M3_CARD(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), M3_TYPE_CARD, M3Card))
#define M3_IS_CARD(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), M3_TYPE_CARD))
#define M3_CARD_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), M3_TYPE_CARD, M3CardClass))

typedef struct _M3Card      M3Card;
typedef struct _M3CardClass M3CardClass;

typedef enum {
  M3_CARD_ELEVATED,
  M3_CARD_FILLED,
  M3_CARD_OUTLINED
} M3CardVariant;

struct _M3Card {
  GtkBin parent_instance;

  M3CardVariant variant;
  gint          padding;
  gboolean      clickable;

  struct _M3Interaction *inter;
};

struct _M3CardClass {
  GtkBinClass parent_class;

  void (*clicked) (M3Card *card);
};

GType   m3_card_get_type       (void) G_GNUC_CONST;
M3Card *m3_card_new            (void);
void    m3_card_set_variant    (M3Card *card, M3CardVariant variant);
void    m3_card_set_padding    (M3Card *card, gint padding);
void    m3_card_set_clickable  (M3Card *card, gboolean clickable);

/* == M3Chip ============================================================ */

#define M3_TYPE_CHIP            (m3_chip_get_type ())
#define M3_CHIP(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), M3_TYPE_CHIP, M3Chip))
#define M3_IS_CHIP(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), M3_TYPE_CHIP))
#define M3_CHIP_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), M3_TYPE_CHIP, M3ChipClass))

typedef struct _M3Chip      M3Chip;
typedef struct _M3ChipClass M3ChipClass;

typedef enum {
  M3_CHIP_ASSIST,
  M3_CHIP_FILTER,
  M3_CHIP_INPUT,
  M3_CHIP_SUGGESTION
} M3ChipVariant;

struct _M3Chip {
  GtkWidget parent_instance;

  gchar          *label;
  gchar          *icon_name;
  gchar          *avatar_text;
  M3ChipVariant   variant;
  gboolean        selected;
  gboolean        removable;
  gboolean        elevated;
  gboolean        close_armed;

  struct _M3Interaction *inter;
};

struct _M3ChipClass {
  GtkWidgetClass parent_class;

  void (*clicked)  (M3Chip *chip);
  void (*removed)  (M3Chip *chip);
  void (*toggled)  (M3Chip *chip);
};

GType   m3_chip_get_type         (void) G_GNUC_CONST;
M3Chip *m3_chip_new              (const gchar *label);
void    m3_chip_set_label        (M3Chip *chip, const gchar *label);
void    m3_chip_set_variant      (M3Chip *chip, M3ChipVariant variant);
void    m3_chip_set_icon         (M3Chip *chip, const gchar *icon_name);
void    m3_chip_set_avatar_text  (M3Chip *chip, const gchar *text);
void    m3_chip_set_selected     (M3Chip *chip, gboolean selected);
gboolean m3_chip_get_selected    (M3Chip *chip);
void    m3_chip_set_removable    (M3Chip *chip, gboolean removable);
void    m3_chip_set_elevated     (M3Chip *chip, gboolean elevated);

/* == M3Divider ========================================================= */

#define M3_TYPE_DIVIDER            (m3_divider_get_type ())
#define M3_DIVIDER(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), M3_TYPE_DIVIDER, M3Divider))
#define M3_IS_DIVIDER(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), M3_TYPE_DIVIDER))

typedef struct _M3Divider      M3Divider;
typedef struct _M3DividerClass M3DividerClass;

struct _M3Divider {
  GtkWidget parent_instance;
  gboolean vertical;
  gint     inset;
};

struct _M3DividerClass {
  GtkWidgetClass parent_class;
};

GType      m3_divider_get_type    (void) G_GNUC_CONST;
GtkWidget *m3_divider_new         (void);
void       m3_divider_set_vertical (M3Divider *divider, gboolean vertical);
void       m3_divider_set_inset   (M3Divider *divider, gint inset);

/* == M3Badge =========================================================== */

#define M3_TYPE_BADGE            (m3_badge_get_type ())
#define M3_BADGE(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), M3_TYPE_BADGE, M3Badge))
#define M3_IS_BADGE(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), M3_TYPE_BADGE))

typedef struct _M3Badge      M3Badge;
typedef struct _M3BadgeClass M3BadgeClass;

struct _M3Badge {
  GtkWidget parent_instance;
  gchar    *label;
};

struct _M3BadgeClass {
  GtkWidgetClass parent_class;
};

GType      m3_badge_get_type (void) G_GNUC_CONST;
GtkWidget *m3_badge_new      (const gchar *label);
void       m3_badge_set_label (M3Badge *badge, const gchar *label);

G_END_DECLS

#endif /* M3_SURFACES_H */
