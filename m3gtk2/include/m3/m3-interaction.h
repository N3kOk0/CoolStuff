/*
 * m3-interaction.h - animation, ripple and state layers.
 *
 * Every interactive m3 widget owns one M3Interaction.  It tracks hover,
 * keyboard focus, press and the radial ripple, and paints the Material 3
 * state layer on top of whatever the widget drew.
 */

#ifndef M3_INTERACTION_H
#define M3_INTERACTION_H

#include <gtk/gtk.h>
#include <cairo.h>

#include "m3-color.h"

G_BEGIN_DECLS

/* Animation ------------------------------------------------------------- */

typedef struct {
  gfloat  from;
  gfloat  to;
  gfloat  value;
  gdouble start;
  gdouble duration;
  gboolean running;
} M3Anim;

gdouble m3_now              (void);                 /* monotonic seconds */
gdouble m3_ease_out         (gdouble t);
gdouble m3_ease_in_out      (gdouble t);
gdouble m3_ease_linear      (gdouble t);

void    m3_anim_init        (M3Anim *anim);
void    m3_anim_set_target  (M3Anim *anim, gfloat target, gdouble duration);
void    m3_anim_jump        (M3Anim *anim, gfloat value);
gfloat  m3_anim_update      (M3Anim *anim, gdouble now);
gboolean m3_anim_is_running (M3Anim *anim, gdouble now);
gfloat  m3_anim_target      (M3Anim *anim);

/* Interaction ----------------------------------------------------------- */

typedef struct _M3Interaction {
  GtkWidget *widget;

  M3Anim  hover;
  M3Anim  press;

  gboolean focused;

  /* ripple */
  gboolean ripple_active;
  gdouble  ripple_start;
  gfloat   ripple_x;
  gfloat   ripple_y;
  gfloat   ripple_max_radius;
  gfloat   ripple_progress;

  guint    ticker;

  /* click binding installed by m3_interaction_bind_click() */
  void     (*activate) (gpointer data);
  gpointer activate_data;
} M3Interaction;

void     m3_interaction_init        (M3Interaction *inter, GtkWidget *widget);
void     m3_interaction_add_events  (M3Interaction *inter);
void     m3_interaction_destroy     (M3Interaction *inter);

void     m3_interaction_set_hover   (M3Interaction *inter, gboolean hover);
void     m3_interaction_set_focus   (M3Interaction *inter, gboolean focused);
void     m3_interaction_press       (M3Interaction *inter, gdouble x, gdouble y);
void     m3_interaction_release     (M3Interaction *inter);

gboolean m3_interaction_is_animating (M3Interaction *inter);

/* Paints hover + focus + pressed state layers. */
void     m3_interaction_draw_state  (M3Interaction *inter, cairo_t *cr,
                                     gdouble x, gdouble y, gdouble w, gdouble h,
                                     gdouble radius, M3Color state_color);
/* Paints the expanding ripple; call after the state layer. */
void     m3_interaction_draw_ripple (M3Interaction *inter, cairo_t *cr,
                                     gdouble x, gdouble y, gdouble w, gdouble h,
                                     gdouble radius, M3Color ripple_color);

/* Convenience binding: click / space / enter activate `activate`. */
void     m3_interaction_bind_click  (M3Interaction *inter,
                                     void (*activate) (gpointer data),
                                     gpointer data);

G_END_DECLS

#endif /* M3_INTERACTION_H */
