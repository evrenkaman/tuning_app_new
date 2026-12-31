#include <math.h>
#include "tuning_monochord.h"

#define DISTANCE        6.0    /* free space between two buttons */
#define MARGIN          4.0    /* free space at the edges of the widget */
#define STRING_MARGIN   16.0   /* from the edge of the widget to the end of the string */
#define BODY_HEIGHT     30.0   /* the wood below the string */
#define MIN_LINE_LENGTH 35.0   /* from the wood to the buttons */
#define MAX_LINE_LENGTH 90.0
#define LEGEND_HEIGHT   26.0   /* the line at the top that explains the symbols */
#define SYMBOL_WIDTH    22.0   /* the space for one symbol in this line */
#define SNAP_DISTANCE   5.0    /* a click so near to a point puts the cursor exactly on this point */
#define NO_STRING       N_STRINGS

/* The numbers of the two strings, for the arrays below */
enum { UPWARD, DOWNWARD, N_STRINGS };

struct _TuningMonochord
{
  GtkWidget         parent_instance;

  GPtrArray        *notes;                 /* TuningNote *, owns them */
  GPtrArray        *buttons[N_STRINGS];    /* GtkWidget *, from left to right */
  gboolean          is_hidden[N_STRINGS];
  gboolean          before;                /* TRUE: ratios before transposition */
  TuningNoteShow    show;

  gdouble           start_ratio[N_STRINGS];  /* the ratio of the start note: 0 or 1a */
  gdouble           cursor[N_STRINGS];     /* the rest of the string at the cursor, see get_rest() */
  gdouble           total_length;          /* the length of a string for the user, e.g. 650 (mm) */
  GtkWidget        *labels[N_STRINGS];     /* the values of the cursor */
  GtkWidget        *legends[2];            /* explain the symbols: bridge, cursor */
  GtkWidget        *pressed_button;        /* the button of the point on which the mouse was pressed, or NULL */
  gdouble           symbol_x[2];           /* the places of the symbols, calculated in size_allocate */
  guint             dragged;               /* the string whose cursor is moved now, or NO_STRING */
};

G_DEFINE_FINAL_TYPE (TuningMonochord, tuning_monochord, GTK_TYPE_WIDGET)

static guint note_clicked_signal;
static guint cursor_moved_signal;


/* ---------- notes and buttons ---------- */

static const TuningNote *
get_note (GPtrArray *buttons, guint n)
{
  return tuning_note_button_get_note (g_ptr_array_index (buttons, n));
}

static gdouble
get_ratio (const TuningMonochord *self, const TuningNote *note)
{
  /* a very long chain can give 0 or infinity */
  return CLAMP (self->before ? note->chain_ratio : note->ratio, 1e-300, 1e300);
}

/* The part of the string from this ratio to the end, 1 is the whole string: the start note has the
 * rest 1, and the farther a note is from the start, the smaller is its rest. For the upward string,
 * two times the ratio is half of the rest. For the downward string, it is half of the ratio. */
static gdouble
ratio_to_rest (const TuningMonochord *self, guint s, gdouble ratio)
{
  return s == UPWARD ? self->start_ratio[s] / ratio : ratio / self->start_ratio[s];
}

/* The same calculation in the other direction. */
static gdouble
rest_to_ratio (const TuningMonochord *self, guint s, gdouble rest)
{
  return s == UPWARD ? self->start_ratio[s] / rest : rest * self->start_ratio[s];
}

static gdouble
get_rest (const TuningMonochord *self, const TuningNote *note)
{
  return ratio_to_rest (self, note->is_upward ? UPWARD : DOWNWARD, get_ratio (self, note));
}

/* How far a place is from the start of the string, in the unit of the user. */
static gdouble
get_distance (const TuningMonochord *self, gdouble rest)
{
  return self->total_length * (1.0 - rest);
}

/* Finds the start notes and writes the distance from the start into all notes. Upward starts with 0
 * (ratio 1), downward starts with 1a, e.g. ratio 2, or 1 before transposition. */
