#include <math.h>
#include "tuning_circle.h"

#define MAX_NOTES  60          /* on each circle; more buttons would need a very large circle */
#define MAX_SAME   3           /* notes that are written on the same button */
#define DISTANCE   6.0         /* free space between two buttons */
#define MARGIN     4.0         /* free space around the outer circle */
#define MIN_BAR_LENGTH  80.0   /* the space for the largest bar is never smaller */

struct _TuningCircle
{
  GtkWidget         parent_instance;

  GPtrArray        *notes;     /* TuningCircleNote *, owns them */
  GPtrArray        *outer;     /* GtkWidget *, the buttons of the upward notes */
  GPtrArray        *inner;     /* GtkWidget *, the buttons of the downward notes */
  TuningCircleView  view;
  TuningCircleBarLength bar_length;
  TuningCircleShow  show;
  TuningCircleOrder outer_order;
  TuningCircleOrder inner_order;
  gboolean          outer_is_hidden;
  gboolean          inner_is_hidden;

  gdouble           outer_radius;      /* calculated in size_allocate, used in snapshot */
  gdouble           inner_radius;
};

G_DEFINE_FINAL_TYPE (TuningCircle, tuning_circle, GTK_TYPE_WIDGET)

static guint note_clicked_signal;


/* ---------- notes ---------- */

TuningCircleNote *
tuning_circle_note_new (gboolean is_upward, const gchar *chain_name, const gchar *name,
                        gdouble chain_ratio, gdouble chain_cents, gdouble ratio, gdouble cents, gdouble frequency)
{
  TuningCircleNote *note = g_new0 (TuningCircleNote, 1);

  note->is_upward   = is_upward;
  note->chain_name  = g_strdup (chain_name);
  note->name        = g_strdup (name);
  note->chain_ratio = chain_ratio;
  note->chain_cents = chain_cents;
  note->ratio       = ratio;
  note->cents       = cents;
  note->frequency   = frequency;

  /* frequency / ratio is the fundamental frequency */
  note->chain_frequency = frequency / ratio * chain_ratio;
  return note;
}

void
tuning_circle_note_free (gpointer data)
{
  TuningCircleNote *note = data;

  while (note != NULL)
    {
      TuningCircleNote *next = note->same_point;

      g_free (note->chain_name);
      g_free (note->name);
      g_free (note);
      note = next;
    }
}

void
tuning_circle_note_add_same_point (TuningCircleNote *note, TuningCircleNote *other)
{
  while (note->same_point != NULL)      /* go to the last note of the button */
    note = note->same_point;
  note->same_point = other;
}

/* One value of a note as text, without the unit. */
static void
append_value (GString *text, const TuningCircleNote *note, TuningCircleShow value)
{
  gchar buffer[G_ASCII_DTOSTR_BUF_SIZE];

  if (value == TUNING_CIRCLE_SHOW_CHAIN_NAME)
    g_string_append (text, note->chain_name);
  else if (value == TUNING_CIRCLE_SHOW_NAME)
    g_string_append (text, note->name);
  else if (value == TUNING_CIRCLE_SHOW_CHAIN_RATIO)
    g_string_append (text, g_ascii_formatd (buffer, sizeof (buffer), "%.5g", note->chain_ratio));
  else if (value == TUNING_CIRCLE_SHOW_RATIO)
    g_string_append (text, g_ascii_formatd (buffer, sizeof (buffer), "%.4f", note->ratio));
  else if (value == TUNING_CIRCLE_SHOW_CHAIN_CENTS)
    g_string_append (text, g_ascii_formatd (buffer, sizeof (buffer), "%.2f", note->chain_cents));
  else if (value == TUNING_CIRCLE_SHOW_CENTS)
    g_string_append (text, g_ascii_formatd (buffer, sizeof (buffer), "%.2f", note->cents));
  else if (value == TUNING_CIRCLE_SHOW_FREQUENCY)
    g_string_append (text, g_ascii_formatd (buffer, sizeof (buffer), "%.2f", note->frequency));
  else      /* a long chain gives very large or very small numbers: then e.g. 1.9175e+07 */
    g_string_append (text, g_ascii_formatd (buffer, sizeof (buffer),
                                            note->chain_frequency < 1e6 && note->chain_frequency >= 0.1 ? "%.2f" : "%.4e",
                                            note->chain_frequency));
}

