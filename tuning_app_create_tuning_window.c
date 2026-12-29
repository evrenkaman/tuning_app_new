#include <gtk/gtk.h>
#include "tuning_object.h"
#include "tuning_app_create_tuning_window.h"

struct _TuningAppCreateTuningWindow
{
  GtkWindow parent;
  GtkWidget *tuning_app_create_tuning_window_name_entry;
  GtkWidget *tuning_app_create_tuning_window_fundamental_frequency_entry;
  GtkWidget *tuning_app_create_tuning_window_generative_interval_entry;
  GtkWidget *tuning_app_create_tuning_window_number_of_main_intervals_entry;
  GtkWidget *tuning_app_create_tuning_window_number_of_extended_intervals_entry;
  GtkWidget *tuning_app_create_tuning_window_total_cent_in_octave_entry;
  GtkWidget *tuning_app_create_tuning_window_interval_size_convention_actication_enable_check;
  GtkWidget *tuning_app_create_tuning_window_interval_size_convention_min_adjustment;
  GtkWidget *tuning_app_create_tuning_window_interval_size_convention_max_adjustment;
  GtkWidget *tuning_app_create_tuning_window_interval_size_convention_min_spin;
  GtkWidget *tuning_app_create_tuning_window_interval_size_convention_max_spin;
  GtkWidget *tuning_app_create_tuning_window_create_tuning_button;
  GtkWidget *tuning_app_create_tuning_window_cancel_tuning_button;
  GtkWidget *tuning_app_create_tuning_window_message_label;
    
};


G_DEFINE_TYPE(TuningAppCreateTuningWindow, tuning_app_create_tuning_window, GTK_TYPE_WINDOW);

static void tuning_app_create_tuning_window_interval_size_convention_actication_enable_check_clicked(GtkWidget *widget, gpointer user_data) {
          GtkRoot *root = gtk_widget_get_root (GTK_WIDGET (widget));
        GtkWindow *window0 = GTK_WINDOW (root);         
       if (gtk_check_button_get_active(GTK_CHECK_BUTTON(widget))) {
        g_debug("Checked");
        
        gtk_widget_set_sensitive (GTK_WIDGET(TUNING_APP_CREATE_TUNING_WINDOW(window0)->tuning_app_create_tuning_window_interval_size_convention_min_spin), TRUE);
   
      gtk_widget_set_sensitive (GTK_WIDGET(TUNING_APP_CREATE_TUNING_WINDOW(window0)->tuning_app_create_tuning_window_interval_size_convention_max_spin), TRUE);

    } else {
        g_debug("Unchecked");
                gtk_widget_set_sensitive (GTK_WIDGET(TUNING_APP_CREATE_TUNING_WINDOW(window0)->tuning_app_create_tuning_window_interval_size_convention_min_spin), FALSE);
   
      gtk_widget_set_sensitive (GTK_WIDGET(TUNING_APP_CREATE_TUNING_WINDOW(window0)->tuning_app_create_tuning_window_interval_size_convention_max_spin), FALSE);
    }
}




static void
tuning_app_create_tuning_window_dispose (GObject *object)
{

 // gtk_widget_dispose_template (GTK_WIDGET (object), MACHINE_LEARNING_APP_EDIT_TARGET_DATA_WINDOW);
  
  G_OBJECT_CLASS (tuning_app_create_tuning_window_parent_class)->dispose (object);
  g_debug("tuning_app_create_tuning_window_dispose");  
}


static void
tuning_app_create_tuning_window_init (TuningAppCreateTuningWindow *tuning_app_create_tuning_window)
{
  
   gtk_widget_init_template (GTK_WIDGET (tuning_app_create_tuning_window));
    //GtkWindow *window2=gtk_window_get_transient_for (GTK_WINDOW(edit_target_data_window));
 
 //target_data_number= getTargetDataNumber(window) ;
 
 
    g_debug("tuning_app_create_tuning_window_init"); 
  }


/* Shows a message above the buttons; "" removes it. */
static void
show_message (TuningAppCreateTuningWindow *self, const gchar *text)
{
  gtk_label_set_text (GTK_LABEL (self->tuning_app_create_tuning_window_message_label), text);
}