static void
calculate_distances (TuningMonochord *self)
{
  gdouble highest = 0.0, first = 0.0;

  for (guint n = 0; n < self->notes->len; n++)
    {
      const TuningNote *note = g_ptr_array_index (self->notes, n);

      if (note->is_upward)
        continue;
      highest = MAX (highest, get_ratio (self, note));
      if (note->is_first)
        first = get_ratio (self, note);
    }

  /* the steps of a can be so small that there is no 1a: then the highest note is the start */
  self->start_ratio[UPWARD]   = 1.0;
  self->start_ratio[DOWNWARD] = first > 0.0 ? first : highest > 0.0 ? highest : 1.0;

  for (guint n = 0; n < self->notes->len; n++)
    for (TuningNote *note = g_ptr_array_index (self->notes, n); note != NULL; note = note->same_point)
      note->distance = get_distance (self, get_rest (self, note));
}

/* For g_ptr_array_sort_with_data(): from left to right. On both strings, this is from the lowest to
 * the highest ratio. */
static gint
compare_notes (gconstpointer a, gconstpointer b, gpointer data)
{
  const TuningNote *x = *(TuningNote * const *) a;
  const TuningNote *y = *(TuningNote * const *) b;
  const gdouble x_ratio = get_ratio (data, x);
  const gdouble y_ratio = get_ratio (data, y);

  if (x_ratio != y_ratio)
    return x_ratio < y_ratio ? -1 : 1;
  return x->position < y->position ? -1 : x->position > y->position ? 1 : 0;
}

static void update_label (TuningMonochord *self, guint s);

/* Moves the cursor of one string and shows its new values. */
static void
set_cursor (TuningMonochord *self, guint s, gdouble rest, gboolean is_on_note)
{
  self->cursor[s] = rest;
  update_label (self, s);
  gtk_widget_queue_draw (GTK_WIDGET (self));
  g_signal_emit (self, cursor_moved_signal, 0, s == UPWARD, is_on_note);
}

/* The cursor also moves to the note of the button. */
static void
on_button_clicked (GtkWidget *button, TuningMonochord *self)
{
  const TuningNote *note = tuning_note_button_get_note (button);

  set_cursor (self, note->is_upward ? UPWARD : DOWNWARD, get_rest (self, note), TRUE);
  g_signal_emit (self, note_clicked_signal, 0, tuning_note_button_get_note (button));
}

/* Creates all buttons again, from left to right. A hidden string gets no buttons. If there are more
 * than TUNING_NOTE_MAX_BUTTONS notes, the first steps are shown, so the string always has its start
 * note. Returns the number of notes that have no place. */
static guint
create_buttons (TuningMonochord *self)
{
  GPtrArray *chosen = g_ptr_array_new ();      /* the notes that get a button */
  guint count[N_STRINGS] = { 0, 0 };
  guint n_without_place = 0;

  self->pressed_button = NULL;
  for (guint s = 0; s < N_STRINGS; s++)
    tuning_note_remove_buttons (self->buttons[s]);
  calculate_distances (self);

  for (guint n = 0; n < self->notes->len; n++)
    {
      TuningNote *note = g_ptr_array_index (self->notes, n);
      const guint s = note->is_upward ? UPWARD : DOWNWARD;

      if (count[s]++ >= TUNING_NOTE_MAX_BUTTONS)
        n_without_place++;
      else if (!self->is_hidden[s])
        g_ptr_array_add (chosen, note);
    }
  g_ptr_array_sort_with_data (chosen, compare_notes, self);

  for (guint n = 0; n < chosen->len; n++)
    {
      TuningNote *note = g_ptr_array_index (chosen, n);
      GtkWidget *button = tuning_note_button_new (note, self->show);

      g_signal_connect (button, "clicked", G_CALLBACK (on_button_clicked), self);
      gtk_widget_set_parent (button, GTK_WIDGET (self));
      g_ptr_array_add (self->buttons[note->is_upward ? UPWARD : DOWNWARD], button);
    }
  g_ptr_array_unref (chosen);

  for (guint s = 0; s < N_STRINGS; s++)
    {
      gtk_widget_set_visible (self->labels[s], self->buttons[s]->len > 0);
      update_label (self, s);
    }
  for (guint n = 0; n < G_N_ELEMENTS (self->legends); n++)
    gtk_widget_set_visible (self->legends[n], self->buttons[UPWARD]->len + self->buttons[DOWNWARD]->len > 0);

  gtk_widget_queue_resize (GTK_WIDGET (self));
  return n_without_place;
}


/* ---------- places ---------- */

/* The place of one string and its buttons in the widget. */
typedef struct
{
  gdouble left;                /* x: the left end of the string */
  gdouble right;               /* x: the right end of the string */
  gdouble label_y;             /* y: the values of the cursor */
  gdouble body_top;            /* y: the wood below the string */
  gdouble string_y;            /* y: the string */
  gdouble button_y;            /* y: the buttons */
  gboolean is_mirrored;        /* FALSE: starts at the left end, TRUE: starts at the right end */
  gdouble longest;             /* the rest at the start of the string: 1, or more, see get_longest() */
} StringPlace;