gchar *
tuning_circle_note_to_text (const TuningCircleNote *note, TuningCircleShow show)
{
  static const struct { TuningCircleShow value; const gchar *unit; } lines[] = {
    { TUNING_CIRCLE_SHOW_CHAIN_NAME,      " before"    },
    { TUNING_CIRCLE_SHOW_NAME,            ""           },
    { TUNING_CIRCLE_SHOW_CHAIN_RATIO,     " before"    },
    { TUNING_CIRCLE_SHOW_RATIO,           ""           },
    { TUNING_CIRCLE_SHOW_CHAIN_CENTS,     " ct before" },
    { TUNING_CIRCLE_SHOW_CENTS,           " ct"        },
    { TUNING_CIRCLE_SHOW_CHAIN_FREQUENCY, " Hz before" },
    { TUNING_CIRCLE_SHOW_FREQUENCY,       " Hz"        },
  };
  GString *text = g_string_new (NULL);

  for (guint n = 0; n < G_N_ELEMENTS (lines); n++)
    {
      guint count = 0;

      if (!(show & lines[n].value))
        continue;
      if (text->len > 0)
        g_string_append_c (text, '\n');

      /* the notes on the same button: "0 / 1a"; more than MAX_SAME would make it too wide */
      for (const TuningCircleNote *same = note; same != NULL && count <= MAX_SAME; same = same->same_point, count++)
        {
          if (count > 0)
            g_string_append (text, " / ");
          if (count < MAX_SAME)
            append_value (text, same, lines[n].value);
          else
            g_string_append (text, "…");
        }
      g_string_append (text, lines[n].unit);
    }

  return g_string_free (text, FALSE);
}


/* ---------- buttons ---------- */

static void
on_button_clicked (GtkButton *button, TuningCircle *self)
{
  g_signal_emit (self, note_clicked_signal, 0, g_object_get_data (G_OBJECT (button), "note"));
}

/* Writes the wanted values on one button. */
static void
update_button_text (TuningCircle *self, GtkWidget *button)
{
  gchar *text = tuning_circle_note_to_text (g_object_get_data (G_OBJECT (button), "note"), self->show);

  gtk_label_set_text (GTK_LABEL (gtk_button_get_child (GTK_BUTTON (button))), text);
  g_free (text);
}

static void
add_button (TuningCircle *self, TuningCircleNote *note)
{
  GtkWidget *button = gtk_button_new ();
  GtkWidget *label = gtk_label_new (NULL);

  gtk_label_set_justify (GTK_LABEL (label), GTK_JUSTIFY_CENTER);
  gtk_button_set_child (GTK_BUTTON (button), label);
  gtk_widget_add_css_class (button, "tuning-note");
  gtk_widget_add_css_class (button, note->is_upward ? "tuning-note-up" : "tuning-note-down");

  g_object_set_data (G_OBJECT (button), "note", note);      /* belongs to self->notes */
  update_button_text (self, button);
  g_signal_connect (button, "clicked", G_CALLBACK (on_button_clicked), self);

  gtk_widget_set_parent (button, GTK_WIDGET (self));
  g_ptr_array_add (note->is_upward ? self->outer : self->inner, button);
}

static void
remove_buttons (GPtrArray *buttons)
{
  for (guint n = 0; n < buttons->len; n++)
    gtk_widget_unparent (g_ptr_array_index (buttons, n));      /* also frees the button */
  g_ptr_array_set_size (buttons, 0);
}


/* TRUE if bars are visible and their length is the size before transposition. */
static gboolean
uses_chain (const TuningCircle *self)
{
  return self->view != TUNING_CIRCLE_VIEW_CIRCLES && self->bar_length == TUNING_CIRCLE_BAR_CHAIN_CENTS;
}

/* The value that the length of the bar shows. */
static gdouble
get_bar_value (const TuningCircle *self, const TuningCircleNote *note)
{
  return uses_chain (self) ? note->chain_cents : note->cents;
}

