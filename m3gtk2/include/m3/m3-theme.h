/*
 * m3-theme.h - Material 3 design tokens for GTK2
 *
 * A theme owns a colour scheme (generated from one seed colour), the type
 * scale and the shape/motion tokens.  A process-wide default theme is
 * available through m3_theme_get_default(); every m3 widget paints with it
 * and repaints automatically when it changes.
 */

#ifndef M3_THEME_H
#define M3_THEME_H

#include <gtk/gtk.h>
#include <pango/pango.h>

#include "m3-color.h"

G_BEGIN_DECLS

#define M3_TYPE_THEME            (m3_theme_get_type ())
#define M3_THEME(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), M3_TYPE_THEME, M3Theme))
#define M3_IS_THEME(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), M3_TYPE_THEME))
#define M3_THEME_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), M3_TYPE_THEME, M3ThemeClass))
#define M3_IS_THEME_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), M3_TYPE_THEME))

typedef struct _M3Theme      M3Theme;
typedef struct _M3ThemeClass M3ThemeClass;

typedef enum {
  M3_SCHEME_LIGHT,
  M3_SCHEME_DARK
} M3Scheme;

/* Material 3 colour roles ------------------------------------------------ */

typedef enum {
  M3_COLOR_PRIMARY,
  M3_COLOR_ON_PRIMARY,
  M3_COLOR_PRIMARY_CONTAINER,
  M3_COLOR_ON_PRIMARY_CONTAINER,
  M3_COLOR_SECONDARY,
  M3_COLOR_ON_SECONDARY,
  M3_COLOR_SECONDARY_CONTAINER,
  M3_COLOR_ON_SECONDARY_CONTAINER,
  M3_COLOR_TERTIARY,
  M3_COLOR_ON_TERTIARY,
  M3_COLOR_TERTIARY_CONTAINER,
  M3_COLOR_ON_TERTIARY_CONTAINER,
  M3_COLOR_ERROR,
  M3_COLOR_ON_ERROR,
  M3_COLOR_ERROR_CONTAINER,
  M3_COLOR_ON_ERROR_CONTAINER,
  M3_COLOR_SURFACE,
  M3_COLOR_ON_SURFACE,
  M3_COLOR_SURFACE_VARIANT,
  M3_COLOR_ON_SURFACE_VARIANT,
  M3_COLOR_SURFACE_DIM,
  M3_COLOR_SURFACE_BRIGHT,
  M3_COLOR_SURFACE_CONTAINER_LOWEST,
  M3_COLOR_SURFACE_CONTAINER_LOW,
  M3_COLOR_SURFACE_CONTAINER,
  M3_COLOR_SURFACE_CONTAINER_HIGH,
  M3_COLOR_SURFACE_CONTAINER_HIGHEST,
  M3_COLOR_OUTLINE,
  M3_COLOR_OUTLINE_VARIANT,
  M3_COLOR_INVERSE_SURFACE,
  M3_COLOR_INVERSE_ON_SURFACE,
  M3_COLOR_INVERSE_PRIMARY,
  M3_COLOR_SHADOW,
  M3_COLOR_SCRIM,
  M3_COLOR_COUNT
} M3ColorRole;

/* Material 3 type scale -------------------------------------------------- */

typedef enum {
  M3_TYPE_DISPLAY_LARGE,
  M3_TYPE_DISPLAY_MEDIUM,
  M3_TYPE_DISPLAY_SMALL,
  M3_TYPE_HEADLINE_LARGE,
  M3_TYPE_HEADLINE_MEDIUM,
  M3_TYPE_HEADLINE_SMALL,
  M3_TYPE_TITLE_LARGE,
  M3_TYPE_TITLE_MEDIUM,
  M3_TYPE_TITLE_SMALL,
  M3_TYPE_BODY_LARGE,
  M3_TYPE_BODY_MEDIUM,
  M3_TYPE_BODY_SMALL,
  M3_TYPE_LABEL_LARGE,
  M3_TYPE_LABEL_MEDIUM,
  M3_TYPE_LABEL_SMALL,
  M3_TYPE_COUNT
} M3TypeStyle;

/* Shape scale ------------------------------------------------------------ */

typedef enum {
  M3_SHAPE_NONE,
  M3_SHAPE_XS,
  M3_SHAPE_S,
  M3_SHAPE_M,
  M3_SHAPE_L,
  M3_SHAPE_XL,
  M3_SHAPE_FULL
} M3Shape;

gint m3_shape_radius (M3Shape shape);

/* State layer opacities (M3 spec) */
#define M3_STATE_HOVER   0.08
#define M3_STATE_FOCUS   0.10
#define M3_STATE_PRESSED 0.10
#define M3_STATE_DRAGGED 0.16

struct _M3Theme {
  GObject parent_instance;

  M3Color        seed;
  M3Scheme       scheme;
  M3Color        colors[M3_COLOR_COUNT];
  gchar         *font_family;
  PangoFontDescription *fonts[M3_TYPE_COUNT];
  gboolean       fonts_dirty;
};

struct _M3ThemeClass {
  GObjectClass parent_class;

  void (*changed) (M3Theme *theme);
};

GType    m3_theme_get_type        (void) G_GNUC_CONST;
M3Theme *m3_theme_new             (M3Color seed, M3Scheme scheme);
M3Theme *m3_theme_get_default     (void);

void     m3_theme_set_seed        (M3Theme *theme, M3Color seed);
M3Color  m3_theme_get_seed        (M3Theme *theme);
void     m3_theme_set_scheme      (M3Theme *theme, M3Scheme scheme);
M3Scheme m3_theme_get_scheme      (M3Theme *theme);
void     m3_theme_toggle_scheme   (M3Theme *theme);
void     m3_theme_set_font_family (M3Theme *theme, const gchar *family);

M3Color  m3_theme_color           (M3Theme *theme, M3ColorRole role);
void     m3_theme_set_source      (M3Theme *theme, cairo_t *cr,
                                   M3ColorRole role, gdouble alpha);
GdkColor m3_theme_gdk_color       (M3Theme *theme, M3ColorRole role);
PangoFontDescription *
         m3_theme_font            (M3Theme *theme, M3TypeStyle style);

/* A gtkrc snippet that harmonises stock GTK2 widgets with the scheme. */
gchar   *m3_theme_rc_string       (M3Theme *theme);
void     m3_theme_apply_gtk       (M3Theme *theme);

G_END_DECLS

#endif /* M3_THEME_H */