/* The size of the largest button of one string. All its buttons get this size. */
static GtkRequisition
get_button_size (TuningMonochord *self, guint s)
{
  GtkRequisition size = { 0, 0 };

  for (guint n = 0; n < self->buttons[s]->len; n++)
    {
      GtkRequisition natural;

      gtk_widget_get_preferred_size (g_ptr_array_index (self->buttons[s], n), NULL, &natural);
      size.width  = MAX (size.width,  natural.width);
      size.height = MAX (size.height, natural.height);
    }
  return size;
}

static gint
get_label_height (TuningMonochord *self, guint s)
{
  GtkRequisition natural;

  gtk_widget_get_preferred_size (self->labels[s], NULL, &natural);
  return natural.height;
}

/* The number of strings that are not hidden. */
static guint
get_n_visible (TuningMonochord *self)
{
  return (self->buttons[UPWARD]->len > 0 ? 1 : 0) + (self->buttons[DOWNWARD]->len > 0 ? 1 : 0);
}

/* The rest at the end where the string starts. It is 1, but a note on the wrong side of the start note,
 * e.g. an upward note below 0, needs more space there. */
static gdouble
get_longest (TuningMonochord *self, guint s)
{
  gdouble longest = 1.0;

  for (guint n = 0; n < self->buttons[s]->len; n++)
    for (const TuningNote *note = get_note (self->buttons[s], n); note != NULL; note = note->same_point)
      longest = MAX (longest, get_rest (self, note));
  return longest;
}

static StringPlace
get_string_place (TuningMonochord *self, guint s, gint width, gint height)
{
  const guint row = s == DOWNWARD && self->buttons[UPWARD]->len > 0 ? 1 : 0;      /* 0 = at the top */
  const gdouble row_height = (height - LEGEND_HEIGHT) / MAX (get_n_visible (self), 1);
  const gint button_height = get_button_size (self, s).height;
  const gdouble label_space = get_label_height (self, s) + 2.0 * MARGIN;
  const gdouble line_length = CLAMP (row_height - label_space - BODY_HEIGHT - button_height - 4.0 * MARGIN,
                                     MIN_LINE_LENGTH, MAX_LINE_LENGTH);
  StringPlace place;

  place.left     = STRING_MARGIN;
  place.right    = width - STRING_MARGIN;
  place.label_y  = LEGEND_HEIGHT + row * row_height + (row_height - label_space - BODY_HEIGHT - line_length - button_height) / 2.0;
  place.body_top = place.label_y + label_space;
  place.string_y = round (place.body_top + BODY_HEIGHT / 2.0);
  place.button_y = place.body_top + BODY_HEIGHT + line_length;

  place.longest  = get_longest (self, s);
  place.is_mirrored = s == DOWNWARD;
  return place;
}

/* The place of a rest on the screen: x of the point. */
static gdouble
get_rest_x (const StringPlace *place, gdouble rest)
{
  const gdouble pixels = (place->right - place->left) * MIN (rest / place->longest, 1.0);

  return place->is_mirrored ? place->left + pixels : place->right - pixels;
}

/* Where the finger must be for a note. */
static gdouble
get_note_x (const TuningMonochord *self, const StringPlace *place, const TuningNote *note)
{
  return get_rest_x (place, get_rest (self, note));
}

static gdouble
get_cursor_x (const TuningMonochord *self, guint s, const StringPlace *place)
{
  return get_rest_x (place, self->cursor[s]);
}

/* The centers of the buttons: as near as possible to the points on the string, but without touching.
 * Free the array with g_free(). */
static gdouble *
get_button_centers (TuningMonochord *self, guint s, const StringPlace *place, gint width)
{
  const guint n_buttons = self->buttons[s]->len;
  const gint button_width = get_button_size (self, s).width;
  const gdouble step = button_width + DISTANCE;
  gdouble *centers = g_new (gdouble, n_buttons + 1);

  for (guint n = 0; n < n_buttons; n++)
    centers[n] = get_note_x (self, place, get_note (self->buttons[s], n));

  /* First away from the start: a button that would touch the one before moves on. Then back: brings
   * the buttons back that are now outside of the widget. */
  for (guint pass = 0; pass < 2; pass++)
    if ((pass == 0) != place->is_mirrored)
      {
        gdouble smallest = MARGIN + button_width / 2.0;

        for (guint n = 0; n < n_buttons; n++)      /* from left to right */
          {
            centers[n] = MAX (centers[n], smallest);
            smallest = centers[n] + step;
          }
      }
    else
      {
        gdouble largest = width - MARGIN - button_width / 2.0;

        for (guint n = n_buttons; n-- > 0; )       /* from right to left */
          {
            centers[n] = MIN (centers[n], largest);
            largest = centers[n] - step;
          }
      }
  return centers;
}


