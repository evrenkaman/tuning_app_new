#ifndef __TUNINGAPPCREATETUNINGWIN
#define __TUNINGAPPCREATETUNINGWIN

#include "tuning_app_win.h"

#define TUNING_APP_CREATE_TUNING_WINDOW_TYPE (tuning_app_create_tuning_window_get_type ())
G_DECLARE_FINAL_TYPE (TuningAppCreateTuningWindow, tuning_app_create_tuning_window, TUNING, APP_CREATE_TUNING_WINDOW, GtkApplicationWindow)


TuningAppCreateTuningWindow *tuning_app_create_tuning_window_new(TuningAppWindow *tuning_app_window);
void  tuning_app_create_tuning_window_activate(TuningAppCreateTuningWindow *win);


#endif /* __TUNINGAPPCREATETUNINGWIN_H */

