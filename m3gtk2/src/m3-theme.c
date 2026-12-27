/* m3-theme.c - design tokens, palette generation, gtkrc bridge */

#include "m3/m3-theme.h"

#include <string.h>

static void m3_theme_class_init (M3ThemeClass *klass);
static void m3_theme_init (M3Theme *theme);
static void m3_theme_finalize (GObject *object);

G_DEFINE_TYPE (M3Theme, m3_theme, G_TYPE_OBJECT)

enum {
  SIGNAL_CHANGED,
  LAST_SIGNAL
};

static guint signals[LAST_SIGNAL] = { 0 };

static void
m3_theme_class_init (M3ThemeClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->finalize = m3_theme_finalize;

  klass->changed = NULL;

  signals[SIGNAL_CHANGED] =
    g_signal_new ("changed",
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_FIRST | G_SIGNAL_NO_RECURSE,
                  0, NULL, NULL,
                  g_cclosure_marshal_VOID__VOID,
                  G_TYPE_NONE, 0);
}

static void
m3_theme_init (M3Theme *theme)
{
  theme->seed = m3_color_hex ("#6750A4");
  theme->scheme = M3_SCHEME_LIGHT;
  theme->font_family = g_strdup ("Sans");
  theme->fonts_dirty = TRUE;
}

static void
m3_theme_finalize (GObject *object)
{
  M3Theme *theme = M3_THEME (object);
  gint i;

  g_free (theme->font_family);
  for (i = 0; i < M3_TYPE_COUNT; i++) {
    if (theme->fonts[i])
      pango_font_description_free (theme->fonts[i]);
  }

  G_OBJECT_CLASS (m3_theme_parent_class)->finalize (object);
}

gint
m3_shape_radius (M3Shape shape)
{
  switch (shape) {
    case M3_SHAPE_NONE: return 0;
    case M3_SHAPE_XS:   return 4;
    case M3_SHAPE_S:    return 8;
    case M3_SHAPE_M:    return 12;
    case M3_SHAPE_L:    return 16;
    case M3_SHAPE_XL:   return 28;
    case M3_SHAPE_FULL: return 999;
    default:            return 0;
  }
}

/* Type scale ------------------------------------------------------------ */

typedef struct {
  gdouble sp;
  gint    weight;
} TypeSpec;

static const TypeSpec type_specs[M3_TYPE_COUNT] = {
  { 57, PANGO_WEIGHT_NORMAL },  /* display large  */
  { 45, PANGO_WEIGHT_NORMAL },  /* display medium */
  { 36, PANGO_WEIGHT_NORMAL },  /* display small  */
  { 32, PANGO_WEIGHT_NORMAL },  /* headline large */
  { 28, PANGO_WEIGHT_NORMAL },  /* headline medium*/
  { 24, PANGO_WEIGHT_NORMAL },  /* headline small */
  { 22, PANGO_WEIGHT_NORMAL },  /* title large    */
  { 16, PANGO_WEIGHT_MEDIUM },  /* title medium   */
  { 14, PANGO_WEIGHT_MEDIUM },  /* title small    */
  { 16, PANGO_WEIGHT_NORMAL },  /* body large     */
  { 14, PANGO_WEIGHT_NORMAL },  /* body medium    */
  { 12, PANGO_WEIGHT_NORMAL },  /* body small     */
  { 14, PANGO_WEIGHT_MEDIUM },  /* label large    */
  { 12, PANGO_WEIGHT_MEDIUM },  /* label medium   */
  { 11, PANGO_WEIGHT_MEDIUM }   /* label small    */
};

static void
m3_theme_build_fonts (M3Theme *theme)
{
  gint i;

  if (!theme->fonts_dirty && theme->fonts[0])
    return;

  for (i = 0; i < M3_TYPE_COUNT; i++) {
    PangoFontDescription *desc;

    if (theme->fonts[i])
      pango_font_description_free (theme->fonts[i]);

    desc = pango_font_description_new ();
    pango_font_description_set_family (desc, theme->font_family);
    /* sp -> points at the usual 96dpi: 1sp == 0.75pt */
    pango_font_description_set_size (desc,
                                     (gint) (type_specs[i].sp * 0.75 * PANGO_SCALE + 0.5));
    pango_font_description_set_weight (desc, type_specs[i].weight);
    theme->fonts[i] = desc;
  }

  theme->fonts_dirty = FALSE;
}

