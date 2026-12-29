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
    
};


G_DEFINE_TYPE(TuningAppCreateTuningWindow, tuning_app_create_tuning_window, GTK_TYPE_WINDOW);

static void
print_hello (GtkWidget *widget,
             gpointer   data)
{
 char* mydata=data; 
 g_print("%s\n",mydata);
}


static void tuning_app_create_tuning_window_interval_size_convention_actication_enable_check_clicked(GtkWidget *widget, gpointer user_data) {
          GtkRoot *root = gtk_widget_get_root (GTK_WIDGET (widget));
        GtkWindow *window0 = GTK_WINDOW (root);         
       if (gtk_check_button_get_active(GTK_CHECK_BUTTON(widget))) {
        g_print("Checked\n");
        
        gtk_widget_set_sensitive (GTK_WIDGET(TUNING_APP_CREATE_TUNING_WINDOW(window0)->tuning_app_create_tuning_window_interval_size_convention_min_spin), TRUE);
   
      gtk_widget_set_sensitive (GTK_WIDGET(TUNING_APP_CREATE_TUNING_WINDOW(window0)->tuning_app_create_tuning_window_interval_size_convention_max_spin), TRUE);

    } else {
        g_print("Unchecked\n");
                gtk_widget_set_sensitive (GTK_WIDGET(TUNING_APP_CREATE_TUNING_WINDOW(window0)->tuning_app_create_tuning_window_interval_size_convention_min_spin), FALSE);
   
      gtk_widget_set_sensitive (GTK_WIDGET(TUNING_APP_CREATE_TUNING_WINDOW(window0)->tuning_app_create_tuning_window_interval_size_convention_max_spin), FALSE);
    }
}




static void
tuning_app_create_tuning_window_dispose (GObject *object)
{

 // gtk_widget_dispose_template (GTK_WIDGET (object), MACHINE_LEARNING_APP_EDIT_TARGET_DATA_WINDOW);
  
  G_OBJECT_CLASS (tuning_app_create_tuning_window_parent_class)->dispose (object);
  g_print("tuning_app_create_tuning_window_dispose\n");  
}


static void
tuning_app_create_tuning_window_init (TuningAppCreateTuningWindow *tuning_app_create_tuning_window)
{
  
   gtk_widget_init_template (GTK_WIDGET (tuning_app_create_tuning_window));
    //GtkWindow *window2=gtk_window_get_transient_for (GTK_WINDOW(edit_target_data_window));
 
 //target_data_number= getTargetDataNumber(window) ;
 
 
    g_print("tuning_app_create_tuning_window_init\n"); 
  }