/* ---------- values of the cursor ---------- */

/* The scale of the tuning: cents = cents_factor * log (ratio) and frequency = fundamental * ratio.
 * Both are calculated from the notes, so they fit to every tuning. */
static void
get_scale (TuningMonochord *self, gdouble *cents_factor, gdouble *fundamental)
{
  *cents_factor = *fundamental = 0.0;

  for (guint n = 0; n < self->notes->len; n++)
    {
      const TuningNote *note = g_ptr_array_index (self->notes, n);

      *fundamental = note->frequency / note->ratio;
      if (*cents_factor == 0.0 && fabs (log (note->ratio)) > 1e-6)      /* not possible with 0 */
        *cents_factor = note->cents / log (note->ratio);
    }
}

/* Adds a number to the text; a very large or very small one as e.g. 1.9175e+07. */
static void
append_number (GString *text, const gchar *title, gdouble value, const gchar *unit)
{
  g_string_append_printf (text, value < 1e5 && value >= 0.001 ? "%s%.4f%s" : "%s%.4e%s", title, value, unit);
}

/* Writes the values of the cursor above the string. */
static void
update_label (TuningMonochord *self, guint s)
{
  const TuningNote *nearest = NULL;
  gdouble smallest_interval = G_MAXDOUBLE;
  gdouble cents_factor, fundamental;

  const gdouble rest     = MIN (self->cursor[s], get_longest (self, s));
  const gdouble ratio    = rest_to_ratio (self, s, rest);
  const gdouble distance = get_distance (self, rest);

  /* the nearest note: the smallest interval, not the smallest distance in pixels */
  for (guint n = 0; n < self->buttons[s]->len; n++)
    for (const TuningNote *note = get_note (self->buttons[s], n); note != NULL; note = note->same_point)
      {
        const gdouble interval = fabs (log (ratio / get_ratio (self, note)));

        if (interval < smallest_interval)
          {
            smallest_interval = interval;
            nearest = note;
          }
      }

  if (nearest == NULL)      /* the string is hidden */
    return;

  get_scale (self, &cents_factor, &fundamental);

  GString *text = g_string_new ("Cursor:");

  /* "+ 0.0" makes 0 from -0, which would be written as "-0.00" */
  gchar buffer[G_ASCII_DTOSTR_BUF_SIZE];
  g_string_append_printf (text, "  distance %s", g_ascii_formatd (buffer, sizeof (buffer),
                                                                 tuning_note_get_distance_format (distance), distance));
  append_number (text, "   ratio ", ratio, "");
  g_string_append_printf (text, "   %.2f ct", cents_factor * log (ratio) + 0.0);
  append_number (text, "   ", fundamental * ratio, " Hz");
  g_string_append_printf (text, "   nearest note: %s (%+.2f ct)",
                          self->before ? nearest->chain_name : nearest->name,
                          cents_factor * log (ratio / get_ratio (self, nearest)) + 0.0);

  gtk_label_set_text (GTK_LABEL (self->labels[s]), text->str);
  g_string_free (text, TRUE);
}


/* ---------- size of the widget ---------- */

static void
tuning_monochord_measure (GtkWidget *widget, GtkOrientation orientation, gint for_size G_GNUC_UNUSED,
                          gint *minimum, gint *natural, gint *minimum_baseline, gint *natural_baseline)
{
  TuningMonochord *self = TUNING_MONOCHORD (widget);
  gdouble needed = 0.0;

  for (guint s = 0; s < N_STRINGS; s++)
    {
      const GtkRequisition size = get_button_size (self, s);

      if (orientation == GTK_ORIENTATION_HORIZONTAL)      /* all buttons next to each other */
        needed = MAX (needed, 2.0 * MARGIN + self->buttons[s]->len * (size.width + DISTANCE));
      else                                                /* both strings get the same height */
        needed = MAX (needed, get_n_visible (self) * (get_label_height (self, s) + BODY_HEIGHT + MIN_LINE_LENGTH
                                                            + size.height + 6.0 * MARGIN));
    }

  if (orientation == GTK_ORIENTATION_VERTICAL)
    needed += LEGEND_HEIGHT;

  *minimum = *natural = (gint) ceil (needed);
  *minimum_baseline = *natural_baseline = -1;
}