/* For g_ptr_array_sort_with_data(): negative = a comes before b. */
static gint
compare_notes (gconstpointer a, gconstpointer b, gpointer data)
{
  const TuningCircleNote *x = *(TuningCircleNote * const *) a;
  const TuningCircleNote *y = *(TuningCircleNote * const *) b;
  const TuningCircle *self = data;

  /* first all notes of the outer circle, then those of the inner circle */
  if (x->is_upward != y->is_upward)
    return x->is_upward ? -1 : 1;

  /* now both notes are on the same circle */
  const TuningCircleOrder order = x->is_upward ? self->outer_order : self->inner_order;

  if (order != TUNING_CIRCLE_BY_STEPS)
    {
      if (x->is_first != y->is_first)
        return x->is_first ? -1 : 1;

      /* bars are sorted by their length */
      const gdouble x_value = uses_chain (self) ? x->chain_ratio : x->ratio;
      const gdouble y_value = uses_chain (self) ? y->chain_ratio : y->ratio;
      if (x_value != y_value)
        return (x_value < y_value) == (order == TUNING_CIRCLE_ASCENDING) ? -1 : 1;
    }
  return x->position < y->position ? -1 : x->position > y->position ? 1 : 0;
}

/* Sorts the notes and creates all buttons again. A hidden circle gets no buttons. Returns the
 * number of notes that have no place because there are more than MAX_NOTES. */
static guint
create_buttons (TuningCircle *self)
{
  guint n_upward = 0, n_downward = 0;
  guint n_hidden = 0;

  remove_buttons (self->outer);
  remove_buttons (self->inner);
  g_ptr_array_sort_with_data (self->notes, compare_notes, self);

  for (guint n = 0; n < self->notes->len; n++)
    {
      TuningCircleNote *note = g_ptr_array_index (self->notes, n);

      const guint place = note->is_upward ? n_upward++ : n_downward++;

      if (place >= MAX_NOTES)
        n_hidden++;
      else if (!(note->is_upward ? self->outer_is_hidden : self->inner_is_hidden))
        add_button (self, note);
    }

  gtk_widget_queue_resize (GTK_WIDGET (self));
  return n_hidden;
}


/* ---------- size and place of the buttons ---------- */

/* The size of the buttons. All buttons get the same size, the size of the largest one. Only a
 * button with more than one note ("0 / 1a") can be wider. */
typedef struct
{
  gint width;
  gint height;
} ButtonSize;

static gint
get_width (GtkWidget *button, ButtonSize size)
{
  const TuningCircleNote *note = g_object_get_data (G_OBJECT (button), "note");
  GtkRequisition natural;

  if (note->same_point == NULL)
    return size.width;

  gtk_widget_get_preferred_size (button, NULL, &natural);
  return MAX (size.width, natural.width);
}

static ButtonSize
get_button_size (TuningCircle *self)
{
  ButtonSize size = { 0, 0 };

  for (GtkWidget *child = gtk_widget_get_first_child (GTK_WIDGET (self)); child != NULL;
       child = gtk_widget_get_next_sibling (child))
    {
      const TuningCircleNote *note = g_object_get_data (G_OBJECT (child), "note");
      GtkRequisition natural;

      gtk_widget_get_preferred_size (child, NULL, &natural);
      if (note->same_point == NULL)
        size.width = MAX (size.width, natural.width);
      size.height = MAX (size.height, natural.height);
    }
  return size;
}

/* The place of button number n on a circle; (0, 0) is the center. direction: 1 = clockwise,
 * -1 = counterclockwise. */
static void
get_place (guint n, guint n_buttons, gdouble radius, gint direction, gdouble *x, gdouble *y)
{
  const gdouble angle = direction * 2.0 * G_PI * n / n_buttons;      /* 0 = top */

  *x =  radius * sin (angle);
  *y = -radius * cos (angle);
}

