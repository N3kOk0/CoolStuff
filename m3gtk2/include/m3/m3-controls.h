/*
 * m3-controls.h - switch, checkbox, radio button and slider.
 */

#ifndef M3_CONTROLS_H
#define M3_CONTROLS_H

#include <gtk/gtk.h>

G_BEGIN_DECLS

/* == M3Switch ========================================================== */

#define M3_TYPE_SWITCH            (m3_switch_get_type ())
#define M3_SWITCH(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), M3_TYPE_SWITCH, M3Switch))
#define M3_IS_SWITCH(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), M3_TYPE_SWITCH))
#define M3_SWITCH_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), M3_TYPE_SWITCH, M3SwitchClass))

typedef struct _M3Switch      M3Switch;
typedef struct _M3SwitchClass M3SwitchClass;

struct _M3Switch {
  GtkWidget parent_instance;

  gboolean active;
  gboolean show_state_label;

  struct _M3Interaction *inter;
};

struct _M3SwitchClass {
  GtkWidgetClass parent_class;

  void (*toggled) (M3Switch *sw);
};

GType     m3_switch_get_type          (void) G_GNUC_CONST;
M3Switch *m3_switch_new               (void);
void      m3_switch_set_active        (M3Switch *sw, gboolean active);
gboolean  m3_switch_get_active        (M3Switch *sw);
void      m3_switch_set_state_label   (M3Switch *sw, gboolean show);

/* == M3Checkbox ======================================================== */

#define M3_TYPE_CHECKBOX            (m3_checkbox_get_type ())
#define M3_CHECKBOX(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), M3_TYPE_CHECKBOX, M3Checkbox))
#define M3_IS_CHECKBOX(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), M3_TYPE_CHECKBOX))
#define M3_CHECKBOX_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), M3_TYPE_CHECKBOX, M3CheckboxClass))

typedef struct _M3Checkbox      M3Checkbox;
typedef struct _M3CheckboxClass M3CheckboxClass;

struct _M3Checkbox {
  GtkWidget parent_instance;

  gchar    *label;
  gboolean  active;
  gboolean  indeterminate;

  struct _M3Interaction *inter;
};

struct _M3CheckboxClass {
  GtkWidgetClass parent_class;

  void (*toggled) (M3Checkbox *check);
};

GType       m3_checkbox_get_type         (void) G_GNUC_CONST;
M3Checkbox *m3_checkbox_new              (const gchar *label);
void        m3_checkbox_set_label        (M3Checkbox *check, const gchar *label);
void        m3_checkbox_set_active       (M3Checkbox *check, gboolean active);
gboolean    m3_checkbox_get_active       (M3Checkbox *check);
void        m3_checkbox_set_indeterminate (M3Checkbox *check, gboolean indeterminate);

/* == M3Radio =========================================================== */

#define M3_TYPE_RADIO            (m3_radio_get_type ())
#define M3_RADIO(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), M3_TYPE_RADIO, M3Radio))
#define M3_IS_RADIO(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), M3_TYPE_RADIO))
#define M3_RADIO_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), M3_TYPE_RADIO, M3RadioClass))

typedef struct _M3Radio      M3Radio;
typedef struct _M3RadioClass M3RadioClass;

struct _M3Radio {
  GtkWidget parent_instance;

  gchar    *label;
  gboolean  active;

  gpointer  group;          /* shared group token */
  gulong    group_changed;

  struct _M3Interaction *inter;
};

struct _M3RadioClass {
  GtkWidgetClass parent_class;

  void (*toggled) (M3Radio *radio);
};

GType    m3_radio_get_type        (void) G_GNUC_CONST;
M3Radio *m3_radio_new             (const gchar *label);
void     m3_radio_set_label       (M3Radio *radio, const gchar *label);
void     m3_radio_set_active      (M3Radio *radio, gboolean active);
gboolean m3_radio_get_active      (M3Radio *radio);
/* Puts radio in the same group as `other`. */
void     m3_radio_set_group       (M3Radio *radio, M3Radio *other);

/* == M3Slider ========================================================== */

#define M3_TYPE_SLIDER            (m3_slider_get_type ())
#define M3_SLIDER(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), M3_TYPE_SLIDER, M3Slider))
#define M3_IS_SLIDER(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), M3_TYPE_SLIDER))
#define M3_SLIDER_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), M3_TYPE_SLIDER, M3SliderClass))

typedef struct _M3Slider      M3Slider;
typedef struct _M3SliderClass M3SliderClass;

struct _M3Slider {
  GtkWidget parent_instance;

  gdouble min;
  gdouble max;
  gdouble value;
  gdouble step;             /* 0 = continuous */
  gboolean discrete;
  gboolean dragging;
  gboolean show_value;
  gint    track_height;
  gint    handle_size;

  struct _M3Interaction *inter;
};

struct _M3SliderClass {
  GtkWidgetClass parent_class;

  void (*value_changed) (M3Slider *slider);
};

GType    m3_slider_get_type      (void) G_GNUC_CONST;
M3Slider *m3_slider_new          (gdouble min, gdouble max);
void     m3_slider_set_value     (M3Slider *slider, gdouble value);
gdouble  m3_slider_get_value     (M3Slider *slider);
void     m3_slider_set_range     (M3Slider *slider, gdouble min, gdouble max);
void     m3_slider_set_discrete  (M3Slider *slider, gdouble step);
void     m3_slider_set_show_value (M3Slider *slider, gboolean show);
void     m3_slider_set_handle_size (M3Slider *slider, gint handle_size);

G_END_DECLS

#endif /* M3_CONTROLS_H */
