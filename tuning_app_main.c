#include <gtk/gtk.h>
#include "tuning_app.h"
#include "tuning_config.h"
#include "tuning_object.h"


/* ---------- small helpers: each sets one property of a GObject ---------- */

static void
set_double (gpointer object, const gchar *name, gdouble number)
{
  GValue val = G_VALUE_INIT;
  g_value_init (&val, G_TYPE_DOUBLE);
  g_value_set_double (&val, number);
  g_object_set_property (G_OBJECT (object), name, &val);
  g_value_unset (&val);
}

static void
set_uint (gpointer object, const gchar *name, guint number)
{
  GValue val = G_VALUE_INIT;
  g_value_init (&val, G_TYPE_UINT);
  g_value_set_uint (&val, number);
  g_object_set_property (G_OBJECT (object), name, &val);
  g_value_unset (&val);
}

static void
set_boolean (gpointer object, const gchar *name, gboolean flag)
{
  GValue val = G_VALUE_INIT;
  g_value_init (&val, G_TYPE_BOOLEAN);
  g_value_set_boolean (&val, flag);
  g_object_set_property (G_OBJECT (object), name, &val);
  g_value_unset (&val);
}


/* Creates the TuningObject for tuning i of the configuration.
 * tuning_config_load() has already checked that every array has a value i. */
static TuningObject *
create_tuning_object (const TuningConfig *config, guint i)
{
  TuningObject *tuning_object = g_object_new (TUNING_OBJECT_TYPE, NULL);
  guint64 main_intervals     = g_array_index (config->number_of_main_intervals, guint64, i);
  guint64 extended_intervals = g_array_index (config->number_of_extended_intervals, guint64, i);

  /* the name is only passed on if TuningObject has a "tuning-name" property */
  if (g_object_class_find_property (G_OBJECT_GET_CLASS (tuning_object), "tuning-name") != NULL)
    g_object_set (tuning_object, "tuning-name",
                  (const gchar *) g_ptr_array_index (config->tuning_name, i), NULL);

  set_double (tuning_object, "fundamental-frequency",
              g_array_index (config->fundamental_frequency, gdouble, i));
  set_double (tuning_object, "generative-interval",
              g_array_index (config->generative_interval, gdouble, i));
  set_uint   (tuning_object, "number-of-main-intervals",
              (guint) MIN (main_intervals, G_MAXUINT));
  set_uint   (tuning_object, "number-of-extended-intervals",
              (guint) MIN (extended_intervals, G_MAXUINT));
  set_double (tuning_object, "total-cent",
              g_array_index (config->total_cent, gdouble, i));

  set_double  (tuning_object, "interval-size-convention-lower-limit",
               g_array_index (config->interval_size_convention_lower_limit, gdouble, i));
  set_boolean (tuning_object, "interval-size-convention-lower-limit-is-set", TRUE);

  set_double  (tuning_object, "interval-size-convention-upper-limit",
               g_array_index (config->interval_size_convention_upper_limit, gdouble, i));
  set_boolean (tuning_object, "interval-size-convention-upper-limit-is-set", TRUE);

  return tuning_object;
}


/* Prints the input values of tuning i to the terminal. */
static void
print_tuning (const TuningConfig *config, guint i)
{
  g_print ("Tuning %u: %s\n", i + 1,
           (const gchar *) g_ptr_array_index (config->tuning_name, i));
  g_print ("  fundamental-frequency:                %.15g\n",
           g_array_index (config->fundamental_frequency, gdouble, i));
  g_print ("  generative-interval:                  %.15g\n",
           g_array_index (config->generative_interval, gdouble, i));
  g_print ("  number-of-main-intervals:             %" G_GUINT64_FORMAT "\n",
           g_array_index (config->number_of_main_intervals, guint64, i));
  g_print ("  number-of-extended-intervals:         %" G_GUINT64_FORMAT "\n",
           g_array_index (config->number_of_extended_intervals, guint64, i));
  g_print ("  total-cent:                           %.15g\n",
           g_array_index (config->total_cent, gdouble, i));
  g_print ("  interval-size-convention-upper-limit: %.15g\n",
           g_array_index (config->interval_size_convention_upper_limit, gdouble, i));
  g_print ("  interval-size-convention-lower-limit: %.15g\n",
           g_array_index (config->interval_size_convention_lower_limit, gdouble, i));
}