PangoFontDescription *
m3_theme_font (M3Theme *theme, M3TypeStyle style)
{
  g_return_val_if_fail (M3_IS_THEME (theme), NULL);
  g_return_val_if_fail (style < M3_TYPE_COUNT, NULL);

  m3_theme_build_fonts (theme);
  return theme->fonts[style];
}

/* Colour scheme --------------------------------------------------------- */

static void
set_role (M3Theme *theme, M3ColorRole role, M3Color color)
{
  theme->colors[role] = color;
}

static void
m3_theme_build_colors (M3Theme *theme)
{
  M3TonalPalette primary, secondary, tertiary, neutral, neutral_variant, error;
  gdouble hue;
  gboolean dark = theme->scheme == M3_SCHEME_DARK;

  primary = m3_palette_from_color (theme->seed);
  hue = primary.hue;

  /* M3 spec chroma levels: secondary 16, tertiary 24, neutral 4, variant 8 */
  secondary = m3_palette_new (hue, 16.0);
  tertiary = m3_palette_new (hue + 60.0, 24.0);
  neutral = m3_palette_new (hue, 4.0);
  neutral_variant = m3_palette_new (hue, 8.0);
  error = m3_palette_new (25.0, 84.0);

  if (!dark) {
    set_role (theme, M3_COLOR_PRIMARY, m3_palette_tone (&primary, 40));
    set_role (theme, M3_COLOR_ON_PRIMARY, m3_palette_tone (&primary, 100));
    set_role (theme, M3_COLOR_PRIMARY_CONTAINER, m3_palette_tone (&primary, 90));
    set_role (theme, M3_COLOR_ON_PRIMARY_CONTAINER, m3_palette_tone (&primary, 10));

    set_role (theme, M3_COLOR_SECONDARY, m3_palette_tone (&secondary, 40));
    set_role (theme, M3_COLOR_ON_SECONDARY, m3_palette_tone (&secondary, 100));
    set_role (theme, M3_COLOR_SECONDARY_CONTAINER, m3_palette_tone (&secondary, 90));
    set_role (theme, M3_COLOR_ON_SECONDARY_CONTAINER, m3_palette_tone (&secondary, 10));

    set_role (theme, M3_COLOR_TERTIARY, m3_palette_tone (&tertiary, 40));
    set_role (theme, M3_COLOR_ON_TERTIARY, m3_palette_tone (&tertiary, 100));
    set_role (theme, M3_COLOR_TERTIARY_CONTAINER, m3_palette_tone (&tertiary, 90));
    set_role (theme, M3_COLOR_ON_TERTIARY_CONTAINER, m3_palette_tone (&tertiary, 10));

    set_role (theme, M3_COLOR_ERROR, m3_palette_tone (&error, 40));
    set_role (theme, M3_COLOR_ON_ERROR, m3_palette_tone (&error, 100));
    set_role (theme, M3_COLOR_ERROR_CONTAINER, m3_palette_tone (&error, 90));
    set_role (theme, M3_COLOR_ON_ERROR_CONTAINER, m3_palette_tone (&error, 10));

    set_role (theme, M3_COLOR_SURFACE, m3_palette_tone (&neutral, 98));
    set_role (theme, M3_COLOR_ON_SURFACE, m3_palette_tone (&neutral, 10));
    set_role (theme, M3_COLOR_SURFACE_VARIANT, m3_palette_tone (&neutral_variant, 90));
    set_role (theme, M3_COLOR_ON_SURFACE_VARIANT, m3_palette_tone (&neutral_variant, 30));

    set_role (theme, M3_COLOR_SURFACE_DIM, m3_palette_tone (&neutral, 87));
    set_role (theme, M3_COLOR_SURFACE_BRIGHT, m3_palette_tone (&neutral, 98));

    set_role (theme, M3_COLOR_SURFACE_CONTAINER_LOWEST, m3_palette_tone (&neutral, 100));
    set_role (theme, M3_COLOR_SURFACE_CONTAINER_LOW, m3_palette_tone (&neutral, 96));
    set_role (theme, M3_COLOR_SURFACE_CONTAINER, m3_palette_tone (&neutral, 94));
    set_role (theme, M3_COLOR_SURFACE_CONTAINER_HIGH, m3_palette_tone (&neutral, 92));
    set_role (theme, M3_COLOR_SURFACE_CONTAINER_HIGHEST, m3_palette_tone (&neutral, 90));

    set_role (theme, M3_COLOR_OUTLINE, m3_palette_tone (&neutral_variant, 50));
    set_role (theme, M3_COLOR_OUTLINE_VARIANT, m3_palette_tone (&neutral_variant, 80));

    set_role (theme, M3_COLOR_INVERSE_SURFACE, m3_palette_tone (&neutral, 20));
    set_role (theme, M3_COLOR_INVERSE_ON_SURFACE, m3_palette_tone (&neutral, 95));
    set_role (theme, M3_COLOR_INVERSE_PRIMARY, m3_palette_tone (&primary, 80));
  } else {
    set_role (theme, M3_COLOR_PRIMARY, m3_palette_tone (&primary, 80));
    set_role (theme, M3_COLOR_ON_PRIMARY, m3_palette_tone (&primary, 20));
    set_role (theme, M3_COLOR_PRIMARY_CONTAINER, m3_palette_tone (&primary, 30));
    set_role (theme, M3_COLOR_ON_PRIMARY_CONTAINER, m3_palette_tone (&primary, 90));

    set_role (theme, M3_COLOR_SECONDARY, m3_palette_tone (&secondary, 80));
    set_role (theme, M3_COLOR_ON_SECONDARY, m3_palette_tone (&secondary, 20));
    set_role (theme, M3_COLOR_SECONDARY_CONTAINER, m3_palette_tone (&secondary, 30));
    set_role (theme, M3_COLOR_ON_SECONDARY_CONTAINER, m3_palette_tone (&secondary, 90));

    set_role (theme, M3_COLOR_TERTIARY, m3_palette_tone (&tertiary, 80));
    set_role (theme, M3_COLOR_ON_TERTIARY, m3_palette_tone (&tertiary, 20));
    set_role (theme, M3_COLOR_TERTIARY_CONTAINER, m3_palette_tone (&tertiary, 30));
    set_role (theme, M3_COLOR_ON_TERTIARY_CONTAINER, m3_palette_tone (&tertiary, 90));

    set_role (theme, M3_COLOR_ERROR, m3_palette_tone (&error, 80));
    set_role (theme, M3_COLOR_ON_ERROR, m3_palette_tone (&error, 20));
    set_role (theme, M3_COLOR_ERROR_CONTAINER, m3_palette_tone (&error, 30));
    set_role (theme, M3_COLOR_ON_ERROR_CONTAINER, m3_palette_tone (&error, 90));

    set_role (theme, M3_COLOR_SURFACE, m3_palette_tone (&neutral, 6));
    set_role (theme, M3_COLOR_ON_SURFACE, m3_palette_tone (&neutral, 90));
    set_role (theme, M3_COLOR_SURFACE_VARIANT, m3_palette_tone (&neutral_variant, 30));
    set_role (theme, M3_COLOR_ON_SURFACE_VARIANT, m3_palette_tone (&neutral_variant, 80));

    set_role (theme, M3_COLOR_SURFACE_DIM, m3_palette_tone (&neutral, 6));
    set_role (theme, M3_COLOR_SURFACE_BRIGHT, m3_palette_tone (&neutral, 24));

    set_role (theme, M3_COLOR_SURFACE_CONTAINER_LOWEST, m3_palette_tone (&neutral, 4));
    set_role (theme, M3_COLOR_SURFACE_CONTAINER_LOW, m3_palette_tone (&neutral, 10));
    set_role (theme, M3_COLOR_SURFACE_CONTAINER, m3_palette_tone (&neutral, 12));
    set_role (theme, M3_COLOR_SURFACE_CONTAINER_HIGH, m3_palette_tone (&neutral, 17));
    set_role (theme, M3_COLOR_SURFACE_CONTAINER_HIGHEST, m3_palette_tone (&neutral, 22));

    set_role (theme, M3_COLOR_OUTLINE, m3_palette_tone (&neutral_variant, 60));
    set_role (theme, M3_COLOR_OUTLINE_VARIANT, m3_palette_tone (&neutral_variant, 30));

    set_role (theme, M3_COLOR_INVERSE_SURFACE, m3_palette_tone (&neutral, 90));
    set_role (theme, M3_COLOR_INVERSE_ON_SURFACE, m3_palette_tone (&neutral, 20));
    set_role (theme, M3_COLOR_INVERSE_PRIMARY, m3_palette_tone (&primary, 40));
  }

  set_role (theme, M3_COLOR_SHADOW, m3_color_rgb (0, 0, 0));
  set_role (theme, M3_COLOR_SCRIM, m3_color_rgb (0, 0, 0));
}

