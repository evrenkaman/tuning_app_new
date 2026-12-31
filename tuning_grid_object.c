#include <math.h>
#include "tuning_grid_object.h"

#define TOLERANCE         1e-9      /* rounding errors must not remove an interval on a limit */
#define MAX_INTERVALS     10000     /* protect against typing mistakes in the configuration */
#define MAX_COMBINATIONS  100000
#define TOO_MANY_INTERVALS "too many intervals; use fewer main or extended intervals, or fewer generators"

struct _TuningGridObject
{
  TuningObject  parent_instance;

  GPtrArray    *generators;         /* TuningGenerator *, two or more: a, v, w ... */

  GPtrArray    *intervals;          /* TuningGridInterval *, owns them */
  GPtrArray    *ascending;          /* the same intervals in another order */
};

G_DEFINE_FINAL_TYPE (TuningGridObject, tuning_grid_object, TUNING_OBJECT_TYPE)

/* ---------- the calculation ---------- */

/* Generator number n: 0 is a, 1 is v, ... */
static TuningGenerator *
generator (TuningGridObject *self, guint n)
{
  return g_ptr_array_index (self->generators, n);
}

/* The value of v is the property "generative-interval" of TuningObject. This copies it to the
 * list; call it before the list is used. */
static void
update_second_generator (TuningGridObject *self)
{
  generator (self, 1)->value = tuning_object_get_generative_interval (TUNING_OBJECT (self));
}

static void
interval_free (gpointer data)
{
  TuningGridInterval *interval = data;

  g_free (interval->counts);
  g_free (interval->name);
  g_free (interval->chain_name);
  g_free (interval);
}

/* Adds the generators with a positive counter (sign is 1) or a negative counter (-1). The first
 * generator, a, comes last. */
static void
append_counts (TuningGridObject *self, GString *name, const gint *counts, gint sign)
{
  const guint N = self->generators->len;

  for (guint n = 1; n <= N; n++)
    {
      const gint count = counts[n % N] * sign;      /* n % N: 1, 2, ... and 0 at the end */

      if (count <= 0)
        continue;
      if (name->len > 0)
        g_string_append (name, sign > 0 ? " + " : " - ");
      else if (sign < 0)
        g_string_append_c (name, '-');
      g_string_append_printf (name, "%d%s", count, generator (self, n % N)->symbol);
    }
}

/* The positive counters come first, then the negative ones; a counter of 0 is left out:
 * "2v - 1a", "1a - 1v", "1v + 1w - 1a", "1v", "0". */
static gchar *
create_name (TuningGridObject *self, const gint *counts)
{
  GString *name = g_string_new (NULL);

  append_counts (self, name, counts, 1);
  append_counts (self, name, counts, -1);
  if (name->len == 0)
    g_string_append_c (name, '0');

  return g_string_free (name, FALSE);
}

/* The part of the list to which an interval belongs: 0, the other upward intervals, 1a, the other
 * downward intervals. */
static gint
get_part (const TuningGridInterval *interval)
{
  return (interval->group == TUNING_GRID_UPWARD ? 0 : 2) + (interval->is_only_a ? 0 : 1);
}

/* Order of the list "by steps": in every part, the intervals with few steps come first. */
static gint
compare_steps (gconstpointer a, gconstpointer b, gpointer data)
{
  const TuningGridInterval *x = *(TuningGridInterval * const *) a;
  const TuningGridInterval *y = *(TuningGridInterval * const *) b;
  const guint N = TUNING_GRID_OBJECT (data)->generators->len;
  const gint part = get_part (x);

  if (part != get_part (y))
    return part < get_part (y) ? -1 : 1;

  /* first compare v, then w ...: 1v, 2v ... upward and -1v, -2v ... downward */
  for (guint n = 1; n < N; n++)
    if (x->counts[n] != y->counts[n])
      return (x->counts[n] < y->counts[n]) == (x->group == TUNING_GRID_UPWARD) ? -1 : 1;

  /* then a: 1a, 2a ..., but 0, -1a, -2a ..., because 0 must be the first one */
  if (x->counts[0] != y->counts[0])
    return (x->counts[0] < y->counts[0]) == (part != 0) ? -1 : 1;
  return 0;
}