static void
tuning_monochord_size_allocate (GtkWidget *widget, gint width, gint height, gint baseline G_GNUC_UNUSED)
{
  TuningMonochord *self = TUNING_MONOCHORD (widget);

  /* the line at the top: symbol, text, symbol, text */
  gdouble legend_x = STRING_MARGIN;
  for (guint n = 0; n < G_N_ELEMENTS (self->legends); n++)
    if (gtk_widget_get_visible (self->legends[n]))
      {
        GtkRequisition natural;

        gtk_widget_get_preferred_size (self->legends[n], NULL, &natural);
        self->symbol_x[n] = legend_x + 8.0;
        gtk_widget_allocate (self->legends[n], natural.width, (gint) LEGEND_HEIGHT, -1,
                             gsk_transform_translate (NULL, &GRAPHENE_POINT_INIT ((gfloat) (legend_x + SYMBOL_WIDTH), 0.0f)));
        legend_x += SYMBOL_WIDTH + natural.width + 25.0;
      }

  for (guint s = 0; s < N_STRINGS; s++)
    {
      const StringPlace place = get_string_place (self, s, width, height);
      const GtkRequisition size = get_button_size (self, s);
      gdouble *centers = get_button_centers (self, s, &place, width);

      if (gtk_widget_get_visible (self->labels[s]))
        gtk_widget_allocate (self->labels[s], width - 2 * (gint) STRING_MARGIN, get_label_height (self, s), -1,
                             gsk_transform_translate (NULL, &GRAPHENE_POINT_INIT ((gfloat) STRING_MARGIN,
                                                                                  (gfloat) round (place.label_y))));

      for (guint n = 0; n < self->buttons[s]->len; n++)
        {
          const gfloat x = (gfloat) round (centers[n] - size.width / 2.0);
          const gfloat y = (gfloat) round (place.button_y);

          gtk_widget_allocate (g_ptr_array_index (self->buttons[s], n), size.width, size.height, -1,
                               gsk_transform_translate (NULL, &GRAPHENE_POINT_INIT (x, y)));
        }
      g_free (centers);
    }
}


/* ---------- drawing ---------- */

static void
set_color (cairo_t *cr, const gchar *name)
{
  GdkRGBA color;

  gdk_rgba_parse (&color, name);
  gdk_cairo_set_source_rgba (cr, &color);
}

/* Draws the bridge as a green "Y": the string lies between the two arms, at string_y. */
static void
draw_bridge (cairo_t *cr, gdouble x, gdouble arm_width, gdouble top, gdouble string_y, gdouble bottom)
{
  cairo_save (cr);
  set_color (cr, "#1b7a3d");      /* green */
  cairo_set_line_width (cr, 4.0);
  cairo_set_line_cap (cr, CAIRO_LINE_CAP_ROUND);
  cairo_move_to (cr, x - arm_width, top);
  cairo_line_to (cr, x, string_y);
  cairo_line_to (cr, x + arm_width, top);
  cairo_move_to (cr, x, string_y);
  cairo_line_to (cr, x, bottom);
  cairo_stroke (cr);
  cairo_restore (cr);
}

/* Draws the cursor as a red line with a dot at the top. */
static void
draw_cursor (cairo_t *cr, gdouble x, gdouble top, gdouble bottom)
{
  cairo_save (cr);
  set_color (cr, "#b3261e");      /* red */
  cairo_rectangle (cr, x - 1.5, top, 3.0, bottom - top);
  cairo_fill (cr);
  cairo_arc (cr, x, top, 4.5, 0.0, 2.0 * G_PI);
  cairo_fill (cr);
  cairo_restore (cr);
}

