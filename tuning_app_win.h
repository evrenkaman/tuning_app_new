#ifndef __TUNINGAPPWIN
#define __TUNINGAPPWIN

#include "tuning_app.h"

#define TUNING_APP_WINDOW_TYPE (tuning_app_window_get_type ())
G_DECLARE_FINAL_TYPE (TuningAppWindow, tuning_app_window, TUNING, APP_WINDOW, GtkWindow)


TuningAppWindow *tuning_app_window_new(TuningApp *app);
void  tuning_app_window_activate(TuningAppWindow *win);
void tuning_app_window_add_window_stack(TuningAppWindow *tuning_app_window,TuningObject *tuning_object,guint i);

#endif /* __TUNINGAPPWIN_H */