/* TRUE if a button of circle "a" touches a button of circle "b", which can be the same circle. */
static gboolean
buttons_touch (GPtrArray *a, gdouble radius_a, gint direction_a,
               GPtrArray *b, gdouble radius_b, gint direction_b, ButtonSize size)
{
  /* only the first button of a circle can be wider */
  const gint wide_a = a->len > 0 ? get_width (g_ptr_array_index (a, 0), size) : 0;
  const gint wide_b = b->len > 0 ? get_width (g_ptr_array_index (b, 0), size) : 0;

  for (guint m = 0; m < a->len; m++)
    for (guint n = a == b ? m + 1 : 0; n < b->len; n++)
      {
        const gdouble width = ((m == 0 ? wide_a : size.width) + (n == 0 ? wide_b : size.width)) / 2.0;
        gdouble xa, ya, xb, yb;

        get_place (m, a->len, radius_a, direction_a, &xa, &ya);
        get_place (n, b->len, radius_b, direction_b, &xb, &yb);
        if (fabs (xa - xb) < width + DISTANCE && fabs (ya - yb) < size.height + DISTANCE)
          return TRUE;
      }
  return FALSE;
}

/* The smallest circles on which no button touches another one: makes them larger step by step. */
static void
get_smallest_radii (TuningCircle *self, ButtonSize size, gdouble *outer, gdouble *inner)
{
  *inner = MAX (size.width, size.height) * 0.8;
  while (buttons_touch (self->inner, *inner, -1, self->inner, *inner, -1, size))
    *inner += 5.0;

  *outer = *inner + size.height;
  while (buttons_touch (self->outer, *outer, 1, self->outer, *outer, 1, size) ||
         buttons_touch (self->outer, *outer, 1, self->inner, *inner, -1, size))
    *outer += 5.0;
}

/* ---------- bars ---------- */

/* The place of one group of bars: a row of vertical bars or a column of horizontal bars. "Along"
 * is the direction from one bar to the next one: x for vertical bars, y for horizontal bars. The
 * bars grow in the other direction. */
typedef struct
{
  gdouble first;               /* along: the center of the first bar */
  gdouble step;                /* along: from one bar to the next one */
  gdouble thickness;           /* along: the size of a bar */
  gdouble button_start;        /* the place of the buttons */
  gdouble lowest_end;          /* the place of the lowest value, next to the buttons */
  gdouble highest_end;         /* the place of the highest value */
} BarGroup;

/* The width that the buttons of a group need. */
static gint
get_group_width (GPtrArray *buttons, ButtonSize size)
{
  /* only the first button of a group can be wider */
  return buttons->len > 0 ? get_width (g_ptr_array_index (buttons, 0), size) : 0;
}

static gint
get_n_groups (TuningCircle *self)
{
  return (self->outer->len > 0 ? 1 : 0) + (self->inner->len > 0 ? 1 : 0);
}

/* The place of the upward (outer) or downward (inner) notes, if the widget has this size. */
static BarGroup
get_bar_group (TuningCircle *self, GPtrArray *buttons, gint width, gint height, ButtonSize size)
{
  const gboolean is_horizontal = self->view == TUNING_CIRCLE_VIEW_HORIZONTAL_BARS;
  const gint number = buttons == self->inner && self->outer->len > 0 ? 1 : 0;      /* 0 = first group */
  const gdouble along = is_horizontal ? height : width;
  const gdouble space = (gdouble) (is_horizontal ? width : height) / MAX (get_n_groups (self), 1);
  BarGroup group;

  group.thickness = is_horizontal ? size.height : get_group_width (buttons, size);

  const gdouble smallest_step = group.thickness + DISTANCE;
  group.step  = CLAMP (along / MAX (buttons->len, 1), smallest_step, smallest_step * 1.5);
  group.first = along / 2.0 - group.step * (buttons->len - 1.0) / 2.0;

  if (is_horizontal)      /* from left to right: button, bar */
    {
      group.button_start = number * space + MARGIN;
      group.lowest_end   = group.button_start + get_group_width (buttons, size) + MARGIN;
      group.highest_end  = (number + 1) * space - 2.0 * MARGIN;
    }
  else                    /* from top to bottom: bar, button */
    {
      group.button_start = (number + 1) * space - MARGIN - size.height;
      group.lowest_end   = group.button_start - MARGIN;
      group.highest_end  = number * space + 2.0 * MARGIN;
    }
  return group;
}