/* Draws one string on its wood, and from every point on the string a line to its button. */
static void
draw_string (TuningMonochord *self, cairo_t *cr, guint s, gint width, gint height)
{
  const StringPlace place = get_string_place (self, s, width, height);

  if (self->buttons[s]->len == 0)
    return;

  set_color (cr, "#e6cfa8");      /* the wood */
  cairo_rectangle (cr, place.left - 8.0, place.body_top, place.right - place.left + 16.0, BODY_HEIGHT);
  cairo_fill (cr);

  set_color (cr, "#5a4630");      /* the string and its two fixed ends */
  cairo_move_to (cr, place.left, place.string_y);
  cairo_line_to (cr, place.right, place.string_y);
  cairo_stroke (cr);
  cairo_rectangle (cr, place.left - 3.0, place.body_top + 3.0, 3.0, BODY_HEIGHT - 6.0);
  cairo_rectangle (cr, place.right, place.body_top + 3.0, 3.0, BODY_HEIGHT - 6.0);
  cairo_fill (cr);

  gdouble *centers = get_button_centers (self, s, &place, width);

  set_color (cr, s == UPWARD ? "#2f6fb3" : "#c0650f");      /* blue or orange */

  /* the distance from the start to the cursor */
  const gdouble cursor_x = get_cursor_x (self, s, &place);

  cairo_set_line_width (cr, 4.0);
  cairo_move_to (cr, get_rest_x (&place, 1.0), place.string_y);
  cairo_line_to (cr, cursor_x, place.string_y);
  cairo_stroke (cr);
  cairo_set_line_width (cr, 1.5);

  for (guint n = 0; n < self->buttons[s]->len; n++)
    /* notes on the same button, e.g. 1a and 2a, have different points on the string */
    for (const TuningNote *note = get_note (self->buttons[s], n); note != NULL; note = note->same_point)
      {
        const gdouble x = get_note_x (self, &place, note);

        cairo_move_to (cr, x, place.string_y);
        cairo_line_to (cr, x, place.body_top + BODY_HEIGHT);
        cairo_line_to (cr, centers[n], place.button_y);
        cairo_stroke (cr);
        cairo_arc (cr, x, place.string_y, 4.0, 0.0, 2.0 * G_PI);
        cairo_fill (cr);
      }
  g_free (centers);

  /* the bridge is fixed at the start: upward at the left end, downward at the right end */
  draw_bridge (cr, get_rest_x (&place, 1.0), 10.0, place.body_top - 6.0, place.string_y, place.body_top + BODY_HEIGHT + 6.0);
  draw_cursor (cr, cursor_x, place.body_top - 4.0, place.body_top + BODY_HEIGHT + 4.0);
}

static void
tuning_monochord_snapshot (GtkWidget *widget, GtkSnapshot *snapshot)
{
  TuningMonochord *self = TUNING_MONOCHORD (widget);
  const gint width = gtk_widget_get_width (widget);
  const gint height = gtk_widget_get_height (widget);
  cairo_t *cr = gtk_snapshot_append_cairo (snapshot, &GRAPHENE_RECT_INIT (0, 0, width, height));

  cairo_set_line_width (cr, 1.5);
  for (guint s = 0; s < N_STRINGS; s++)
    draw_string (self, cr, s, width, height);

  /* the same symbols in the line at the top */
  if (gtk_widget_get_visible (self->legends[0]))
    {
      draw_bridge (cr, self->symbol_x[0], 6.0, 5.0, 13.0, LEGEND_HEIGHT - 4.0);
      draw_cursor (cr, self->symbol_x[1], 7.0, LEGEND_HEIGHT - 3.0);
    }
  cairo_destroy (cr);

  /* the buttons are drawn over the lines */
  GTK_WIDGET_CLASS (tuning_monochord_parent_class)->snapshot (widget, snapshot);
}


/* ---------- moving the cursor ---------- */

/* Puts the cursor of the dragged string to the place x of the mouse. */
static void
move_cursor_to (TuningMonochord *self, gdouble x)
{
  const StringPlace place = get_string_place (self, self->dragged, gtk_widget_get_width (GTK_WIDGET (self)),
                                              gtk_widget_get_height (GTK_WIDGET (self)));

  /* at the end of the string the ratio would be infinite or 0, so the cursor stops before */
  const gdouble pixels = place.is_mirrored ? x - place.left : place.right - x;
  const gdouble all_pixels = MAX (place.right - place.left, 3.0);
  set_cursor (self, self->dragged, place.longest * CLAMP (pixels, 2.0, all_pixels) / all_pixels, FALSE);
}

/* The mouse button was pressed. On a point, the cursor goes exactly to this note. On another place, the
 * cursor goes to the mouse. */
