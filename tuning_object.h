#ifndef TUNING_OBJECT_H
#define TUNING_OBJECT_H

#include <glib-object.h>

G_BEGIN_DECLS

/* Defined in tuning_config.h. It is only announced here, because
 * tuning_config.h includes this file. */
typedef struct _TuningConfig TuningConfig;

#define TUNING_OBJECT_TYPE (tuning_object_get_type ())
G_DECLARE_DERIVABLE_TYPE (TuningObject, tuning_object, TUNING, OBJECT, GObject)

/* One TuningObject holds the values of one tuning. */
struct _TuningObjectClass
{
  GObjectClass parent_class;

  /* virtual function: a subclass overrides it with its own calculation.
   * Returns TRUE on success, or FALSE with *error set. */
  gboolean (*calculate_intervals) (TuningObject  *self,
                                   GError       **error);

  gpointer padding[8];   /* reserved for virtual functions added later */
};

/* all properties have their default values */
TuningObject *tuning_object_new                                      (void);

/* takes the values of tuning number "index" (0 = first) from the configuration */
TuningObject *tuning_object_new_from_config                          (const TuningConfig *config,
                                                                      guint               index);

/* calls the calculate_intervals function of the object's class */
gboolean      tuning_object_calculate_intervals                      (TuningObject       *self,
                                                                      GError            **error);

/* Returns the values of this tuning as JSON text in the format of the configuration
 * file. Free it with g_free(). */
gchar        *tuning_object_to_json                                  (TuningObject       *self);

/* prints the calculated intervals as a table to the terminal */
void          tuning_object_print_intervals                          (TuningObject       *self);

/* Getters, also for use in subclasses. To set a value, use g_object_set(). */
const gchar  *tuning_object_get_tuning_name                          (TuningObject *self);
gdouble       tuning_object_get_fundamental_frequency                (TuningObject *self);
gdouble       tuning_object_get_generative_interval                  (TuningObject *self);
guint         tuning_object_get_number_of_main_intervals             (TuningObject *self);
guint         tuning_object_get_number_of_extended_intervals         (TuningObject *self);
gdouble       tuning_object_get_total_cent                           (TuningObject *self);
gdouble       tuning_object_get_interval_size_convention_upper_limit (TuningObject *self);
gdouble       tuning_object_get_interval_size_convention_lower_limit (TuningObject *self);

G_END_DECLS

#endif /* TUNING_OBJECT_H */