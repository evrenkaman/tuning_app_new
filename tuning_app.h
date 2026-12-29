#ifndef __TUNINGAPP
#define __TUNINGAPP

#include <gtk/gtk.h>
#include "tuning_config.h"

#define  TUNING_APP_TYPE (tuning_app_get_type ())
G_DECLARE_FINAL_TYPE (TuningApp, tuning_app,  TUNING, APP, GtkApplication)

void tuning_app_set_tuning_object(TuningApp *tuning_app, gchar *tuning_object_parameters);
TuningApp *tuning_app_new  (void);


#endif /* __TUNINGAPP */