/* Reads one number between min and max from an entry field; "1,5" is the same as "1.5".
 * If it is not correct, a message is shown, the field gets the focus and FALSE is returned. */
static gboolean
read_number (TuningAppCreateTuningWindow *self,
             GtkWidget                   *entry,
             const gchar                 *title,
             gdouble                      min,
             gdouble                      max,
             gboolean                     whole_number,
             gdouble                     *number)
{
  gchar *text = g_strstrip (g_strdup (gtk_editable_get_text (GTK_EDITABLE (entry))));
  gchar *end = NULL;

  *number = g_ascii_strtod (g_strdelimit (text, ",", '.'), &end);

  gboolean ok = end != text && *end == '\0' && *number >= min && *number <= max &&
                (!whole_number || *number == (guint) *number);
  g_free (text);

  if (!ok)
    {
      gchar *message = g_strdup_printf ("%s: please enter a %snumber from %.0f to %.0f.",
                                        title, whole_number ? "whole " : "", min, max);
      show_message (self, message);
      g_free (message);
      gtk_widget_grab_focus (entry);
    }
  return ok;
}


/* The same for a whole number. */
static gboolean
read_whole_number (TuningAppCreateTuningWindow *self,
                   GtkWidget                   *entry,
                   const gchar                 *title,
                   guint                        min,
                   guint                        max,
                   guint                       *number)
{
  gdouble value;

  if (!read_number (self, entry, title, min, max, TRUE, &value))
    return FALSE;

  *number = (guint) value;      /* exact: read_number() has checked that it is whole */
  return TRUE;
}


