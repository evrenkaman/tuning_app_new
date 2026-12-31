#ifndef TUNING_GRID_OBJECT_H
#define TUNING_GRID_OBJECT_H

#include "tuning_object.h"
#include "tuning_config.h"

G_BEGIN_DECLS

/* A tuning with two or more generators: "a" and, for example, "v" and "w". Every interval is
 * a^i * v^j * w^k ... The calculation tries all combinations, like a grid, and keeps those
 * between the limits.
 *
 * The generators are a list, see the functions below. The value of the second generator (v) is
 * also the property "generative-interval" of TuningObject. The numbers of main and extended
 * intervals belong to the tuning: total = main + extended, with 0 as the first one.
 *
 * Every generator, also a, is used step_lower to step_upper times. Without these steps it is used
 * -(total - 1) to total - 1 times, e.g. -6 to 6 for 7 intervals. */
#define TUNING_GRID_OBJECT_TYPE (tuning_grid_object_get_type ())
G_DECLARE_FINAL_TYPE (TuningGridObject, tuning_grid_object, TUNING, GRID_OBJECT, TuningObject)

/* The first counter after a that is not 0 decides: positive is upward, negative is downward.
 * If only a is used, 0 is upward and 1a is downward: downward starts at 1a and subtracts v. */
typedef enum
{
  TUNING_GRID_UPWARD,          /* 0, 1v, 2v - 1a ... */
  TUNING_GRID_DOWNWARD         /* 1a, 1a - 1v, 2a - 2v ... */
} TuningGridGroup;

/* One interval of the result */
typedef struct
{
  TuningGridGroup  group;
  gboolean         is_only_a;  /* no other generator is used: 0, 1a, 2a ... */
  gint            *counts;     /* how often each generator is used; counts[0] belongs to a */
  guint            position;   /* place in get_intervals() */
  gchar           *name;       /* e.g. "2v - 1a" */
  gchar           *chain_name; /* the name without a, before transposition, e.g. "2v" */
  gboolean         is_extended; /* a generator after a is used main-intervals times or more */
  gdouble          chain_ratio; /* without a, e.g. v^2 * w, before a moves it between the limits */
  gdouble          ratio;
  gdouble          cents;      /* one step of a is total-cent */
} TuningGridInterval;

/* takes the values of tuning number "index" (0 = first), which must have a list of generators */
TuningObject    *tuning_grid_object_new_from_config (const TuningConfig *config,
                                                     guint               index);

/* The generators: TuningGenerator *, two or more, first a. The list belongs to the object. */
const GPtrArray *tuning_grid_object_get_generators  (TuningGridObject   *self);

/* replaces all generators by copies of the given ones, two or more */
void             tuning_grid_object_set_generators  (TuningGridObject   *self,
                                                     const GPtrArray    *generators);

/* changes the value of generator n (0 = a) */
void             tuning_grid_object_set_generator_value (TuningGridObject *self,
                                                         guint             n,
                                                         gdouble           value);

/* gives generator n (0 = a) its own first or last step */
void             tuning_grid_object_set_step_lower (TuningGridObject   *self,
                                                    guint               n,
                                                    gint                step);
void             tuning_grid_object_set_step_upper (TuningGridObject   *self,
                                                    guint               n,
                                                    gint                step);

/* The results: TuningGridInterval *. They belong to the object and are valid until the next
 * calculation. Both lists have first the upward and then the downward intervals; 0 and 1a are
 * always the first ones of their group.
 *   get_intervals: by the steps            (0, 1v, 2v - 1a ..., 1a, 1a - 1v, 2a - 2v ...)
 *   get_ascending: from small to large inside the group */
const GPtrArray *tuning_grid_object_get_intervals   (TuningGridObject   *self);
const GPtrArray *tuning_grid_object_get_ascending   (TuningGridObject   *self);

G_END_DECLS

#endif /* TUNING_GRID_OBJECT_H */