/* Public API ------------------------------------------------------------ */

M3Theme *
m3_theme_new (M3Color seed, M3Scheme scheme)
{
  M3Theme *theme = g_object_new (M3_TYPE_THEME, NULL);

  theme->seed = seed;
  theme->scheme = scheme;
  m3_theme_build_colors (theme);

  return theme;
}

static M3Theme *default_theme = NULL;

M3Theme *
m3_theme_get_default (void)
{
  if (!default_theme) {
    default_theme = m3_theme_new (m3_color_hex ("#6750A4"), M3_SCHEME_LIGHT);
  }
  return default_theme;
}

static void
theme_changed (M3Theme *theme)
{
  m3_theme_build_colors (theme);
  g_signal_emit (theme, signals[SIGNAL_CHANGED], 0);
}

void
m3_theme_set_seed (M3Theme *theme, M3Color seed)
{
  g_return_if_fail (M3_IS_THEME (theme));
  theme->seed = seed;
  theme_changed (theme);
}

M3Color
m3_theme_get_seed (M3Theme *theme)
{
  g_return_val_if_fail (M3_IS_THEME (theme), m3_color_rgb (0, 0, 0));
  return theme->seed;
}

void
m3_theme_set_scheme (M3Theme *theme, M3Scheme scheme)
{
  g_return_if_fail (M3_IS_THEME (theme));
  if (theme->scheme == scheme)
    return;
  theme->scheme = scheme;
  theme_changed (theme);
}