/* The smallest and the largest bar value (in cents) of one group, and always 0. */
static void
get_cents_range (TuningCircle *self, GPtrArray *buttons, gdouble *lowest, gdouble *highest)
{
  *lowest = *highest = 0.0;

  for (guint n = 0; n < buttons->len; n++)
    {
      const gdouble value = get_bar_value (self, g_object_get_data (g_ptr_array_index (buttons, n), "note"));

      *lowest  = MIN (*lowest,  value);
      *highest = MAX (*highest, value);
    }
}

/* How long one cent is on the screen. Both groups use the same scale, so their bars can be compared:
 * the group that needs more space decides. */
static gdouble
get_bar_scale (TuningCircle *self, gint width, gint height, ButtonSize size)
{
  GPtrArray *groups[] = { self->outer, self->inner };
  gdouble scale = G_MAXDOUBLE;

  for (guint g = 0; g < G_N_ELEMENTS (groups); g++)
    {
      const BarGroup group = get_bar_group (self, groups[g], width, height, size);
      gdouble lowest, highest;

      get_cents_range (self, groups[g], &lowest, &highest);
      if (highest > lowest)      /* FALSE for a hidden group, or if there is only the unison */
        scale = MIN (scale, fabs (group.highest_end - group.lowest_end) / (highest - lowest));
    }
  return scale < G_MAXDOUBLE ? scale : 0.0;
}

static void
place_bar_buttons (TuningCircle *self, GPtrArray *buttons, gint width, gint height, ButtonSize size)
{
  const BarGroup group = get_bar_group (self, buttons, width, height, size);
  const gint button_width = get_group_width (buttons, size);

  for (guint n = 0; n < buttons->len; n++)
    {
      const gdouble start = group.first + n * group.step - group.thickness / 2.0;
      const gboolean is_horizontal = self->view == TUNING_CIRCLE_VIEW_HORIZONTAL_BARS;
      const gdouble x = is_horizontal ? group.button_start : start;
      const gdouble y = is_horizontal ? start : group.button_start;

      gtk_widget_allocate (g_ptr_array_index (buttons, n), button_width, size.height, -1,
                           gsk_transform_translate (NULL, &GRAPHENE_POINT_INIT ((gfloat) round (x), (gfloat) round (y))));
    }
}

/* Draws the bars of one group. The length of a bar is the size in cents, starting at the line of 0. */
static void
draw_bars (TuningCircle *self, cairo_t *cr, GPtrArray *buttons, gint width, gint height,
           ButtonSize size, const GdkRGBA *line_color, const gchar *bar_color)
{
  const BarGroup group = get_bar_group (self, buttons, width, height, size);
  const gboolean is_horizontal = self->view == TUNING_CIRCLE_VIEW_HORIZONTAL_BARS;
  gdouble lowest, highest;
  GdkRGBA color;

  if (buttons->len == 0)
    return;

  /* "scale" is negative for vertical bars, because upward on the screen y becomes smaller */
  get_cents_range (self, buttons, &lowest, &highest);
  const gdouble scale = get_bar_scale (self, width, height, size) * (is_horizontal ? 1.0 : -1.0);
  const gdouble zero  = group.lowest_end - lowest * scale;      /* lowest is 0 or negative */

  gdk_rgba_parse (&color, bar_color);
  gdk_cairo_set_source_rgba (cr, &color);
  for (guint n = 0; n < buttons->len; n++)
    {
      const TuningCircleNote *note = g_object_get_data (g_ptr_array_index (buttons, n), "note");
      const gdouble start  = round (group.first + n * group.step - group.thickness / 2.0);
      const gdouble length = get_bar_value (self, note) * scale;

      if (is_horizontal)
        cairo_rectangle (cr, zero, start, length, group.thickness);
      else
        cairo_rectangle (cr, start, zero, group.thickness, length);
      cairo_fill (cr);
    }

  /* the line of 0 cents */
  const gdouble line_start = group.first - group.step / 2.0;
  const gdouble line_end   = group.first + (buttons->len - 0.5) * group.step;

  gdk_cairo_set_source_rgba (cr, line_color);
  cairo_move_to (cr, is_horizontal ? zero : line_start, is_horizontal ? line_start : zero);
  cairo_line_to (cr, is_horizontal ? zero : line_end,   is_horizontal ? line_end   : zero);
  cairo_stroke (cr);
}

