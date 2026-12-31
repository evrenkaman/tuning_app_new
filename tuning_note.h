#ifndef TUNING_NOTE_H
#define TUNING_NOTE_H

/* One note of a tuning, for the diagrams: circles (tuning_circle.h), bars (tuning_bars.h) and
 * monochord (tuning_monochord.h). Here is everything that the diagrams share: the values of a note,
 * the texts, the order of the notes and the buttons. */

#include <gtk/gtk.h>

G_BEGIN_DECLS

/* The largest number of upward notes and of downward notes in a diagram */
#define TUNING_NOTE_MAX_BUTTONS 60

/* What is written on the buttons. The values can be combined with "|". */
typedef enum
{
  TUNING_NOTE_SHOW_NAME            = 1 << 0,
  TUNING_NOTE_SHOW_CHAIN_RATIO     = 1 << 1,
  TUNING_NOTE_SHOW_RATIO           = 1 << 2,
  TUNING_NOTE_SHOW_CENTS           = 1 << 3,
  TUNING_NOTE_SHOW_FREQUENCY       = 1 << 4,
  TUNING_NOTE_SHOW_CHAIN_FREQUENCY = 1 << 5,
  TUNING_NOTE_SHOW_CHAIN_CENTS     = 1 << 6,
  TUNING_NOTE_SHOW_CHAIN_NAME      = 1 << 7,
  TUNING_NOTE_SHOW_DISTANCE        = 1 << 8      /* only for the monochord */
} TuningNoteShow;

#define TUNING_NOTE_SHOW_DEFAULT (TUNING_NOTE_SHOW_NAME | TUNING_NOTE_SHOW_CENTS)

/* The order of the notes in a diagram */
typedef enum
{
  TUNING_NOTE_BY_STEPS,        /* as in the list of notes */
  TUNING_NOTE_ASCENDING,       /* from small to large */
  TUNING_NOTE_DESCENDING       /* from large to small */
} TuningNoteOrder;

typedef struct _TuningNote TuningNote;

struct _TuningNote
{
  gboolean  is_upward;         /* TRUE: upward, FALSE: downward */
  gchar    *chain_name;        /* name before transposition, e.g. "2v" */
  gchar    *name;              /* e.g. "2v - 1a" */
  gdouble   chain_ratio;       /* ratio before transposition */
  gdouble   chain_cents;       /* size in cents before transposition */
  gdouble   ratio;
  gdouble   cents;
  gdouble   frequency;         /* in Hz */
  gdouble   chain_frequency;   /* frequency before transposition, in Hz; tuning_note_new()
                                  calculates it from the other values */

  gdouble   distance;          /* from the start of the string, e.g. in mm; only set by the monochord */

  guint     step;              /* the place in its group in the order by steps: 0, 1, 2 ...; 0 if not set */
  gboolean  is_first;          /* TRUE: always the first one, e.g. the unison; FALSE if not set */
  guint     position;          /* the place in the list of notes, see tuning_note_set_positions() */

  TuningNote *same_point;      /* the next note on the same button, or NULL */
};

TuningNote *tuning_note_new             (gboolean          is_upward,
                                         const gchar      *chain_name,
                                         const gchar      *name,
                                         gdouble           chain_ratio,
                                         gdouble           chain_cents,
                                         gdouble           ratio,
                                         gdouble           cents,
                                         gdouble           frequency);
/* also frees the other notes on the same button */
void        tuning_note_free            (gpointer          note);

/* Puts "other" on the same button as "note", e.g. 0 and 1a. "note" owns it now. */
void        tuning_note_add_same_point  (TuningNote       *note,
                                         TuningNote       *other);

/* the wanted values of a note as text, one per line, e.g. "0 / 1a" and "0.00 / 1200.00 ct" if two
 * notes are on the same button; free it with g_free() */
gchar      *tuning_note_to_text         (const TuningNote *note,
                                         TuningNoteShow    show);

/* The format for a distance on the string: 216.67 needs fewer decimals than 0.3333. */
const gchar *tuning_note_get_distance_format (gdouble      distance);

/* Writes into every note its place in the list: 0, 1, 2 ... */
void        tuning_note_set_positions   (GPtrArray        *notes);

/* Compares two notes: negative = a comes before b. A note with "is_first" is the first one in every
 * order. "before" is TRUE: uses the ratio before transposition. */
gint        tuning_note_compare         (const TuningNote *a,
                                         const TuningNote *b,
                                         TuningNoteOrder   order,
                                         gboolean          before);

/* A button with the values of a note. The note must live longer than the button. */
GtkWidget  *tuning_note_button_new      (TuningNote       *note,
                                         TuningNoteShow    show);
TuningNote *tuning_note_button_get_note (GtkWidget        *button);
void        tuning_note_button_set_show (GtkWidget        *button,
                                         TuningNoteShow    show);

/* Removes the buttons from their diagram and from the array, which also frees them. */
void        tuning_note_remove_buttons  (GPtrArray        *buttons);

G_END_DECLS

#endif /* TUNING_NOTE_H */