static void
tuning_app_create_tuning_window_create_tuning_button_clicked (GtkWidget *widget,
             gpointer   data)
{
g_debug("tuning_app_create_tuning_window_create_tuning_button_clicked");
GtkRoot *root = gtk_widget_get_root (GTK_WIDGET (widget));
GtkWindow *window0 = GTK_WINDOW (root);
g_debug("tuning_app_create_tuning_window_create_tuning_button_clicked_root_window_0 : %s",gtk_window_get_title (window0));
GtkWindow *window1=gtk_window_get_transient_for(window0);
//GtkApplication *gtk_application=gtk_window_get_application (window0);
//g_print("g_get_application_name: %s\n",g_get_application_name());

TuningAppCreateTuningWindow *self=TUNING_APP_CREATE_TUNING_WINDOW(window0);
gdouble fundamental_frequency;
gdouble generative_interval;
guint number_of_main_intervals;
guint number_of_extended_intervals;
gdouble total_cent;
gboolean interval_size_convention_enabled=FALSE;
gdouble interval_size_convention_min_value=1.0;
gdouble interval_size_convention_max_value=2.0;

/* check all fields; at the first problem a message is shown and nothing is created */
show_message (self, "");

gchar *tuning_name=g_strstrip (g_strdup (gtk_editable_get_text (GTK_EDITABLE(self->tuning_app_create_tuning_window_name_entry))));

if (*tuning_name == '\0')
{
  show_message (self, "Name of Tuning: please enter a name.");
  gtk_widget_grab_focus (self->tuning_app_create_tuning_window_name_entry);
  g_free (tuning_name);
  return;
}

if (!read_number (self, self->tuning_app_create_tuning_window_fundamental_frequency_entry,
                  "Fundamental Frequency", 1.0, 100000.0, FALSE, &fundamental_frequency) ||
    !read_number (self, self->tuning_app_create_tuning_window_generative_interval_entry,
                  "Generative Interval", 1.0, 100.0, FALSE, &generative_interval) ||
    !read_whole_number (self, self->tuning_app_create_tuning_window_number_of_main_intervals_entry,
                        "Number Of Main Intervals", 1, 1000, &number_of_main_intervals) ||
    !read_whole_number (self, self->tuning_app_create_tuning_window_number_of_extended_intervals_entry,
                        "Number Of Extended Intervals", 0, 1000, &number_of_extended_intervals) ||
    !read_number (self, self->tuning_app_create_tuning_window_total_cent_in_octave_entry,
                  "Total Cent", 1.0, 100000.0, FALSE, &total_cent))
{
  g_free (tuning_name);
  return;
}

if (gtk_check_button_get_active(GTK_CHECK_BUTTON(TUNING_APP_CREATE_TUNING_WINDOW(window0)->tuning_app_create_tuning_window_interval_size_convention_actication_enable_check))) {
    g_debug("Checked");
    interval_size_convention_enabled=TRUE;
    interval_size_convention_min_value = gtk_adjustment_get_value(GTK_ADJUSTMENT(TUNING_APP_CREATE_TUNING_WINDOW(window0)->tuning_app_create_tuning_window_interval_size_convention_min_adjustment));
interval_size_convention_max_value = gtk_adjustment_get_value(GTK_ADJUSTMENT(TUNING_APP_CREATE_TUNING_WINDOW(window0)->tuning_app_create_tuning_window_interval_size_convention_max_adjustment));
   
} else {
    g_debug("Not checked");
}

TuningObject *tuning_object=g_object_new (TUNING_OBJECT_TYPE,
  "tuning-name", tuning_name,
  "fundamental-frequency", fundamental_frequency,
  "generative-interval", generative_interval,
  "number-of-main-intervals", number_of_main_intervals,
  "number-of-extended-intervals", number_of_extended_intervals,
  "total-cent", total_cent,
  NULL);
g_free (tuning_name);

/* "Enable Interval Size Convention" switches both limits on */
if (interval_size_convention_enabled)
  g_object_set (tuning_object,
    "interval-size-convention-lower-limit", interval_size_convention_min_value,
    "interval-size-convention-lower-limit-is-set", TRUE,
    "interval-size-convention-upper-limit", interval_size_convention_max_value,
    "interval-size-convention-upper-limit-is-set", TRUE,
    NULL);

GError *error=NULL;
if (!tuning_object_calculate_intervals (tuning_object, &error))
{
  /* the tuning is not added */
  show_message (self, error != NULL ? error->message : "calculation failed");
  g_clear_error (&error);
  g_object_unref (tuning_object);
  return;
}

/* add the tuning to the list of the app */
TuningApp *tuning_app=NULL;
GPtrArray *tuning_object_array=NULL;
g_object_get (window1, "application", &tuning_app, NULL);
g_object_get (tuning_app, "tuning-object-array", &tuning_object_array, NULL);

g_ptr_array_add (tuning_object_array, tuning_object);      /* the list owns it now */
guint tuning_object_number=tuning_object_array->len;
g_object_set (tuning_app, "tuning-object-number", tuning_object_number, NULL);

/* show it in a new tab */
tuning_app_window_add_window_stack (TUNING_APP_WINDOW(window1), tuning_object, tuning_object_number);

/* g_object_get() gave us our own references: release them */
g_ptr_array_unref (tuning_object_array);
g_object_unref (tuning_app);

/* finished */
gtk_window_close (window0);
}

static void
tuning_app_create_tuning_window_cancel_tuning_button_clicked (GtkWidget *widget,
             gpointer   data)
{
g_debug("tuning_app_create_tuning_window_cancel_tuning_button_clicked");
GtkRoot *root = gtk_widget_get_root (GTK_WIDGET (widget));
GtkWindow *window0 = GTK_WINDOW (root);
g_debug("tuning_app_create_tuning_window_cancel_tuning_button_clicked_root_window_0 : %s",gtk_window_get_title (window0));

gtk_window_close (GTK_WINDOW(window0));

}


void
tuning_app_create_tuning_window_activate (TuningAppCreateTuningWindow *tuning_app_create_tuning_window)
{

 g_debug("tuning_app_create_tuning_window_activate"); 

g_signal_connect(GTK_CHECK_BUTTON(tuning_app_create_tuning_window->tuning_app_create_tuning_window_interval_size_convention_actication_enable_check), "toggled", G_CALLBACK(tuning_app_create_tuning_window_interval_size_convention_actication_enable_check_clicked), NULL);


g_signal_connect (
  GTK_BUTTON(tuning_app_create_tuning_window->tuning_app_create_tuning_window_create_tuning_button), "clicked", G_CALLBACK (tuning_app_create_tuning_window_create_tuning_button_clicked),
  NULL);

g_signal_connect (
  GTK_BUTTON(tuning_app_create_tuning_window->tuning_app_create_tuning_window_cancel_tuning_button), "clicked", G_CALLBACK (tuning_app_create_tuning_window_cancel_tuning_button_clicked),
  NULL);


g_debug("End of machine_learning_app_edit_target_data_window_activate");
}