/* Order of the "ascending" list: in every part from small to large; 0 and 1a stay the first ones. */
static gint
compare_intervals (gconstpointer a, gconstpointer b)
{
  const TuningGridInterval *x = *(TuningGridInterval * const *) a;
  const TuningGridInterval *y = *(TuningGridInterval * const *) b;

  if (get_part (x) != get_part (y))
    return get_part (x) < get_part (y) ? -1 : 1;
  if (!x->is_only_a && fabs (x->ratio - y->ratio) > TOLERANCE * x->ratio)
    return x->ratio < y->ratio ? -1 : 1;
  return x->position < y->position ? -1 : 1;       /* only a, or the same ratio: like the other list */
}

/* Everything that the loops below need */
typedef struct
{
  TuningGridObject *self;
  gdouble           log_a;
  gdouble           lower, upper;                  /* logarithms of the limits */
  gboolean          lower_is_set, upper_is_set;
  gdouble           total_cent;
  gint              main_count;                    /* number of main intervals */
  gint              max_step;                      /* main + extended - 1, e.g. 6 for 7 + 0 */
  gint             *counts;                        /* the current counter of each generator */
  GPtrArray        *intervals;                     /* the results */
  const gchar      *problem;                       /* NULL: everything is correct */
} Calculation;

static void
add_interval (Calculation *c, gint i, gdouble chain, gdouble interval)
{
  const guint N = c->self->generators->len;
  TuningGridInterval *result = g_new0 (TuningGridInterval, 1);

  c->counts[0] = 0;                                 /* before transposition: without a */
  result->chain_name = create_name (c->self, c->counts);

  c->counts[0] = i;
  result->is_only_a = TRUE;
  result->group = i > 0 ? TUNING_GRID_DOWNWARD : TUNING_GRID_UPWARD;      /* if only a is used */
  for (guint n = 1; n < N; n++)
    {
      if (result->is_only_a && c->counts[n] != 0)
        {
          result->is_only_a = FALSE;
          result->group = c->counts[n] > 0 ? TUNING_GRID_UPWARD : TUNING_GRID_DOWNWARD;
        }

      /* main: 0 ... main_count - 1 */
      if (ABS (c->counts[n]) >= c->main_count)
        result->is_extended = TRUE;
    }

  result->counts      = g_memdup2 (c->counts, N * sizeof (gint));
  result->name        = create_name (c->self, c->counts);
  result->chain_ratio = exp (chain);
  result->ratio       = exp (interval);
  result->cents       = c->total_cent * interval / c->log_a;
  g_ptr_array_add (c->intervals, result);
}

/* The first and the last step of generator number n: its own steps, or -max_step and
 * max_step, e.g. -6 and 6. */
static void
get_steps (const Calculation *c, guint n, gint *lower, gint *upper)
{
  const TuningGenerator *current = generator (c->self, n);

  *lower = current->step_lower_is_set ? current->step_lower : -c->max_step;
  *upper = current->step_upper_is_set ? current->step_upper :  c->max_step;
}

/* All generators except a have their counter: looks for every i (how often a) that brings the
 * interval between the limits. "chain" is the logarithm of the interval without a. */
static void
add_steps_of_a (Calculation *c, gdouble chain)
{
  gint lower_step, upper_step;

  get_steps (c, 0, &lower_step, &upper_step);
  gdouble first = lower_step;
  gdouble last  = upper_step;

  if (c->lower_is_set && c->upper_is_set)
    {
      /* only these steps of a can bring the interval between the limits: skip all others */
      first = MAX (first, ceil  ((c->lower - chain) / c->log_a - TOLERANCE));
      last  = MIN (last,  floor ((c->upper - chain) / c->log_a + TOLERANCE));
    }

  for (gdouble i = first; i <= last && c->problem == NULL; i++)
    {
      gdouble interval = chain + i * c->log_a;

      if ((c->lower_is_set && interval < c->lower - TOLERANCE) ||
          (c->upper_is_set && interval > c->upper + TOLERANCE))
        continue;

      if (fabs (interval) < TOLERANCE)
        interval = 0.0;                       /* exactly the unison */

      if (c->intervals->len >= MAX_INTERVALS)
        c->problem = TOO_MANY_INTERVALS;
      else if (!isfinite (exp (interval)))
        c->problem = "the numbers become too large";
      else
        add_interval (c, (gint) i, chain, interval);
    }
}

