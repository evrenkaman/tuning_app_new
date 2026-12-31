#ifndef TUNING_MONOCHORD_H
#define TUNING_MONOCHORD_H

/* A widget that shows the notes of a tuning on two strings: one string for the upward notes and
 * one for the downward notes. The downward string is the mirror image of the upward string:
 *   upward:   starts with 0  at the left end,  higher notes are farther to the right
 *   downward: starts with 1a at the right end, lower notes are farther to the left
 *
 * The bridge is fixed at the start of the string. It is drawn as a "Y".
 *
 * The place of a note is its distance from the start. The start has the distance 0, the other end
 * of the string has the total string length, e.g. 650 (mm):
 *   upward:   distance = total length * (1 - 1 / ratio)
 *   downward: distance = total length * (1 - ratio / ratio of 1a)
 *
 * Every string has a cursor, which can be dragged with the mouse. The text above the string
 * shows the values of this place: distance, ratio, cents, frequency and the nearest note.
 *
 * Every point has a button. A click on the point or on its button emits the signal "note-clicked"
 * with the TuningNote *.
 *
 * Whenever a cursor was moved, the signal "cursor-moved" is emitted with two gboolean: "upward", and TRUE
 * if the cursor is now exactly on a note. */

#include <gtk/gtk.h>
#include "tuning_note.h"

G_BEGIN_DECLS

#define TUNING_MONOCHORD_TYPE (tuning_monochord_get_type ())
G_DECLARE_FINAL_TYPE (TuningMonochord, tuning_monochord, TUNING, MONOCHORD, GtkWidget)

GtkWidget *tuning_monochord_new        (void);

/* Replaces all notes. "notes" has TuningNote *; the widget takes the array. Returns the number of
 * notes that have no place in the diagram. */
guint      tuning_monochord_set_notes  (TuningMonochord  *self,
                                        GPtrArray        *notes);

/* TRUE: the places on the string show the ratios before transposition */
void       tuning_monochord_set_before (TuningMonochord  *self,
                                        gboolean          before);

/* The length of every string in any unit, e.g. 650 (mm). At first it is 1. */
void       tuning_monochord_set_total_length (TuningMonochord *self,
                                              gdouble          total_length);

/* The frequency (in Hz) at the cursor of one string. */
gdouble    tuning_monochord_get_cursor_frequency (TuningMonochord *self,
                                                  gboolean         upward);

/* Hides or shows one string: upward (upward is TRUE) or downward (FALSE). */
void       tuning_monochord_set_hidden (TuningMonochord  *self,
                                        gboolean          upward,
                                        gboolean          hidden);

/* changes what is written on the buttons */
void       tuning_monochord_set_show   (TuningMonochord  *self,
                                        TuningNoteShow    show);

G_END_DECLS

#endif /* TUNING_MONOCHORD_H */