/* Opens the window with the given tunings (the array may be empty).
 * Returns the exit status of the application. */
static int
run_interface (GPtrArray *tuning_object_array)
{
  TuningApp *tuning_app = tuning_app_new ();
  GValue val = G_VALUE_INIT;

  g_value_init (&val, G_TYPE_PTR_ARRAY);
  g_value_set_boxed (&val, tuning_object_array);
  g_object_set_property (G_OBJECT (tuning_app), "tuning-object-array", &val);
  g_value_unset (&val);

  set_uint (tuning_app, "tuning-object-number", tuning_object_array->len);

  int status = g_application_run (G_APPLICATION (tuning_app), 0, NULL);

  g_object_unref (tuning_app);
  return status;
}


static void
print_usage (const gchar *program)
{
  g_printerr ("Usage:\n"
              "  %s                      open the interface without tunings\n"
              "  %s CONFIG_FILE.txt      read the tunings from a file\n"
              "  %s --json 'JSON_TEXT'   read the tunings from the terminal\n",
              program, program, program);
}


/* The file and the JSON text use the same keys and the same checks.
 * With a configuration, the window opens only if "interface-is-active" is 1.
 * If it is 0, the input values and the intervals are printed to the terminal instead.
 *
 * Example with JSON from the terminal (keep the single quotes around the JSON):
 *
 * ./tuning_app --json '{"tuning-name":["Tuning-1"], "interface-is-active":0, "number-of-tuning":1, "fundamental-frequency":[200], "generative-interval":[1.5], "number-of-main-intervals":[7], "number-of-extended-intervals":[0], "total-cent":[1200], "interval-size-convention-upper-limit":[2], "interval-size-convention-lower-limit":[1]}'
 */
int
main (int argc, char *argv[])
{
  g_autoptr (GPtrArray) tuning_object_array = g_ptr_array_new_with_free_func (g_object_unref);
  g_autoptr (GError) error = NULL;
  g_autofree gchar *json_text = NULL;
  const gchar *source;                 /* for error messages */

  if (argc < 2)
    return run_interface (tuning_object_array);

  if (argc == 3 && g_str_equal (argv[1], "--json"))
    {
      json_text = g_strdup (argv[2]);
      source = "the --json text";
    }
  else if (argc == 2 && !g_str_has_prefix (argv[1], "--"))
    {
      if (!g_file_get_contents (argv[1], &json_text, NULL, &error))
        {
          g_printerr ("Cannot read the configuration: %s\n", error->message);
          return 1;
        }
      source = argv[1];
    }
  else
    {
      print_usage (argv[0]);
      return 1;
    }

  g_autoptr (TuningConfig) config = tuning_config_load (json_text, &error);

  if (config == NULL)
    {
      g_printerr ("Error in %s: %s\n", source, error->message);
      return 1;
    }

  for (guint i = 0; i < config->number_of_tuning; i++)
    {
      TuningObject *tuning_object = create_tuning_object (config, i);
      g_ptr_array_add (tuning_object_array, tuning_object);   /* the array owns it now */

      if (!config->interface_is_active)
        print_tuning (config, i);

      tuning_object_calculate_intervals (tuning_object, &error);
      if (error != NULL)
        {
          g_printerr ("Tuning %u (\"%s\"): %s\n", i,
                      (const gchar *) g_ptr_array_index (config->tuning_name, i),
                      error->message);
          return 1;
        }

      if (!config->interface_is_active)
        tuning_object_print_intervals (tuning_object);
    }

  if (config->interface_is_active)
    return run_interface (tuning_object_array);

  return 0;
}