/* The loop of generator number n. It calls itself for the next generator, so there are always as
 * many loops inside each other as there are generators. */
static void
loop_generator (Calculation *c, guint n, gdouble chain)
{
  if (n == c->self->generators->len)          /* no generator is left */
    {
      add_steps_of_a (c, chain);
      return;
    }

  const gdouble log_value = log (generator (c->self, n)->value);
  gint lower_step, upper_step;

  get_steps (c, n, &lower_step, &upper_step);

  for (gint k = lower_step; k <= upper_step && c->problem == NULL; k++)
    {
      c->counts[n] = k;
      loop_generator (c, n + 1, chain + k * log_value);
    }
}

static gboolean
tuning_grid_object_calculate_intervals (TuningObject *object, GError **error)
{
  TuningGridObject *self = TUNING_GRID_OBJECT (object);
  Calculation c = { 0 };

  update_second_generator (self);

  g_object_get (object,
                "interval-size-convention-lower-limit-is-set", &c.lower_is_set,
                "interval-size-convention-upper-limit-is-set", &c.upper_is_set, NULL);

  c.self       = self;
  c.log_a      = log (generator (self, 0)->value);
  c.lower      = log (tuning_object_get_interval_size_convention_lower_limit (object));
  c.upper      = log (tuning_object_get_interval_size_convention_upper_limit (object));
  c.total_cent = tuning_object_get_total_cent (object);

  if (c.lower_is_set && c.upper_is_set && c.lower >= c.upper)
    c.problem = "the upper limit must be greater than the lower limit";

  for (guint n = 0; n < self->generators->len; n++)
    {
      const TuningGenerator *current = generator (self, n);

      if (current->step_lower_is_set && current->step_upper_is_set && current->step_lower > current->step_upper)
        c.problem = "step lower must not be greater than step upper";
    }

  /* a larger number is not possible for the steps; if it is really used, there are too many
   * intervals anyway */
  c.main_count = (gint) MIN (tuning_object_get_number_of_main_intervals (object), TUNING_CONFIG_MAX_STEP);
  c.max_step   = c.main_count - 1
               + (gint) MIN (tuning_object_get_number_of_extended_intervals (object), TUNING_CONFIG_MAX_STEP);

  /* the number of combinations is known before: the steps of all generators after a, multiplied */
  gdouble combinations = 1.0;
  for (guint n = 1; n < self->generators->len; n++)
    {
      gint lower_step, upper_step;

      get_steps (&c, n, &lower_step, &upper_step);
      combinations *= MAX (0, upper_step - lower_step + 1);
    }
  if (c.problem == NULL && combinations > MAX_COMBINATIONS)
    c.problem = TOO_MANY_INTERVALS;

  c.counts    = g_new0 (gint, self->generators->len);
  c.intervals = g_ptr_array_new_with_free_func (interval_free);

  if (c.problem == NULL)
    loop_generator (&c, 1, 0.0);              /* 1: the first generator after a */

  g_free (c.counts);

  if (c.problem != NULL)
    {
      /* the results of the last correct calculation stay */
      g_set_error (error, TUNING_CONFIG_ERROR, TUNING_CONFIG_ERROR_VALUE,
                   "cannot calculate the intervals: %s", c.problem);
      g_ptr_array_unref (c.intervals);
      return FALSE;
    }

  g_clear_pointer (&self->ascending, g_ptr_array_unref);
  g_clear_pointer (&self->intervals, g_ptr_array_unref);
  self->intervals = c.intervals;
  g_ptr_array_sort_with_data (self->intervals, compare_steps, self);
  for (guint n = 0; n < self->intervals->len; n++)
    ((TuningGridInterval *) g_ptr_array_index (self->intervals, n))->position = n;

  self->ascending = g_ptr_array_sized_new (c.intervals->len);
  for (guint n = 0; n < c.intervals->len; n++)
    g_ptr_array_add (self->ascending, g_ptr_array_index (c.intervals, n));
  g_ptr_array_sort (self->ascending, compare_intervals);

  return TRUE;
}


