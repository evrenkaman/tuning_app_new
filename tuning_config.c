#include <string.h>
#include "tuning_config.h"


G_DEFINE_QUARK (tuning-config-error-quark, tuning_config_error)


/* ---------- small helpers: each reads one kind of JSON value ----------
 * They return FALSE / NULL and set *error if the value has the wrong type. */

static gboolean
read_uint64 (const gchar *key, json_value *v, guint64 min, guint64 *out, GError **error)
{
  if (v->type != json_integer || v->u.integer < 0 || (guint64) v->u.integer < min)
    {
      g_set_error (error, TUNING_CONFIG_ERROR, TUNING_CONFIG_ERROR_VALUE,
                   "\"%s\" must be a whole number >= %" G_GUINT64_FORMAT, key, min);
      return FALSE;
    }
  *out = (guint64) v->u.integer;
  return TRUE;
}

static GArray *
read_uint64_array (const gchar *key, json_value *v, guint64 min, GError **error)
{
  if (v->type != json_array)
    {
      g_set_error (error, TUNING_CONFIG_ERROR, TUNING_CONFIG_ERROR_VALUE,
                   "\"%s\" must be an array", key);
      return NULL;
    }

  GArray *arr = g_array_sized_new (FALSE, FALSE, sizeof (guint64), v->u.array.length);

  for (guint j = 0; j < v->u.array.length; j++)
    {
      json_value *item = v->u.array.values[j];

      if (item->type != json_integer || item->u.integer < 0 || (guint64) item->u.integer < min)
        {
          g_set_error (error, TUNING_CONFIG_ERROR, TUNING_CONFIG_ERROR_VALUE,
                       "element %u of \"%s\" must be a whole number >= %" G_GUINT64_FORMAT,
                       j, key, min);
          g_array_unref (arr);
          return NULL;
        }
      guint64 n = (guint64) item->u.integer;
      g_array_append_val (arr, n);
    }
  return arr;
}

/* Frequencies, frequency ratios and cents: every element must be > 0.
 * If allow_null is TRUE, an element can also be null ("not set"); it is stored as 0. */
static GArray *
read_positive_double_array (const gchar *key, json_value *v, gboolean allow_null, GError **error)
{
  if (v->type != json_array)
    {
      g_set_error (error, TUNING_CONFIG_ERROR, TUNING_CONFIG_ERROR_VALUE,
                   "\"%s\" must be an array", key);
      return NULL;
    }

  GArray *arr = g_array_sized_new (FALSE, FALSE, sizeof (gdouble), v->u.array.length);

  for (guint j = 0; j < v->u.array.length; j++)
    {
      json_value *item = v->u.array.values[j];
      gdouble d = 0.0;

      if (item->type == json_double)
        d = item->u.dbl;
      else if (item->type == json_integer)    /* 2 is written without .0 */
        d = (gdouble) item->u.integer;

      /* d is still 0 if the element is not a number */
      if (!(d > 0.0 && d <= G_MAXDOUBLE) && !(allow_null && item->type == json_null))
        {
          g_set_error (error, TUNING_CONFIG_ERROR, TUNING_CONFIG_ERROR_VALUE,
                       "element %u of \"%s\" must be a number > 0%s", j, key,
                       allow_null ? " or null" : "");
          g_array_unref (arr);
          return NULL;
        }
      g_array_append_val (arr, d);
    }
  return arr;
}

static GPtrArray *
read_string_array (const gchar *key, json_value *v, GError **error)
{
  if (v->type == json_string)          /* a single "text" counts as ["text"] */
    {
      GPtrArray *one = g_ptr_array_new_with_free_func (g_free);
      g_ptr_array_add (one, g_strdup (v->u.string.ptr));
      return one;
    }

  if (v->type != json_array)
    {
      g_set_error (error, TUNING_CONFIG_ERROR, TUNING_CONFIG_ERROR_VALUE,
                   "\"%s\" must be an array", key);
      return NULL;
    }

  GPtrArray *arr = g_ptr_array_new_with_free_func (g_free);

  for (guint j = 0; j < v->u.array.length; j++)
    {
      json_value *item = v->u.array.values[j];

      if (item->type != json_string)
        {
          g_set_error (error, TUNING_CONFIG_ERROR, TUNING_CONFIG_ERROR_VALUE,
                       "element %u of \"%s\" must be a string", j, key);
          g_ptr_array_unref (arr);
          return NULL;
        }
      g_ptr_array_add (arr, g_strdup (item->u.string.ptr));   /* copy: the parser frees its own strings */
    }
  return arr;
}