/* A click on a bar is the same as a click on its button. */
static void
on_released (GtkGestureClick *gesture G_GNUC_UNUSED, gint n_press G_GNUC_UNUSED, gdouble x, gdouble y,
             TuningCircle *self)
{
  GPtrArray *groups[] = { self->outer, self->inner };

  if (self->view == TUNING_CIRCLE_VIEW_CIRCLES)
    return;

  const gdouble along  = self->view == TUNING_CIRCLE_VIEW_HORIZONTAL_BARS ? y : x;
  const gdouble across = self->view == TUNING_CIRCLE_VIEW_HORIZONTAL_BARS ? x : y;

  for (guint g = 0; g < G_N_ELEMENTS (groups); g++)
    {
      const BarGroup group = get_bar_group (self, groups[g], gtk_widget_get_width (GTK_WIDGET (self)),
                                            gtk_widget_get_height (GTK_WIDGET (self)), get_button_size (self));

      if (across >= MIN (group.lowest_end, group.highest_end) && across <= MAX (group.lowest_end, group.highest_end))
        for (guint n = 0; n < groups[g]->len; n++)
          if (fabs (along - (group.first + n * group.step)) <= group.thickness / 2.0)
            {
              on_button_clicked (g_ptr_array_index (groups[g], n), self);
              return;
            }
    }
}


/* ---------- size of the widget ---------- */

static void
tuning_circle_measure (GtkWidget *widget, GtkOrientation orientation, gint for_size G_GNUC_UNUSED,
                       gint *minimum, gint *natural, gint *minimum_baseline, gint *natural_baseline)
{
  TuningCircle *self = TUNING_CIRCLE (widget);
  const ButtonSize size = get_button_size (self);
  gdouble outer, inner;

  *minimum_baseline = *natural_baseline = -1;

  if (self->view != TUNING_CIRCLE_VIEW_CIRCLES)
    {
      const gint outer_width = get_group_width (self->outer, size);
      const gint inner_width = get_group_width (self->inner, size);
      const gboolean is_horizontal = self->view == TUNING_CIRCLE_VIEW_HORIZONTAL_BARS;
      gdouble needed;

      if (orientation == GTK_ORIENTATION_HORIZONTAL)
        needed = is_horizontal ? get_n_groups (self) * (MIN_BAR_LENGTH + MAX (outer_width, inner_width) + 4.0 * MARGIN)
                               : MAX (self->outer->len * (outer_width + DISTANCE),
                                      self->inner->len * (inner_width + DISTANCE));
      else
        needed = is_horizontal ? MAX (self->outer->len, self->inner->len) * (size.height + DISTANCE)
                               : get_n_groups (self) * (MIN_BAR_LENGTH + size.height + 4.0 * MARGIN);

      *minimum = *natural = (gint) ceil (needed);
      return;
    }

  get_smallest_radii (self, size, &outer, &inner);

  /* without the outer circle, only the inner one needs space */
  *minimum = (gint) ceil (2.0 * ((self->outer->len > 0 ? outer : inner) + MARGIN))
           + (orientation == GTK_ORIENTATION_HORIZONTAL ? size.width : size.height);

  /* the button at the top can be wider than a very small circle */
  if (orientation == GTK_ORIENTATION_HORIZONTAL && self->outer->len > 0)
    *minimum = MAX (*minimum, get_width (g_ptr_array_index (self->outer, 0), size));

  *natural = *minimum;
}

/* Puts the buttons on one circle. */
static void
place_buttons (GPtrArray *buttons, gdouble center_x, gdouble center_y, gdouble radius,
               gint direction, ButtonSize size)
{
  for (guint n = 0; n < buttons->len; n++)
    {
      GtkWidget *button = g_ptr_array_index (buttons, n);
      const gint width = get_width (button, size);
      gdouble x, y;

      get_place (n, buttons->len, radius, direction, &x, &y);
      x += center_x - width / 2.0;
      y += center_y - size.height / 2.0;
      gtk_widget_allocate (button, width, size.height, -1,
                           gsk_transform_translate (NULL, &GRAPHENE_POINT_INIT ((gfloat) round (x), (gfloat) round (y))));
    }
}

