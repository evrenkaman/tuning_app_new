#ifndef TUNING_CIRCLE_H
#define TUNING_CIRCLE_H

#include <gtk/gtk.h>

G_BEGIN_DECLS

/* A widget with two circles of buttons, one button for every note. Both circles start at the
 * top: the outer one shows the upward notes clockwise, the inner one the downward notes
 * counterclockwise. The distance between the buttons of a circle is always the same.
 *
 * The same notes can also be shown as bars. The length of a bar is the size in cents,
 * after or before transposition.
 *   vertical bars:   the upward notes in the first row, the downward notes in the second row
 *   horizontal bars: the upward notes in the left column, the downward notes in the right column
 *
 * Signal "note-clicked" (const TuningCircleNote *note): a button was clicked. */
#define TUNING_CIRCLE_TYPE (tuning_circle_get_type ())
G_DECLARE_FINAL_TYPE (TuningCircle, tuning_circle, TUNING, CIRCLE, GtkWidget)

/* What is written on the buttons. The values can be combined with "|". */
typedef enum
{
  TUNING_CIRCLE_SHOW_NAME        = 1 << 0,
  TUNING_CIRCLE_SHOW_CHAIN_RATIO = 1 << 1,
  TUNING_CIRCLE_SHOW_RATIO       = 1 << 2,
  TUNING_CIRCLE_SHOW_CENTS       = 1 << 3,
  TUNING_CIRCLE_SHOW_FREQUENCY   = 1 << 4,
  TUNING_CIRCLE_SHOW_CHAIN_FREQUENCY = 1 << 5,
  TUNING_CIRCLE_SHOW_CHAIN_CENTS     = 1 << 6,
  TUNING_CIRCLE_SHOW_CHAIN_NAME      = 1 << 7
} TuningCircleShow;

/* How the notes are shown */
typedef enum
{
  TUNING_CIRCLE_VIEW_CIRCLES,
  TUNING_CIRCLE_VIEW_BARS,               /* vertical */
  TUNING_CIRCLE_VIEW_HORIZONTAL_BARS
} TuningCircleView;

/* What the length of a bar shows */
typedef enum
{
  TUNING_CIRCLE_BAR_CENTS,               /* size in cents after transposition */
  TUNING_CIRCLE_BAR_CHAIN_CENTS          /* size in cents before transposition */
} TuningCircleBarLength;

/* The order of the notes on a circle */
typedef enum
{
  TUNING_CIRCLE_BY_STEPS,      /* as in the list of notes */
  TUNING_CIRCLE_ASCENDING,     /* from small to large */
  TUNING_CIRCLE_DESCENDING     /* from large to small */
} TuningCircleOrder;

typedef struct _TuningCircleNote TuningCircleNote;

struct _TuningCircleNote
{
  gboolean  is_upward;         /* TRUE: outer circle, FALSE: inner circle */
  gchar    *chain_name;        /* name before transposition, e.g. "2v" */
  gchar    *name;              /* e.g. "2v - 1a" */
  gdouble   chain_ratio;       /* ratio before transposition */
  gdouble   chain_cents;       /* size in cents before transposition */
  gdouble   ratio;
  gdouble   cents;
  gdouble   frequency;         /* in Hz */
  gdouble   chain_frequency;   /* frequency before transposition, in Hz; tuning_circle_note_new()
                                  calculates it from the other values */

  gboolean  is_first;          /* TRUE: always at the top, e.g. the unison; FALSE if not set */
  guint     position;          /* the place in the list of notes, set by the widget */

  TuningCircleNote *same_point;      /* the next note on the same button, or NULL */
};

TuningCircleNote *tuning_circle_note_new  (gboolean          is_upward,
                                           const gchar      *chain_name,
                                           const gchar      *name,
                                           gdouble           chain_ratio,
                                           gdouble           chain_cents,
                                           gdouble           ratio,
                                           gdouble           cents,
                                           gdouble           frequency);
/* also frees the other notes on the same button */
void              tuning_circle_note_free (gpointer          note);

/* Puts "other" on the same button as "note", e.g. 0 and 1a. "note" owns it now. */
void              tuning_circle_note_add_same_point (TuningCircleNote *note,
                                                     TuningCircleNote *other);

/* the wanted values of a note as text, one per line, e.g. "0 / 1a" and "0.00 / 1200.00 ct" if two
 * notes are on the same button; free it with g_free() */
gchar            *tuning_circle_note_to_text (const TuningCircleNote *note,
                                              TuningCircleShow        show);

GtkWidget        *tuning_circle_new       (void);

/* Replaces all notes. "notes" has TuningCircleNote * in the order of the circles; the widget
 * takes the array. Returns the number of notes that have no place on the circles. */
guint             tuning_circle_set_notes (TuningCircle     *self,
                                           GPtrArray        *notes);

/* shows the notes as circles or as bars */
void              tuning_circle_set_view  (TuningCircle     *self,
                                           TuningCircleView  view);

/* What the length of the bars shows. "Ascending" and "Descending" use the same value for bars. */
void              tuning_circle_set_bar_length (TuningCircle          *self,
                                                TuningCircleBarLength  bar_length);

/* The order of the notes on one circle: the outer one (upward is TRUE) or the inner one (FALSE).
 * A note with "is_first" stays at the top in every order. */
void              tuning_circle_set_order (TuningCircle     *self,
                                           gboolean          upward,
                                           TuningCircleOrder order);

/* Hides or shows one circle: the outer one (upward is TRUE) or the inner one (FALSE). */
void              tuning_circle_set_hidden (TuningCircle    *self,
                                            gboolean         upward,
                                            gboolean         hidden);

/* changes what is written on the buttons */
void              tuning_circle_set_show  (TuningCircle     *self,
                                           TuningCircleShow  show);

G_END_DECLS

#endif /* TUNING_CIRCLE_H */