static void
on_drag_begin (GtkGestureDrag *gesture, gdouble x, gdouble y, TuningMonochord *self)
{
  self->dragged = NO_STRING;
  self->pressed_button = NULL;

  for (guint s = 0; s < N_STRINGS; s++)
    {
      const StringPlace place = get_string_place (self, s, gtk_widget_get_width (GTK_WIDGET (self)),
                                                  gtk_widget_get_height (GTK_WIDGET (self)));

      if (self->buttons[s]->len > 0 && y >= place.body_top - 9.0 && y <= place.body_top + BODY_HEIGHT + 4.0)
        {
          GtkWidget *button = NULL;
          gdouble rest = 1.0, smallest_distance = SNAP_DISTANCE;

          self->dragged = s;
          for (guint n = 0; n < self->buttons[s]->len; n++)
            for (const TuningNote *note = get_note (self->buttons[s], n); note != NULL; note = note->same_point)
              if (fabs (x - get_note_x (self, &place, note)) < smallest_distance)
                {
                  smallest_distance = fabs (x - get_note_x (self, &place, note));
                  rest = get_rest (self, note);
                  button = g_ptr_array_index (self->buttons[s], n);
                }

          if (button == NULL)
            move_cursor_to (self, x);
          else
            {
              set_cursor (self, s, rest, TRUE);
              self->pressed_button = button;
            }
          break;
        }
    }

  /* not on a string: the mouse does nothing here */
  gtk_gesture_set_state (GTK_GESTURE (gesture),
                         self->dragged == NO_STRING ? GTK_EVENT_SEQUENCE_DENIED : GTK_EVENT_SEQUENCE_CLAIMED);
}

/* The mouse was moved while its button is pressed. */
static void
on_drag_update (GtkGestureDrag *gesture, gdouble offset_x, gdouble offset_y G_GNUC_UNUSED, TuningMonochord *self)
{
  gdouble start_x;

  if (self->dragged == NO_STRING || !gtk_gesture_drag_get_start_point (gesture, &start_x, NULL))
    return;
  if (fabs (offset_x) >= 1.0)      /* a click without moving keeps the exact place of the note */
    {
      self->pressed_button = NULL;      /* the cursor is moved: this is not a click on a note */
      move_cursor_to (self, start_x + offset_x);
    }
}

/* The mouse button was released. If it was pressed on a point and not moved, this is the same as a click on
 * the button of this note. */
static void
on_drag_end (GtkGestureDrag *gesture G_GNUC_UNUSED, gdouble offset_x G_GNUC_UNUSED, gdouble offset_y G_GNUC_UNUSED,
             TuningMonochord *self)
{
  GtkWidget *button = self->pressed_button;

  self->pressed_button = NULL;
  if (button != NULL)
    on_button_clicked (button, self);
}


/* ---------- creating and freeing ---------- */

static void
tuning_monochord_dispose (GObject *object)
{
  TuningMonochord *self = TUNING_MONOCHORD (object);

  for (guint s = 0; s < N_STRINGS; s++)
    {
      tuning_note_remove_buttons (self->buttons[s]);
      g_clear_pointer (&self->labels[s], gtk_widget_unparent);
    }
  for (guint n = 0; n < G_N_ELEMENTS (self->legends); n++)
    g_clear_pointer (&self->legends[n], gtk_widget_unparent);
  G_OBJECT_CLASS (tuning_monochord_parent_class)->dispose (object);
}

static void
tuning_monochord_finalize (GObject *object)
{
  TuningMonochord *self = TUNING_MONOCHORD (object);

  for (guint s = 0; s < N_STRINGS; s++)
    g_ptr_array_unref (self->buttons[s]);
  g_ptr_array_unref (self->notes);
  G_OBJECT_CLASS (tuning_monochord_parent_class)->finalize (object);
}

static void
tuning_monochord_class_init (TuningMonochordClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose       = tuning_monochord_dispose;
  object_class->finalize      = tuning_monochord_finalize;
  widget_class->measure       = tuning_monochord_measure;
  widget_class->size_allocate = tuning_monochord_size_allocate;
  widget_class->snapshot      = tuning_monochord_snapshot;

  note_clicked_signal = g_signal_new ("note-clicked", TUNING_MONOCHORD_TYPE, G_SIGNAL_RUN_LAST,
                                      0, NULL, NULL, NULL, G_TYPE_NONE, 1, G_TYPE_POINTER);
  cursor_moved_signal = g_signal_new ("cursor-moved", TUNING_MONOCHORD_TYPE, G_SIGNAL_RUN_LAST,
                                      0, NULL, NULL, NULL, G_TYPE_NONE, 2, G_TYPE_BOOLEAN, G_TYPE_BOOLEAN);
}