static void
tuning_app_create_tuning_window_create_tuning_button_clicked (GtkWidget *widget,
             gpointer   data)
{
g_print("tuning_app_create_tuning_window_create_tuning_button_clicked\n");
GtkRoot *root = gtk_widget_get_root (GTK_WIDGET (widget));
GtkWindow *window0 = GTK_WINDOW (root);
g_print("tuning_app_create_tuning_window_create_tuning_button_clicked_root_window_0 : %s\n",gtk_window_get_title (window0));
GtkWindow *window1=gtk_window_get_transient_for(window0);
//GtkApplication *gtk_application=gtk_window_get_application (window0);
//g_print("g_get_application_name: %s\n",g_get_application_name());

TuningApp *tuning_app;
g_object_get (G_OBJECT (TUNING_APP_WINDOW(window1)),"application", &tuning_app,NULL);

guint tuning_object_number;
GValue val = G_VALUE_INIT;
g_value_init (&val, G_TYPE_UINT);
g_object_get (G_OBJECT (tuning_app), "tuning-object-number", &tuning_object_number,NULL);
g_print("tuning-object-number in tuning_app_create_window: %d\n",tuning_object_number);
g_value_unset (&val);



GPtrArray *tuning_object_array = g_ptr_array_new_with_free_func(g_object_unref);
g_value_init (&val, G_TYPE_PTR_ARRAY);
g_value_set_boxed(&val, tuning_object_array);
g_object_get (
G_OBJECT (tuning_app),
"tuning-object-array", &tuning_object_array,
NULL
);

g_value_unset (&val);

const gchar *tuning_name;

gdouble fundamental_frequency;
gdouble generative_interval;
guint number_of_main_intervals;
guint number_of_extended_intervals;
gdouble total_cent_in_octave;
gboolean interval_size_convention_enabled=FALSE;
gdouble interval_size_convention_min_value;
gdouble interval_size_convention_max_value;

GtkEntryBuffer *gtk_name_entry_buffer=gtk_entry_get_buffer (GTK_ENTRY(TUNING_APP_CREATE_TUNING_WINDOW(window0)->tuning_app_create_tuning_window_name_entry));
tuning_name=gtk_entry_buffer_get_text(gtk_name_entry_buffer);
g_print("tuning_name : %s\n",tuning_name);

gtk_name_entry_buffer=gtk_entry_get_buffer (GTK_ENTRY(TUNING_APP_CREATE_TUNING_WINDOW(window0)->tuning_app_create_tuning_window_fundamental_frequency_entry));
fundamental_frequency=g_strtod (
  gtk_entry_buffer_get_text(gtk_name_entry_buffer),
  NULL
);
g_print("fundamental_frequency : %f\n",fundamental_frequency);


gtk_name_entry_buffer=gtk_entry_get_buffer (GTK_ENTRY(TUNING_APP_CREATE_TUNING_WINDOW(window0)->tuning_app_create_tuning_window_generative_interval_entry));
generative_interval=g_strtod (
  gtk_entry_buffer_get_text(gtk_name_entry_buffer),
  NULL
);
g_print("generative_interval : %f\n",generative_interval);


gtk_name_entry_buffer=gtk_entry_get_buffer (GTK_ENTRY(TUNING_APP_CREATE_TUNING_WINDOW(window0)->tuning_app_create_tuning_window_number_of_main_intervals_entry));
number_of_main_intervals=g_ascii_strtoull (
  gtk_entry_buffer_get_text(gtk_name_entry_buffer),
  NULL,
  10
);
g_print("number_of_main_intervals : %d\n",number_of_main_intervals);

gtk_name_entry_buffer=gtk_entry_get_buffer (GTK_ENTRY(TUNING_APP_CREATE_TUNING_WINDOW(window0)->tuning_app_create_tuning_window_number_of_extended_intervals_entry));
number_of_extended_intervals=g_ascii_strtoull (
  gtk_entry_buffer_get_text(gtk_name_entry_buffer),
  NULL,
  10
);
g_print("number_of_extended_intervals : %d\n",number_of_extended_intervals);







gtk_name_entry_buffer=gtk_entry_get_buffer (GTK_ENTRY(TUNING_APP_CREATE_TUNING_WINDOW(window0)->tuning_app_create_tuning_window_total_cent_in_octave_entry));
total_cent_in_octave=g_strtod (
  gtk_entry_buffer_get_text(gtk_name_entry_buffer),
  NULL
);
g_print("number_of_extended_intervals : %f\n",total_cent_in_octave);



interval_size_convention_enabled=FALSE;


if (gtk_check_button_get_active(GTK_CHECK_BUTTON(TUNING_APP_CREATE_TUNING_WINDOW(window0)->tuning_app_create_tuning_window_interval_size_convention_actication_enable_check))) {
    g_print("Checked\n");
    interval_size_convention_enabled=TRUE;
    interval_size_convention_min_value = gtk_adjustment_get_value(GTK_ADJUSTMENT(TUNING_APP_CREATE_TUNING_WINDOW(window0)->tuning_app_create_tuning_window_interval_size_convention_min_adjustment));
interval_size_convention_max_value = gtk_adjustment_get_value(GTK_ADJUSTMENT(TUNING_APP_CREATE_TUNING_WINDOW(window0)->tuning_app_create_tuning_window_interval_size_convention_max_adjustment));
   
} else {
    g_print("Not checked\n");
}











/*gtk_name_entry_buffer=gtk_entry_get_buffer (GTK_ENTRY(TUNING_APP_CREATE_TUNING_WINDOW(window0)->tuning_app_create_tuning_window_interval_size_convention_entry));
interval_size_convention=g_strtod (
  gtk_entry_buffer_get_text(gtk_name_entry_buffer),
  NULL
);
g_print("interval_size_convention : %f\n",interval_size_convention);*/
gdouble interval_size_convention=2.0;


TuningObject *tuning_object=g_object_new (TUNING_OBJECT_TYPE,NULL);


g_value_init (&val, G_TYPE_STRING);
g_value_set_string (&val, tuning_name);
g_object_set_property (G_OBJECT (tuning_object), "tuning-object-name", &val);
g_value_unset (&val);

g_value_init (&val, G_TYPE_DOUBLE);
g_value_set_double (&val, fundamental_frequency);
g_object_set_property (G_OBJECT (tuning_object), "fundamental-frequency", &val);
g_value_unset (&val);

g_value_init (&val, G_TYPE_DOUBLE);
g_value_set_double (&val, generative_interval);
g_object_set_property (G_OBJECT (tuning_object), "generative-interval", &val);
g_value_unset (&val);

g_value_init (&val, G_TYPE_UINT);
g_value_set_uint (&val, number_of_main_intervals);
g_object_set_property (G_OBJECT (tuning_object), "number-of-main-intervals", &val);
g_value_unset (&val);

g_value_init (&val, G_TYPE_UINT);
g_value_set_uint (&val, number_of_extended_intervals);
g_object_set_property (G_OBJECT (tuning_object), "number-of-extended-intervals", &val);
g_value_unset (&val);

g_value_init (&val, G_TYPE_DOUBLE);
g_value_set_double (&val, total_cent_in_octave);
g_object_set_property (G_OBJECT (tuning_object), "total-cent-in-octave", &val);
g_value_unset (&val);

g_value_init (&val, G_TYPE_DOUBLE);
g_value_set_double (&val, interval_size_convention);
g_object_set_property (G_OBJECT (tuning_object), "interval-size-convention", &val);
g_value_unset (&val);

GError **error;
tuning_object_calculate_intervals(tuning_object,error);

g_ptr_array_add (tuning_object_array,tuning_object);


g_value_init (&val, G_TYPE_UINT);
g_value_set_uint (&val, tuning_object_number+1);
g_object_set_property (G_OBJECT (tuning_app),"tuning-object-number", &val);
g_value_unset (&val);



/*g_value_init (&val, G_TYPE_STRING);
//g_value_set_double (&val, fundamental_frequency);
g_object_get_property (G_OBJECT (tuning_object), "tuning-object-name", &val);
g_print("tuning-object-name : %s\n",g_value_get_string (&val));
g_value_unset (&val);



g_value_init (&val, G_TYPE_DOUBLE);
//g_value_set_double (&val, fundamental_frequency);
g_object_get_property (G_OBJECT (tuning_object), "fundamental-frequency", &val);
fundamental_frequency=g_value_get_double (&val);
g_print("fundamental_frequency : %f\n",fundamental_frequency);
g_value_unset (&val);


g_value_init (&val, G_TYPE_DOUBLE);
//g_value_set_double (&val, fundamental_frequency);
g_object_get_property (G_OBJECT (tuning_object), "generative-interval", &val);
generative_interval=g_value_get_double (&val);
g_print("generative_interval : %f\n",generative_interval);
g_value_unset (&val);

g_value_init (&val, G_TYPE_UINT);
//g_value_set_double (&val, fundamental_frequency);
g_object_get_property (G_OBJECT (tuning_object), "number-of-main-intervals", &val);
number_of_main_intervals=g_value_get_uint (&val);
g_print("number_of_main_intervals : %d\n",number_of_main_intervals);
g_value_unset (&val);

g_value_init (&val, G_TYPE_UINT);
//g_value_set_double (&val, fundamental_frequency);
g_object_get_property (G_OBJECT (tuning_object), "number-of-extended-intervals", &val);
number_of_extended_intervals=g_value_get_uint (&val);
g_print("number_of_extended_intervals : %d\n",number_of_extended_intervals);
g_value_unset (&val);

g_value_init (&val, G_TYPE_DOUBLE);
//g_value_set_double (&val, fundamental_frequency);
g_object_get_property (G_OBJECT (tuning_object), "total-cent-in-octave", &val);
total_cent_in_octave=g_value_get_double (&val);
g_print("total_cent_in_octave : %f\n",total_cent_in_octave);
g_value_unset (&val);

g_value_init (&val, G_TYPE_DOUBLE);
//g_value_set_double (&val, fundamental_frequency);
g_object_get_property (G_OBJECT (tuning_object), "interval-size-convention", &val);
interval_size_convention=g_value_get_double (&val);
g_print("interval_size_convention : %f\n",interval_size_convention);*/


g_value_init (&val, G_TYPE_UINT);
g_object_get (G_OBJECT (tuning_app), "tuning-object-number", &tuning_object_number,NULL);
g_print("tuning-object-number in tuning_app_create_window: %d\n",tuning_object_number);
g_value_unset (&val);

g_print("tuning-object-number in tuning_object_array: %d\n",tuning_object_array->len);

tuning_app_window_add_window_stack(TUNING_APP_WINDOW(window1),tuning_object,tuning_object_number);


}

