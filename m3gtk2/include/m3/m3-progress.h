/*
 * m3-progress.h - linear and circular progress indicators.
 */

#ifndef M3_PROGRESS_H
#define M3_PROGRESS_H

#include <gtk/gtk.h>

G_BEGIN_DECLS

#define M3_TYPE_PROGRESS            (m3_progress_get_type ())
#define M3_PROGRESS(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), M3_TYPE_PROGRESS, M3Progress))
#define M3_IS_PROGRESS(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), M3_TYPE_PROGRESS))
#define M3_PROGRESS_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), M3_TYPE_PROGRESS, M3ProgressClass))

typedef struct _M3Progress      M3Progress;
typedef struct _M3ProgressClass M3ProgressClass;

typedef enum {
  M3_PROGRESS_LINEAR,
  M3_PROGRESS_CIRCULAR
} M3ProgressType;

struct _M3Progress {
  GtkWidget parent_instance;

  M3ProgressType type;
  gdouble        fraction;
  gboolean       indeterminate;
  gint           thickness;
  gint           diameter;

  gdouble        phase;      /* 0..1 animation phase */
  guint          ticker;
  gint64         last_frame;
};

struct _M3ProgressClass {
  GtkWidgetClass parent_class;
};

GType       m3_progress_get_type          (void) G_GNUC_CONST;
M3Progress *m3_progress_new               (M3ProgressType type);
void        m3_progress_set_fraction      (M3Progress *progress, gdouble fraction);
gdouble     m3_progress_get_fraction      (M3Progress *progress);
void        m3_progress_set_indeterminate (M3Progress *progress, gboolean indeterminate);
void        m3_progress_set_thickness     (M3Progress *progress, gint thickness);
void        m3_progress_set_diameter      (M3Progress *progress, gint diameter);

G_END_DECLS

#endif /* M3_PROGRESS_H */