static void
tuning_monochord_init (TuningMonochord *self)
{
  self->notes = g_ptr_array_new_with_free_func (tuning_note_free);
  for (guint s = 0; s < N_STRINGS; s++)
    {
      self->buttons[s] = g_ptr_array_new ();
      self->start_ratio[s] = 1.0;
      self->cursor[s] = 1.0;      /* the first note */

      self->labels[s] = gtk_label_new (NULL);
      gtk_label_set_xalign (GTK_LABEL (self->labels[s]), 0.0);
      gtk_label_set_ellipsize (GTK_LABEL (self->labels[s]), PANGO_ELLIPSIZE_END);
      gtk_widget_set_visible (self->labels[s], FALSE);
      gtk_widget_set_parent (self->labels[s], GTK_WIDGET (self));
    }

  static const gchar *legend_texts[] = { "= bridge (start of the string)", "= cursor (move it with the mouse)" };
  for (guint n = 0; n < G_N_ELEMENTS (self->legends); n++)
    {
      self->legends[n] = gtk_label_new (legend_texts[n]);
      gtk_widget_set_visible (self->legends[n], FALSE);
      gtk_widget_set_parent (self->legends[n], GTK_WIDGET (self));
    }

  self->show = TUNING_NOTE_SHOW_DEFAULT;
  self->total_length = 1.0;
  self->dragged = NO_STRING;

  GtkGesture *drag = gtk_gesture_drag_new ();
  g_signal_connect (drag, "drag-begin", G_CALLBACK (on_drag_begin), self);
  g_signal_connect (drag, "drag-update", G_CALLBACK (on_drag_update), self);
  g_signal_connect (drag, "drag-end", G_CALLBACK (on_drag_end), self);
  gtk_widget_add_controller (GTK_WIDGET (self), GTK_EVENT_CONTROLLER (drag));      /* takes over the gesture */
}


/* ---------- public functions ---------- */

GtkWidget *
tuning_monochord_new (void)
{
  return g_object_new (TUNING_MONOCHORD_TYPE, NULL);
}

guint
tuning_monochord_set_notes (TuningMonochord *self, GPtrArray *notes)
{
  g_return_val_if_fail (TUNING_IS_MONOCHORD (self), 0);
  g_return_val_if_fail (notes != NULL, 0);

  for (guint s = 0; s < N_STRINGS; s++)      /* first the buttons, because they use the old notes */
    tuning_note_remove_buttons (self->buttons[s]);
  g_ptr_array_unref (self->notes);
  self->notes = notes;
  tuning_note_set_positions (notes);
  return create_buttons (self);
}

void
tuning_monochord_set_before (TuningMonochord *self, gboolean before)
{
  g_return_if_fail (TUNING_IS_MONOCHORD (self));

  self->before = before;
  create_buttons (self);      /* the order can be different */
}

void
tuning_monochord_set_total_length (TuningMonochord *self, gdouble total_length)
{
  g_return_if_fail (TUNING_IS_MONOCHORD (self));
  g_return_if_fail (total_length > 0.0);

  self->total_length = total_length;
  create_buttons (self);      /* the places are the same, but the buttons show other distances */
}

gdouble
tuning_monochord_get_cursor_frequency (TuningMonochord *self, gboolean upward)
{
  g_return_val_if_fail (TUNING_IS_MONOCHORD (self), 0.0);

  const guint s = upward ? UPWARD : DOWNWARD;
  gdouble cents_factor, fundamental;

  get_scale (self, &cents_factor, &fundamental);
  return fundamental * rest_to_ratio (self, s, MIN (self->cursor[s], get_longest (self, s)));
}

void
tuning_monochord_set_hidden (TuningMonochord *self, gboolean upward, gboolean hidden)
{
  g_return_if_fail (TUNING_IS_MONOCHORD (self));

  self->is_hidden[upward ? UPWARD : DOWNWARD] = hidden;
  create_buttons (self);
}

void
tuning_monochord_set_show (TuningMonochord *self, TuningNoteShow show)
{
  g_return_if_fail (TUNING_IS_MONOCHORD (self));

  self->show = show;
  for (guint s = 0; s < N_STRINGS; s++)
    for (guint n = 0; n < self->buttons[s]->len; n++)
      tuning_note_button_set_show (g_ptr_array_index (self->buttons[s], n), show);
}