/* Stores a newly read array in the config, freeing an older one in case the
 * key appears twice. Returns FALSE if reading failed (new_array is NULL). */
static gboolean
take_array (GArray **field, GArray *new_array)
{
  if (new_array == NULL)
    return FALSE;
  g_clear_pointer (field, g_array_unref);
  *field = new_array;
  return TRUE;
}

static gboolean
take_ptr_array (GPtrArray **field, GPtrArray *new_array)
{
  if (new_array == NULL)
    return FALSE;
  g_clear_pointer (field, g_ptr_array_unref);
  *field = new_array;
  return TRUE;
}


/* ---------- public functions ---------- */

TuningConfig *
tuning_config_new_from_json (const gchar  *json_text,
                             GError      **error)
{
  g_return_val_if_fail (json_text != NULL, NULL);
  g_return_val_if_fail (error == NULL || *error == NULL, NULL);

  char parse_error[json_error_max];
  json_settings settings = { 0 };
  json_value *root = json_parse_ex (&settings, json_text, strlen (json_text), parse_error);

  if (root == NULL)
    {
      g_set_error (error, TUNING_CONFIG_ERROR, TUNING_CONFIG_ERROR_PARSE,
                   "Invalid JSON: %s", parse_error);
      return NULL;
    }

  if (root->type != json_object)
    {
      g_set_error (error, TUNING_CONFIG_ERROR, TUNING_CONFIG_ERROR_PARSE,
                   "The JSON must be an object { ... }");
      json_value_free (root);
      return NULL;
    }

  TuningConfig *config = g_new0 (TuningConfig, 1);   /* all fields 0 / NULL */
  gboolean ok = TRUE;

  for (guint i = 0; ok && i < root->u.object.length; i++)
    {
      const gchar *key = root->u.object.values[i].name;
      json_value  *v   = root->u.object.values[i].value;

      if (g_strcmp0 (key, "interface-is-active") == 0)
        {
          if (v->type == json_integer)
            config->interface_is_active = (v->u.integer != 0);
          else if (v->type == json_boolean)
            config->interface_is_active = v->u.boolean;
          else
            {
              g_set_error (error, TUNING_CONFIG_ERROR, TUNING_CONFIG_ERROR_VALUE,
                           "\"%s\" must be a number or true/false", key);
              ok = FALSE;
            }
        }
      else if (g_strcmp0 (key, "number-of-tuning") == 0)
        ok = read_uint64 (key, v, 1, &config->number_of_tuning, error);

      else if (g_strcmp0 (key, "tuning-name") == 0)
        ok = take_ptr_array (&config->tuning_name,
                             read_string_array (key, v, error));

      else if (g_strcmp0 (key, "fundamental-frequency") == 0)
        ok = take_array (&config->fundamental_frequency,
                         read_positive_double_array (key, v, FALSE, error));

      else if (g_strcmp0 (key, "generative-interval") == 0)
        ok = take_array (&config->generative_interval,
                         read_positive_double_array (key, v, FALSE, error));

      else if (g_strcmp0 (key, "number-of-main-intervals") == 0)
        ok = take_array (&config->number_of_main_intervals,
                         read_uint64_array (key, v, 1, error));

      else if (g_strcmp0 (key, "number-of-extended-intervals") == 0)
        ok = take_array (&config->number_of_extended_intervals,
                         read_uint64_array (key, v, 0, error));

      else if (g_strcmp0 (key, "total-cent") == 0)
        ok = take_array (&config->total_cent,
                         read_positive_double_array (key, v, FALSE, error));

      else if (g_strcmp0 (key, "interval-size-convention-upper-limit") == 0)
        ok = take_array (&config->interval_size_convention_upper_limit,
                         read_positive_double_array (key, v, TRUE, error));

      else if (g_strcmp0 (key, "interval-size-convention-lower-limit") == 0)
        ok = take_array (&config->interval_size_convention_lower_limit,
                         read_positive_double_array (key, v, TRUE, error));

      else
        g_printerr ("Warning: unknown key \"%s\" ignored\n", key);
    }

  json_value_free (root);   /* everything we keep was copied */

  if (!ok)
    {
      tuning_config_free (config);
      return NULL;
    }
  return config;
}