/* ---------- printing ---------- */

/* %-16s counts bytes, but "v̄" has 3 bytes and only 1 column on the screen.
 * columns_of() counts the columns; width_for_columns() returns the width that printf needs. */
static gint
columns_of (const gchar *text)
{
  gint used = 0;

  for (const gchar *c = text; *c != '\0'; c = g_utf8_next_char (c))
    if (!g_unichar_iszerowidth (g_utf8_get_char (c)))
      used++;

  return used;
}

static gint
width_for_columns (const gchar *text, gint columns)
{
  return columns + (gint) strlen (text) - columns_of (text);
}

static void
tuning_grid_object_print_intervals (TuningObject *object)
{
  TuningGridObject *self = TUNING_GRID_OBJECT (object);
  gint group = -1;
  gint width = 16;

  if (self->ascending == NULL)
    {
      g_print ("  no intervals calculated\n");
      return;
    }

  /* long names need a wider first column */
  for (guint n = 0; n < self->ascending->len; n++)
    width = MAX (width, columns_of (((TuningGridInterval *) g_ptr_array_index (self->ascending, n))->name));

  g_print ("    %-*s %14s %12s %10s\n", width, "name", "before transp.", "ratio", "cents");

  for (guint n = 0; n < self->ascending->len; n++)
    {
      const TuningGridInterval *interval = g_ptr_array_index (self->ascending, n);

      if ((gint) interval->group != group)
        {
          group = interval->group;
          g_print ("  %s\n", group == TUNING_GRID_UPWARD ? "upward" : "downward");
        }
      g_print ("    %-*s %14.7g %12.6f %10.2f%s\n", width_for_columns (interval->name, width),
               interval->name, interval->chain_ratio, interval->ratio, interval->cents,
               interval->is_extended ? "  (ext)" : "");
    }
}


/* ---------- saving ---------- */

/* All generators, first a, in the format of the configuration file, with the full precision:
 * [{ "value": 2, "symbol": "a" }, { "value": 1.5, "symbol": "v", "step_lower": "-1", "step_upper": "1" }] */
static void
tuning_grid_object_append_generators (TuningObject *object, GString *json)
{
  TuningGridObject *self = TUNING_GRID_OBJECT (object);
  gchar buffer[G_ASCII_DTOSTR_BUF_SIZE];

  update_second_generator (self);

  for (guint n = 0; n < self->generators->len; n++)
    {
      const TuningGenerator *current = generator (self, n);

      g_string_append_printf (json, "%s{ \"value\": %s, \"symbol\": \"%s\"", n == 0 ? "[" : ", ",
                              g_ascii_dtostr (buffer, sizeof (buffer), current->value), current->symbol);
      if (current->step_lower_is_set)
        g_string_append_printf (json, ", \"step_lower\": \"%d\"", current->step_lower);
      if (current->step_upper_is_set)
        g_string_append_printf (json, ", \"step_upper\": \"%d\"", current->step_upper);
      g_string_append (json, " }");
    }
  g_string_append_c (json, ']');
}

/* ---------- creating and freeing ---------- */

static void
tuning_grid_object_finalize (GObject *object)
{
  TuningGridObject *self = TUNING_GRID_OBJECT (object);

  g_clear_pointer (&self->ascending, g_ptr_array_unref);
  g_clear_pointer (&self->intervals, g_ptr_array_unref);
  g_clear_pointer (&self->generators, g_ptr_array_unref);

  G_OBJECT_CLASS (tuning_grid_object_parent_class)->finalize (object);
}