M3Scheme
m3_theme_get_scheme (M3Theme *theme)
{
  g_return_val_if_fail (M3_IS_THEME (theme), M3_SCHEME_LIGHT);
  return theme->scheme;
}

void
m3_theme_toggle_scheme (M3Theme *theme)
{
  m3_theme_set_scheme (theme,
                       m3_theme_get_scheme (theme) == M3_SCHEME_LIGHT
                         ? M3_SCHEME_DARK : M3_SCHEME_LIGHT);
}

void
m3_theme_set_font_family (M3Theme *theme, const gchar *family)
{
  g_return_if_fail (M3_IS_THEME (theme));
  g_free (theme->font_family);
  theme->font_family = g_strdup (family ? family : "Sans");
  theme->fonts_dirty = TRUE;
  g_signal_emit (theme, signals[SIGNAL_CHANGED], 0);
}

M3Color
m3_theme_color (M3Theme *theme, M3ColorRole role)
{
  g_return_val_if_fail (M3_IS_THEME (theme), m3_color_rgb (0, 0, 0));
  g_return_val_if_fail (role >= 0 && role < M3_COLOR_COUNT, m3_color_rgb (0, 0, 0));
  return theme->colors[role];
}

void
m3_theme_set_source (M3Theme *theme, cairo_t *cr, M3ColorRole role, gdouble alpha)
{
  M3Color c = m3_theme_color (theme, role);
  cairo_set_source_rgba (cr, c.r, c.g, c.b, c.a * alpha);
}

GdkColor
m3_theme_gdk_color (M3Theme *theme, M3ColorRole role)
{
  M3Color c = m3_theme_color (theme, role);
  GdkColor g;
  g.red   = (guint16) (c.r * 65535.0);
  g.green = (guint16) (c.g * 65535.0);
  g.blue  = (guint16) (c.b * 65535.0);
  g.pixel = 0;
  return g;
}

/* gtkrc ----------------------------------------------------------------- */