static void
tuning_app_create_tuning_window_class_init (TuningAppCreateTuningWindowClass *class)
{
 g_debug("tuning_app_create_tuning_window_class_init_1");
  G_OBJECT_CLASS (class)->dispose = tuning_app_create_tuning_window_dispose;



 gtk_widget_class_set_template_from_resource (GTK_WIDGET_CLASS (class),
                                               "/home/evrencan/tuning_app/tuning_app_create_tuning_window.ui");


gtk_widget_class_bind_template_child (GTK_WIDGET_CLASS (class), TuningAppCreateTuningWindow, tuning_app_create_tuning_window_name_entry);
gtk_widget_class_bind_template_child (GTK_WIDGET_CLASS (class), TuningAppCreateTuningWindow, tuning_app_create_tuning_window_fundamental_frequency_entry);
gtk_widget_class_bind_template_child (GTK_WIDGET_CLASS (class), TuningAppCreateTuningWindow, tuning_app_create_tuning_window_generative_interval_entry);
gtk_widget_class_bind_template_child (GTK_WIDGET_CLASS (class), TuningAppCreateTuningWindow, tuning_app_create_tuning_window_number_of_main_intervals_entry);
gtk_widget_class_bind_template_child (GTK_WIDGET_CLASS (class), TuningAppCreateTuningWindow, tuning_app_create_tuning_window_number_of_extended_intervals_entry);
gtk_widget_class_bind_template_child (GTK_WIDGET_CLASS (class), TuningAppCreateTuningWindow, tuning_app_create_tuning_window_total_cent_in_octave_entry);
gtk_widget_class_bind_template_child (GTK_WIDGET_CLASS (class), TuningAppCreateTuningWindow, tuning_app_create_tuning_window_interval_size_convention_actication_enable_check);
gtk_widget_class_bind_template_child (GTK_WIDGET_CLASS (class), TuningAppCreateTuningWindow, tuning_app_create_tuning_window_interval_size_convention_min_adjustment);
gtk_widget_class_bind_template_child (GTK_WIDGET_CLASS (class), TuningAppCreateTuningWindow, tuning_app_create_tuning_window_interval_size_convention_max_adjustment);
gtk_widget_class_bind_template_child (GTK_WIDGET_CLASS (class), TuningAppCreateTuningWindow, tuning_app_create_tuning_window_interval_size_convention_min_spin);
gtk_widget_class_bind_template_child (GTK_WIDGET_CLASS (class), TuningAppCreateTuningWindow, tuning_app_create_tuning_window_interval_size_convention_max_spin);

gtk_widget_class_bind_template_child (GTK_WIDGET_CLASS (class), TuningAppCreateTuningWindow, tuning_app_create_tuning_window_create_tuning_button);
gtk_widget_class_bind_template_child (GTK_WIDGET_CLASS (class), TuningAppCreateTuningWindow, tuning_app_create_tuning_window_cancel_tuning_button);
gtk_widget_class_bind_template_child (GTK_WIDGET_CLASS (class), TuningAppCreateTuningWindow, tuning_app_create_tuning_window_message_label);

                                
                                               

 // gtk_widget_class_bind_template_child_private (GTK_WIDGET_CLASS (class), MachineLearningAppEditTargetDataWindow, cancel_button);
}




TuningAppCreateTuningWindow *
tuning_app_create_tuning_window_new (TuningAppWindow *win)
{
g_debug("tuning_app_create_tuning_window_new_1");
//g_print("gtk_window_get_title (win): %s\n",gtk_window_get_title (GTK_WINDOW(win))); 
return g_object_new (TUNING_APP_CREATE_TUNING_WINDOW_TYPE, "transient-for", win, NULL);

}