static void
tuning_circle_size_allocate (GtkWidget *widget, gint width, gint height, gint baseline G_GNUC_UNUSED)
{
  TuningCircle *self = TUNING_CIRCLE (widget);
  const ButtonSize size = get_button_size (self);
  gdouble smallest_outer, smallest_inner;

  if (self->view != TUNING_CIRCLE_VIEW_CIRCLES)
    {
      place_bar_buttons (self, self->outer, width, height, size);
      place_bar_buttons (self, self->inner, width, height, size);
      return;
    }

  get_smallest_radii (self, size, &smallest_outer, &smallest_inner);

  /* use all the space; if the buttons touch then, the smallest circles are always correct */
  self->outer_radius = MAX (smallest_outer, MIN (width - size.width, height - size.height) / 2.0 - MARGIN);
  self->inner_radius = MAX (smallest_inner, self->outer_radius * 0.6);

  /* the inner circle is alone: it gets all the space */
  if (self->outer->len == 0)
    self->inner_radius = MAX (smallest_inner, MIN (width - size.width, height - size.height) / 2.0 - MARGIN);

  if (buttons_touch (self->outer, self->outer_radius, 1, self->inner, self->inner_radius, -1, size))
    {
      self->outer_radius = smallest_outer;
      self->inner_radius = smallest_inner;
    }

  place_buttons (self->outer, width / 2.0, height / 2.0, self->outer_radius,  1, size);
  place_buttons (self->inner, width / 2.0, height / 2.0, self->inner_radius, -1, size);
}


/* ---------- drawing ---------- */

/* Draws one circle and an arrow head between its first two buttons, which shows the direction. */
static void
draw_circle (cairo_t *cr, gdouble radius, gint direction, guint n_buttons)
{
  cairo_new_sub_path (cr);
  cairo_arc (cr, 0.0, 0.0, radius, 0.0, 2.0 * G_PI);
  cairo_stroke (cr);

  if (n_buttons < 2)
    return;

  cairo_save (cr);
  cairo_rotate (cr, direction * G_PI / n_buttons);      /* half of the way to the second button */
  cairo_translate (cr, 0.0, -radius);
  cairo_move_to (cr,  direction * 7.0,  0.0);
  cairo_line_to (cr, -direction * 5.0, -6.0);
  cairo_line_to (cr, -direction * 5.0,  6.0);
  cairo_close_path (cr);
  cairo_fill (cr);
  cairo_restore (cr);
}

static void
tuning_circle_snapshot (GtkWidget *widget, GtkSnapshot *snapshot)
{
  TuningCircle *self = TUNING_CIRCLE (widget);
  const gint width = gtk_widget_get_width (widget);
  const gint height = gtk_widget_get_height (widget);
  GdkRGBA color;

  cairo_t *cr = gtk_snapshot_append_cairo (snapshot, &GRAPHENE_RECT_INIT (0, 0, width, height));

  /* the text color fits to light and dark themes */
#if GTK_CHECK_VERSION (4, 10, 0)
  gtk_widget_get_color (widget, &color);
#else
  gtk_style_context_get_color (gtk_widget_get_style_context (widget), &color);      /* before GTK 4.10 */
#endif
  color.alpha *= 0.45f;
  gdk_cairo_set_source_rgba (cr, &color);
  cairo_set_line_width (cr, 1.5);
  if (self->view != TUNING_CIRCLE_VIEW_CIRCLES)
    {
      const ButtonSize size = get_button_size (self);

      draw_bars (self, cr, self->outer, width, height, size, &color, "#7fb0e6");      /* blue */
      draw_bars (self, cr, self->inner, width, height, size, &color, "#f0b36a");      /* orange */
    }
  else
    {
      cairo_translate (cr, width / 2.0, height / 2.0);
      if (self->outer->len > 0)
        draw_circle (cr, self->outer_radius, 1, self->outer->len);
      if (self->inner->len > 0)
        draw_circle (cr, self->inner_radius, -1, self->inner->len);
    }
  cairo_destroy (cr);

  /* the buttons are drawn over the circles */
  GTK_WIDGET_CLASS (tuning_circle_parent_class)->snapshot (widget, snapshot);
}


/* ---------- creating and freeing ---------- */