static void
tuning_app_create_tuning_window_cancel_tuning_button_clicked (GtkWidget *widget,
             gpointer   data)
{
g_print("tuning_app_create_tuning_window_cancel_tuning_button_clicked\n");
GtkRoot *root = gtk_widget_get_root (GTK_WIDGET (widget));
GtkWindow *window0 = GTK_WINDOW (root);
g_print("tuning_app_create_tuning_window_cancel_tuning_button_clicked_root_window_0 : %s\n",gtk_window_get_title (window0));

gtk_window_close (GTK_WINDOW(window0));

}


void
tuning_app_create_tuning_window_activate (TuningAppCreateTuningWindow *tuning_app_create_tuning_window)
{

 g_print("tuning_app_create_tuning_window_activate\n"); 

 GtkRoot *root = gtk_widget_get_root (GTK_WIDGET (tuning_app_create_tuning_window));
  GtkWindow *window = GTK_WINDOW (root);

g_signal_connect(GTK_CHECK_BUTTON(tuning_app_create_tuning_window->tuning_app_create_tuning_window_interval_size_convention_actication_enable_check), "toggled", G_CALLBACK(tuning_app_create_tuning_window_interval_size_convention_actication_enable_check_clicked), NULL);


g_signal_connect (
  GTK_BUTTON(tuning_app_create_tuning_window->tuning_app_create_tuning_window_create_tuning_button), "clicked", G_CALLBACK (tuning_app_create_tuning_window_create_tuning_button_clicked),
  NULL);

g_signal_connect (
  GTK_BUTTON(tuning_app_create_tuning_window->tuning_app_create_tuning_window_cancel_tuning_button), "clicked", G_CALLBACK (tuning_app_create_tuning_window_cancel_tuning_button_clicked),
  NULL);


g_print("End of machine_learning_app_edit_target_data_window_activate\n");
}





static void
tuning_app_create_tuning_window_class_init (TuningAppCreateTuningWindowClass *class)
{
 printf("tuning_app_create_tuning_window_class_init_1\n");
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

                                
                                               

 // gtk_widget_class_bind_template_child_private (GTK_WIDGET_CLASS (class), MachineLearningAppEditTargetDataWindow, cancel_button);
}




TuningAppCreateTuningWindow *
tuning_app_create_tuning_window_new (TuningAppWindow *win)
{
printf("tuning_app_create_tuning_window_new_1\n");
//g_print("gtk_window_get_title (win): %s\n",gtk_window_get_title (GTK_WINDOW(win))); 
return g_object_new (TUNING_APP_CREATE_TUNING_WINDOW_TYPE, "transient-for", win, NULL);

}