static void
tuning_grid_object_class_init (TuningGridObjectClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->finalize = tuning_grid_object_finalize;

  /* replace the virtual functions of TuningObject */
  TUNING_OBJECT_CLASS (klass)->calculate_intervals = tuning_grid_object_calculate_intervals;
  TUNING_OBJECT_CLASS (klass)->print_intervals     = tuning_grid_object_print_intervals;
  TUNING_OBJECT_CLASS (klass)->append_generators   = tuning_grid_object_append_generators;
}

static void
tuning_grid_object_init (TuningGridObject *self)
{
  /* a new object starts with two generators; the value of v comes from TuningObject */
  const TuningGenerator a = { .value = 2.0, .symbol = "a" };
  const TuningGenerator v = { .value = 1.5, .symbol = "v" };

  self->generators = g_ptr_array_new_with_free_func (tuning_generator_free);
  g_ptr_array_add (self->generators, tuning_generator_copy (&a));
  g_ptr_array_add (self->generators, tuning_generator_copy (&v));
}


/* ---------- public functions ---------- */

TuningObject *
tuning_grid_object_new_from_config (const TuningConfig *config, guint index)
{
  g_return_val_if_fail (config != NULL, NULL);
  g_return_val_if_fail (index < config->number_of_tuning, NULL);

  const GPtrArray *generators = g_ptr_array_index (config->generators, index);
  g_return_val_if_fail (generators->len >= 2, NULL);

  TuningObject *self = g_object_new (TUNING_GRID_OBJECT_TYPE, NULL);

  tuning_grid_object_set_generators (TUNING_GRID_OBJECT (self), generators);
  tuning_object_set_from_config (self, config, index);      /* all other values */
  return self;
}

const GPtrArray *
tuning_grid_object_get_generators (TuningGridObject *self)
{
  g_return_val_if_fail (TUNING_IS_GRID_OBJECT (self), NULL);

  update_second_generator (self);
  return self->generators;
}

void
tuning_grid_object_set_generators (TuningGridObject *self, const GPtrArray *generators)
{
  g_return_if_fail (TUNING_IS_GRID_OBJECT (self));
  g_return_if_fail (generators != NULL && generators->len >= 2);

  /* own copies, because the caller frees its list later */
  GPtrArray *list = g_ptr_array_new_with_free_func (tuning_generator_free);
  for (guint n = 0; n < generators->len; n++)
    g_ptr_array_add (list, tuning_generator_copy (g_ptr_array_index (generators, n)));

  g_ptr_array_unref (self->generators);
  self->generators = list;

  /* the value of v is also a property of TuningObject */
  g_object_set (self, "generative-interval", generator (self, 1)->value, NULL);
}

void
tuning_grid_object_set_generator_value (TuningGridObject *self, guint n, gdouble value)
{
  g_return_if_fail (TUNING_IS_GRID_OBJECT (self));
  g_return_if_fail (n < self->generators->len);

  if (n == 1)      /* v is also a property of TuningObject */
    g_object_set (self, "generative-interval", value, NULL);
  else
    generator (self, n)->value = value;
}

void
tuning_grid_object_set_step_lower (TuningGridObject *self, guint n, gint step)
{
  g_return_if_fail (TUNING_IS_GRID_OBJECT (self));
  g_return_if_fail (n < self->generators->len);

  generator (self, n)->step_lower        = step;
  generator (self, n)->step_lower_is_set = TRUE;
}

void
tuning_grid_object_set_step_upper (TuningGridObject *self, guint n, gint step)
{
  g_return_if_fail (TUNING_IS_GRID_OBJECT (self));
  g_return_if_fail (n < self->generators->len);

  generator (self, n)->step_upper        = step;
  generator (self, n)->step_upper_is_set = TRUE;
}

const GPtrArray *
tuning_grid_object_get_intervals (TuningGridObject *self)
{
  g_return_val_if_fail (TUNING_IS_GRID_OBJECT (self), NULL);
  return self->intervals;
}

const GPtrArray *
tuning_grid_object_get_ascending (TuningGridObject *self)
{
  g_return_val_if_fail (TUNING_IS_GRID_OBJECT (self), NULL);
  return self->ascending;
}