gchar *
m3_theme_rc_string (M3Theme *theme)
{
  gchar *fg, *bg, *base, *text, *sel_bg, *sel_fg, *accent, *dim, *disabled;
  gchar *rc;

  g_return_val_if_fail (M3_IS_THEME (theme), NULL);

  fg      = m3_color_to_string (m3_theme_color (theme, M3_COLOR_ON_SURFACE));
  bg      = m3_color_to_string (m3_theme_color (theme, M3_COLOR_SURFACE));
  base    = m3_color_to_string (m3_theme_color (theme, M3_COLOR_SURFACE_CONTAINER_LOWEST));
  text    = m3_color_to_string (m3_theme_color (theme, M3_COLOR_ON_SURFACE));
  sel_bg  = m3_color_to_string (m3_theme_color (theme, M3_COLOR_PRIMARY));
  sel_fg  = m3_color_to_string (m3_theme_color (theme, M3_COLOR_ON_PRIMARY));
  accent  = m3_color_to_string (m3_theme_color (theme, M3_COLOR_PRIMARY));
  dim     = m3_color_to_string (m3_theme_color (theme, M3_COLOR_ON_SURFACE_VARIANT));
  disabled= m3_color_to_string (m3_theme_color (theme, M3_COLOR_OUTLINE));

  rc = g_strdup_printf (
    "gtk-font-name = \"%s 10\"\n"
    "style \"m3-default\"\n"
    "{\n"
    "  bg[NORMAL]       = \"%s\"\n"
    "  bg[PRELIGHT]     = \"%s\"\n"
    "  bg[ACTIVE]       = \"%s\"\n"
    "  bg[SELECTED]     = \"%s\"\n"
    "  bg[INSENSITIVE]  = \"%s\"\n"
    "  fg[NORMAL]       = \"%s\"\n"
    "  fg[PRELIGHT]     = \"%s\"\n"
    "  fg[ACTIVE]       = \"%s\"\n"
    "  fg[SELECTED]     = \"%s\"\n"
    "  fg[INSENSITIVE]  = \"%s\"\n"
    "  base[NORMAL]     = \"%s\"\n"
    "  base[PRELIGHT]   = \"%s\"\n"
    "  base[ACTIVE]     = \"%s\"\n"
    "  base[SELECTED]   = \"%s\"\n"
    "  base[INSENSITIVE]= \"%s\"\n"
    "  text[NORMAL]     = \"%s\"\n"
    "  text[PRELIGHT]   = \"%s\"\n"
    "  text[ACTIVE]     = \"%s\"\n"
    "  text[SELECTED]   = \"%s\"\n"
    "  text[INSENSITIVE]= \"%s\"\n"
    "}\n"
    "class \"GtkWidget\" style \"m3-default\"\n"
    "class \"GtkWindow\" style \"m3-default\"\n"
    "class \"GtkButton\" style \"m3-default\"\n"
    "class \"GtkEntry\" style \"m3-default\"\n"
    "class \"GtkTextView\" style \"m3-default\"\n"
    "class \"GtkTreeView\" style \"m3-default\"\n"
    "style \"m3-scrollbar\"\n"
    "{\n"
    "  bg[NORMAL]       = \"%s\"\n"
    "  bg[PRELIGHT]     = \"%s\"\n"
    "  bg[ACTIVE]       = \"%s\"\n"
    "  bg[SELECTED]     = \"%s\"\n"
    "  base[NORMAL]     = \"%s\"\n"
    "  GtkScrollbar::slider-width = 8\n"
    "  GtkScrollbar::trough-border = 0\n"
    "  GtkRange::stepper-size = 0\n"
    "}\n"
    "class \"GtkScrollbar\" style \"m3-scrollbar\"\n"
    "class \"GtkVScrollbar\" style \"m3-scrollbar\"\n"
    "class \"GtkHScrollbar\" style \"m3-scrollbar\"\n",
    theme->font_family,
    bg, bg, bg, sel_bg, bg,
    fg, fg, fg, sel_fg, disabled,
    base, base, base, sel_bg, base,
    text, text, text, sel_fg, disabled,
    dim, disabled, dim, dim, base);

  g_free (fg); g_free (bg); g_free (base); g_free (text);
  g_free (sel_bg); g_free (sel_fg); g_free (accent); g_free (dim);
  g_free (disabled);

  return rc;
}

void
m3_theme_apply_gtk (M3Theme *theme)
{
  gchar *rc = m3_theme_rc_string (theme);

  if (rc) {
    gtk_rc_parse_string (rc);
    g_free (rc);
  }

  /* Refresh already realised widgets. */
  GList *toplevels = gtk_window_list_toplevels ();
  GList *l;

  for (l = toplevels; l != NULL; l = l->next) {
    gtk_widget_reset_rc_styles (GTK_WIDGET (l->data));
    gtk_widget_queue_draw (GTK_WIDGET (l->data));
  }
  g_list_free (toplevels);
}