gboolean
tuning_config_check (const TuningConfig  *config,
                     GError             **error)
{
  g_return_val_if_fail (config != NULL, FALSE);
  g_return_val_if_fail (error == NULL || *error == NULL, FALSE);

  if (config->number_of_tuning == 0)
    {
      g_set_error (error, TUNING_CONFIG_ERROR, TUNING_CONFIG_ERROR_MISSING,
                   "\"number-of-tuning\" is missing");
      return FALSE;
    }

  /* every array must be present and have one value per tuning */
#define ARRAY_INFO(name, arr) { name, (arr) != NULL, (arr) != NULL ? (arr)->len : 0 }
  const struct { const gchar *name; gboolean present; guint len; } per_tuning[] = {
    ARRAY_INFO ("tuning-name",                          config->tuning_name),
    ARRAY_INFO ("fundamental-frequency",                config->fundamental_frequency),
    ARRAY_INFO ("generative-interval",                  config->generative_interval),
    ARRAY_INFO ("number-of-main-intervals",             config->number_of_main_intervals),
    ARRAY_INFO ("number-of-extended-intervals",         config->number_of_extended_intervals),
    ARRAY_INFO ("total-cent",                           config->total_cent),
    ARRAY_INFO ("interval-size-convention-upper-limit", config->interval_size_convention_upper_limit),
    ARRAY_INFO ("interval-size-convention-lower-limit", config->interval_size_convention_lower_limit),
  };
#undef ARRAY_INFO

  for (guint i = 0; i < G_N_ELEMENTS (per_tuning); i++)
    {
      if (!per_tuning[i].present)
        {
          g_set_error (error, TUNING_CONFIG_ERROR, TUNING_CONFIG_ERROR_MISSING,
                       "\"%s\" is missing", per_tuning[i].name);
          return FALSE;
        }
      if ((guint64) per_tuning[i].len != config->number_of_tuning)
        {
          g_set_error (error, TUNING_CONFIG_ERROR, TUNING_CONFIG_ERROR_MISMATCH,
                       "\"%s\" has %u value(s), but \"number-of-tuning\" is %"
                       G_GUINT64_FORMAT " (one value per tuning)",
                       per_tuning[i].name, per_tuning[i].len, config->number_of_tuning);
          return FALSE;
        }
    }

  /* the lower limit must be below the upper limit in every tuning that has both (0 = not set) */
  for (guint t = 0; t < config->tuning_name->len; t++)
    {
      gdouble lower = g_array_index (config->interval_size_convention_lower_limit, gdouble, t);
      gdouble upper = g_array_index (config->interval_size_convention_upper_limit, gdouble, t);

      if (lower > 0.0 && upper > 0.0 && lower >= upper)
        {
          g_set_error (error, TUNING_CONFIG_ERROR, TUNING_CONFIG_ERROR_VALUE,
                       "tuning %u (\"%s\"): \"interval-size-convention-lower-limit\" (%g) must be "
                       "less than \"interval-size-convention-upper-limit\" (%g)",
                       t, (const gchar *) g_ptr_array_index (config->tuning_name, t),
                       lower, upper);
          return FALSE;
        }
    }

  return TRUE;
}


/* Reads AND checks the configuration in one call.
 * Returns a new TuningConfig, or NULL with *error set.
 * Free the result with tuning_config_free(). */
TuningConfig *
tuning_config_load (const gchar  *json_text,
                    GError      **error)
{
  g_return_val_if_fail (json_text != NULL, NULL);
  g_return_val_if_fail (error == NULL || *error == NULL, NULL);

  TuningConfig *config = tuning_config_new_from_json (json_text, error);

  if (config == NULL)
    return NULL;

  if (!tuning_config_check (config, error))
    {
      tuning_config_free (config);
      return NULL;
    }

  return config;
}


void
tuning_config_free (TuningConfig *config)
{
  if (config == NULL)
    return;

  g_clear_pointer (&config->tuning_name, g_ptr_array_unref);
  g_clear_pointer (&config->fundamental_frequency, g_array_unref);
  g_clear_pointer (&config->generative_interval, g_array_unref);
  g_clear_pointer (&config->number_of_main_intervals, g_array_unref);
  g_clear_pointer (&config->number_of_extended_intervals, g_array_unref);
  g_clear_pointer (&config->total_cent, g_array_unref);
  g_clear_pointer (&config->interval_size_convention_upper_limit, g_array_unref);
  g_clear_pointer (&config->interval_size_convention_lower_limit, g_array_unref);
  g_free (config);
}