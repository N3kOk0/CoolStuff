/*
 * m3.h - Material Design 3 widget library for GTK+ 2
 *
 *   #include <m3/m3.h>
 *
 *   int main (int argc, char **argv)
 *   {
 *     gtk_init (&argc, &argv);
 *     m3_init ();                       // install the GTK theme bridge
 *     ...
 *   }
 *
 * Colour, theme, drawing and every widget live in their own headers below.
 */

#ifndef M3_H
#define M3_H

#include <gtk/gtk.h>

#include "m3-color.h"
#include "m3-theme.h"
#include "m3-canvas.h"
#include "m3-interaction.h"

#include "m3-buttons.h"
#include "m3-controls.h"
#include "m3-progress.h"
#include "m3-entry.h"
#include "m3-surfaces.h"
#include "m3-navigation.h"
#include "m3-feedback.h"

G_BEGIN_DECLS

/* Library version. */
#define M3_MAJOR_VERSION 1
#define M3_MINOR_VERSION 0
#define M3_MICRO_VERSION 0
#define M3_VERSION "1.0.0"

/* Call once after gtk_init(): harmonises stock GTK2 widgets with the theme. */
void m3_init (void);

G_END_DECLS

#endif /* M3_H */