static void
tuning_circle_dispose (GObject *object)
{
  TuningCircle *self = TUNING_CIRCLE (object);

  remove_buttons (self->outer);
  remove_buttons (self->inner);
  G_OBJECT_CLASS (tuning_circle_parent_class)->dispose (object);
}

static void
tuning_circle_finalize (GObject *object)
{
  TuningCircle *self = TUNING_CIRCLE (object);

  g_ptr_array_unref (self->outer);
  g_ptr_array_unref (self->inner);
  g_ptr_array_unref (self->notes);
  G_OBJECT_CLASS (tuning_circle_parent_class)->finalize (object);
}

static void
tuning_circle_class_init (TuningCircleClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose       = tuning_circle_dispose;
  object_class->finalize      = tuning_circle_finalize;
  widget_class->measure       = tuning_circle_measure;
  widget_class->size_allocate = tuning_circle_size_allocate;
  widget_class->snapshot      = tuning_circle_snapshot;

  note_clicked_signal = g_signal_new ("note-clicked", TUNING_CIRCLE_TYPE, G_SIGNAL_RUN_LAST,
                                      0, NULL, NULL, NULL, G_TYPE_NONE, 1, G_TYPE_POINTER);
}

static void
tuning_circle_init (TuningCircle *self)
{
  self->notes = g_ptr_array_new_with_free_func (tuning_circle_note_free);
  self->outer = g_ptr_array_new ();
  self->inner = g_ptr_array_new ();
  self->show  = TUNING_CIRCLE_SHOW_NAME | TUNING_CIRCLE_SHOW_CENTS;

  GtkGesture *click = gtk_gesture_click_new ();
  g_signal_connect (click, "released", G_CALLBACK (on_released), self);
  gtk_widget_add_controller (GTK_WIDGET (self), GTK_EVENT_CONTROLLER (click));      /* takes over the gesture */
}


/* ---------- public functions ---------- */

GtkWidget *
tuning_circle_new (void)
{
  return g_object_new (TUNING_CIRCLE_TYPE, NULL);
}

guint
tuning_circle_set_notes (TuningCircle *self, GPtrArray *notes)
{
  g_return_val_if_fail (TUNING_IS_CIRCLE (self), 0);
  g_return_val_if_fail (notes != NULL, 0);

  remove_buttons (self->outer);      /* first the buttons, because they use the old notes */
  remove_buttons (self->inner);
  g_ptr_array_unref (self->notes);
  self->notes = notes;

  for (guint n = 0; n < notes->len; n++)
    ((TuningCircleNote *) g_ptr_array_index (notes, n))->position = n;

  return create_buttons (self);
}

void
tuning_circle_set_view (TuningCircle *self, TuningCircleView view)
{
  g_return_if_fail (TUNING_IS_CIRCLE (self));

  self->view = view;
  create_buttons (self);      /* the order can be different */
}

void
tuning_circle_set_bar_length (TuningCircle *self, TuningCircleBarLength bar_length)
{
  g_return_if_fail (TUNING_IS_CIRCLE (self));

  self->bar_length = bar_length;
  create_buttons (self);
}

void
tuning_circle_set_order (TuningCircle *self, gboolean upward, TuningCircleOrder order)
{
  g_return_if_fail (TUNING_IS_CIRCLE (self));

  TuningCircleOrder *current = upward ? &self->outer_order : &self->inner_order;

  if (*current == order)
    return;

  *current = order;
  create_buttons (self);
}

void
tuning_circle_set_hidden (TuningCircle *self, gboolean upward, gboolean hidden)
{
  g_return_if_fail (TUNING_IS_CIRCLE (self));

  if (upward)
    self->outer_is_hidden = hidden;
  else
    self->inner_is_hidden = hidden;
  create_buttons (self);
}

void
tuning_circle_set_show (TuningCircle *self, TuningCircleShow show)
{
  g_return_if_fail (TUNING_IS_CIRCLE (self));

  self->show = show;
  for (guint n = 0; n < self->outer->len; n++)
    update_button_text (self, g_ptr_array_index (self->outer, n));
  for (guint n = 0; n < self->inner->len; n++)
    update_button_text (self, g_ptr_array_index (self->inner, n));
}
