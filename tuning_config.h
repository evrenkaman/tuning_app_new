#ifndef TUNING_CONFIG_H
#define TUNING_CONFIG_H
#include <glib.h>
#include "json.h"
#include "tuning_object.h"
G_BEGIN_DECLS

#define TUNING_CONFIG_ERROR (tuning_config_error_quark ())
GQuark tuning_config_error_quark (void);

typedef enum
{
  TUNING_CONFIG_ERROR_PARSE,     /* text is not valid JSON                       */
  TUNING_CONFIG_ERROR_VALUE,     /* a key has the wrong type/value               */
  TUNING_CONFIG_ERROR_MISSING,   /* a required key is missing                    */
  TUNING_CONFIG_ERROR_MISMATCH   /* array lengths differ from "number-of-tuning" */
} TuningConfigError;

/* Every array holds one value per tuning: element i belongs to tuning i. */
typedef struct _TuningConfig
{
  gboolean   interface_is_active;
  guint64    number_of_tuning;
  GPtrArray *tuning_name;                            /* gchar * */
  GArray    *fundamental_frequency;                  /* gdouble, > 0 */
  GArray    *generative_interval;                    /* gdouble, frequency ratio > 0 */
  GArray    *number_of_main_intervals;               /* guint64, >= 1 */
  GArray    *number_of_extended_intervals;           /* guint64, >= 0 */
  GArray    *total_cent;                             /* gdouble, > 0 */
  GArray    *interval_size_convention_upper_limit;   /* gdouble, ratio > lower limit; 0 = not set (null) */
  GArray    *interval_size_convention_lower_limit;   /* gdouble, ratio > 0; 0 = not set (null) */
} TuningConfig;

TuningConfig *tuning_config_new_from_json (const gchar         *json_text,
                                           GError             **error);

gboolean      tuning_config_check         (const TuningConfig  *config,
                                           GError             **error);

/* parse + check in one call: returns NULL (with *error set) if anything is wrong */
TuningConfig *tuning_config_load          (const gchar         *json_text,
                                           GError             **error);

void          tuning_config_free          (TuningConfig        *config);

G_DEFINE_AUTOPTR_CLEANUP_FUNC (TuningConfig, tuning_config_free)

G_END_DECLS

#endif /* TUNING_CONFIG_H */