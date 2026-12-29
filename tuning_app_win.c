#include <math.h>
#include <gtk/gtk.h>
#include "tuning_object.h"
#include "tuning_app.h"
#include "tuning_app_win.h"
#include "tuning_app_create_tuning_window.h"

/* how the numbers in the table are shown: 4 digits after the decimal point */
#define TABLE_NUMBER_FORMAT "%.4f"

struct _TuningAppWindow
{
  GtkWindow parent;
  GtkWidget *tuning_app_file_menu;
  GtkWidget *tuning_app_window_stack;
  GtkWidget *tuning_app_window_stack_sidebar; 
  GtkWidget *tuning_app_window_stack_switcher; 
  GtkWidget *tuning_app_window_create_new_tuning_button; 
};


G_DEFINE_TYPE(TuningAppWindow, tuning_app_window, GTK_TYPE_WINDOW);

#define N_SLIDERS 7

/* Everything that belongs to one tab, so that the callbacks can find it. */
typedef struct
{
  TuningObject  *tuning_object;                  /* own reference */
  GListStore    *result;                         /* rows of the table, own reference */
  GtkWidget     *message;                        /* label for errors and "Saved" */
  GtkAdjustment *fundamental_frequency;
  GtkAdjustment *generative_interval;
  GtkAdjustment *number_of_main_intervals;
  GtkAdjustment *number_of_extended_intervals;
  GtkAdjustment *total_cent;
  GtkAdjustment *lower_limit;
  GtkAdjustment *upper_limit;
  GtkWidget     *lower_limit_enabled;            /* check button */
  GtkWidget     *upper_limit_enabled;            /* check button */

  /* the first configuration, for "Reset Tuning" */
  GtkAdjustment *sliders[N_SLIDERS];             /* the seven sliders from above */
  gdouble        first_values[N_SLIDERS];        /* their values when the tab was opened */
  gboolean       first_lower_limit_enabled;
  gboolean       first_upper_limit_enabled;
  gboolean       resetting;                      /* TRUE while all values are being reset */
  gboolean       has_error;                      /* TRUE if the current values cannot be calculated */
} TuningTab;

static void
tuning_tab_free (gpointer data)
{
  TuningTab *tab = data;

  g_object_unref (tab->tuning_object);
  g_object_unref (tab->result);
  g_free (tab);
}


static void
tuning_app_window_dispose (GObject *object)
{

 // gtk_widget_dispose_template (GTK_WIDGET (object), MACHINE_LEARNING_APP_EDIT_TARGET_DATA_WINDOW);
  
  G_OBJECT_CLASS (tuning_app_window_parent_class)->dispose (object);
  g_debug("tuning_app_window_dispose");  
}


static void
tuning_app_window_init (TuningAppWindow *tuning_app_window)
{


  GtkBuilder *builder;
  GMenuModel *tuning_app_file_menu;
  gtk_widget_init_template (GTK_WIDGET (tuning_app_window));
  builder = gtk_builder_new_from_resource ("/home/evrencan/tuning_app/tuning_app_file_menu.ui");
  tuning_app_file_menu = G_MENU_MODEL (gtk_builder_get_object (builder, "tuning_app_file_menu"));
  gtk_menu_button_set_menu_model (GTK_MENU_BUTTON (tuning_app_window->tuning_app_file_menu), tuning_app_file_menu);
  //gtk_menu_button_set_label (priv->menu,"File");

  g_object_unref (builder);

  
//   gtk_widget_init_template (GTK_WIDGET (tuning_app_window));
    //GtkWindow *window2=gtk_window_get_transient_for (GTK_WINDOW(edit_target_data_window));
 
 //target_data_number= getTargetDataNumber(window) ;
 
 
    g_debug("tuning_app_window_init"); 
  }


static void
tuning_app_window_setup_listitem_cb (GtkListItemFactory *factory,
                   GtkListItem        *list_item,gpointer data)
{
  
 // g_print("This is machine_learning_app_edit_target_data_setup_listitem_cb\n");
  //GtkWidget *grid;
  
  
  GtkWidget *label = gtk_label_new ("");
  gtk_list_item_set_child (list_item, label);
  
}




static void
tuning_app_window_bind_listitem_cb (GtkListItemFactory *factory,
                  GtkListItem        *list_item,gpointer data)
{
  //g_print("This is machine_learning_app_edit_target_data_bind_listitem_cb\n");
  //g_print("GPOINTER_TO_UINT(data) is %d\n",GPOINTER_TO_UINT(data));
  GtkWidget *label;
  label = gtk_list_item_get_child (list_item);
  gtk_label_set_label (GTK_LABEL (label),
                       gtk_string_list_get_string (gtk_list_item_get_item (list_item),GPOINTER_TO_UINT(data))); 
}


/* Adds one column to the table. "index" says which text of each row it shows. */
static void
tuning_app_window_add_column (GtkColumnView *column_view,
                              const gchar   *title,
                              guint          index)
{
  GtkListItemFactory *factory = gtk_signal_list_item_factory_new ();

  g_signal_connect (factory, "setup", G_CALLBACK (tuning_app_window_setup_listitem_cb), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (tuning_app_window_bind_listitem_cb), GUINT_TO_POINTER (index));

  GtkColumnViewColumn *column = gtk_column_view_column_new (title, factory);   /* takes over the factory */

  gtk_column_view_append_column (column_view, column);
  g_object_unref (column);   /* the table keeps its own reference */
}


static void
tuning_app_window_create_new_tuning_button_button_clicked (GtkWidget *widget,
             gpointer   data)
{
g_debug("tuning_app_window_create_new_tuning_button_button_clicked");
GtkRoot *root = gtk_widget_get_root (GTK_WIDGET (widget));
GtkWindow *window0 = GTK_WINDOW (root);
g_debug("machine_learning_app_edit_target_labels_create_new_target_button_clicked_root_window_0 : %s",gtk_window_get_title (window0));

TuningAppCreateTuningWindow *win;
  win = tuning_app_create_tuning_window_new (TUNING_APP_WINDOW(window0));
  gtk_window_present (GTK_WINDOW (win));
  tuning_app_create_tuning_window_activate (win);

}


/* "data" is the TuningObject that is shown in the tab of this button */
static void
on_tuning_app_window_cancel_tuning_button_clicked (GtkWidget *widget,
             gpointer   data)
{
g_debug("on_tuning_app_window_cancel_tuning_button_clicked");
TuningObject *tuning_object = TUNING_OBJECT (data);
GtkRoot *root = gtk_widget_get_root (GTK_WIDGET (widget));
GtkWindow *window0 = GTK_WINDOW (root);
GtkStack *stack = GTK_STACK(TUNING_APP_WINDOW(window0)->tuning_app_window_stack);
GtkWidget *current_child = gtk_stack_get_visible_child(stack);
GtkWidget *next_visible = gtk_widget_get_next_sibling(current_child);
GtkWidget *previous_visible = gtk_widget_get_prev_sibling(current_child);

/* 1. close the tab and show the next or the previous one */
gtk_stack_remove(stack, current_child);

if (next_visible) {
        gtk_stack_set_visible_child(stack, next_visible);
    }
else if (previous_visible)
{
        gtk_stack_set_visible_child(stack, previous_visible);
}

/* 2. remove exactly this tuning from the list. It is found by the object itself and not
 * by its position, because the positions change when another tuning is removed. */
TuningApp *tuning_app = NULL;
GPtrArray *tuning_object_array = NULL;
g_object_get (window0, "application", &tuning_app, NULL);
g_object_get (tuning_app, "tuning-object-array", &tuning_object_array, NULL);

g_ptr_array_remove (tuning_object_array, tuning_object);
g_object_set (tuning_app, "tuning-object-number", tuning_object_array->len, NULL);

/* g_object_get() gave us our own references: release them */
g_ptr_array_unref (tuning_object_array);
g_object_unref (tuning_app);
}

/* Writes the value of a slider into its entry field. */
static void
tuning_app_window_show_value (GtkAdjustment *adjustment, gpointer data)
{
  gchar buffer[256];
  guint digits = GPOINTER_TO_UINT (g_object_get_data (G_OBJECT (data), "digits"));

  g_ascii_formatd (buffer, sizeof (buffer), digits == 0 ? "%.0f" : "%.4f",
                   gtk_adjustment_get_value (adjustment));
  gtk_editable_set_text (GTK_EDITABLE (data), buffer);
}


/* Enter was pressed in an entry field: moves the slider to the typed number. */
static void
tuning_app_window_entry_activated (GtkEntry *entry, gpointer data)
{
  GtkAdjustment *adjustment = GTK_ADJUSTMENT (data);
  gchar *text = g_strdup (gtk_editable_get_text (GTK_EDITABLE (entry)));
  gchar *end = NULL;

  tuning_app_window_show_value (adjustment, entry);   /* the text of the current value */

  if (!g_str_equal (text, gtk_editable_get_text (GTK_EDITABLE (entry))))
    {
      gdouble value = g_ascii_strtod (g_strdelimit (g_strstrip (text), ",", '.'), &end);

      /* only if the whole text is a number; otherwise the old value stays */
      if (end != text && *end == '\0' && value == value)
        {
          if (GPOINTER_TO_UINT (g_object_get_data (G_OBJECT (entry), "digits")) == 0)
            value = floor (value + 0.5);
          gtk_adjustment_set_value (adjustment, value);
        }
    }
  g_free (text);
}


/* An entry field was left, for example by clicking "Save Tuning": use the typed number. */
static void
tuning_app_window_entry_left (GtkEventControllerFocus *controller, gpointer data)
{
  GtkWidget *entry = gtk_event_controller_get_widget (GTK_EVENT_CONTROLLER (controller));

  tuning_app_window_entry_activated (GTK_ENTRY (entry), data);
}


/* The mouse wheel should scroll the page and not change a slider by accident. */
static void
tuning_app_window_ignore_mouse_wheel (GtkWidget *scale)
{
  GListModel *controllers = gtk_widget_observe_controllers (scale);

  for (guint i = 0; i < g_list_model_get_n_items (controllers); i++)
    {
      GtkEventController *controller = g_list_model_get_item (controllers, i);

      if (GTK_IS_EVENT_CONTROLLER_SCROLL (controller))
        gtk_event_controller_set_propagation_phase (controller, GTK_PHASE_NONE);
      g_object_unref (controller);
    }
  g_object_unref (controllers);
}


/* Adds one value to the grid, starting at "row": title, entry field and slider.
 * If "check" is not NULL, an "Enabled" check button is added below the title.
 * digits: 0 for whole numbers, 4 for decimal numbers. */
static GtkAdjustment *
tuning_app_window_add_field (GtkGrid     *grid,
                             gint         row,
                             const gchar *title,
                             gdouble      value,
                             gdouble      min,
                             gdouble      max,
                             guint        digits,
                             GtkWidget  **check)
{
  /* a value from the configuration file may be outside the usual range */
  GtkAdjustment *adjustment = gtk_adjustment_new (value, MIN (min, value), MAX (max, value),
                                                  digits == 0 ? 1.0 : 0.01, digits == 0 ? 5.0 : 0.1, 0.0);
  gchar *markup = g_strdup_printf ("<big>%s</big>", title);
  GtkWidget *label = gtk_label_new (NULL);
  GtkWidget *entry = gtk_entry_new ();
  GtkWidget *scale = gtk_scale_new (GTK_ORIENTATION_HORIZONTAL, adjustment);

  gtk_label_set_markup (GTK_LABEL (label), markup);
  g_free (markup);

  g_object_set_data (G_OBJECT (entry), "digits", GUINT_TO_POINTER (digits));
  gtk_range_set_round_digits (GTK_RANGE (scale), digits);
  tuning_app_window_ignore_mouse_wheel (scale);
  tuning_app_window_show_value (adjustment, entry);

  g_signal_connect (adjustment, "value-changed", G_CALLBACK (tuning_app_window_show_value), entry);
  g_signal_connect (entry, "activate", G_CALLBACK (tuning_app_window_entry_activated), adjustment);

  GtkEventController *focus = gtk_event_controller_focus_new ();
  g_signal_connect (focus, "leave", G_CALLBACK (tuning_app_window_entry_left), adjustment);
  gtk_widget_add_controller (entry, focus);   /* takes over the controller */

  gtk_grid_attach (grid, label, 0, row++, 1, 1);
  if (check != NULL)
    {
      *check = gtk_check_button_new_with_label ("Enabled");
      gtk_grid_attach (grid, *check, 0, row++, 1, 1);
    }
  gtk_grid_attach (grid, entry, 0, row++, 1, 1);
  gtk_grid_attach (grid, scale, 0, row, 1, 1);

  return adjustment;
}


/* Shows the current results of "tuning_object" in the table: first all old rows are
 * removed, then two rows for every interval are added (upward and downward).
 * It can be called again whenever the intervals were calculated again. */
static void
tuning_app_window_fill_table (GListStore *result, TuningObject *tuning_object)
{
guint number_of_main_intervals;
guint number_of_extended_intervals;
guint total_number_of_intervals;
gdouble **interval_array; 
guint **interval_ascended_order_index_array;
gdouble **interval_size_in_cents_array;
gdouble **transposed_interval_array;
gdouble **transposed_interval_size_in_cents_array;
GList *name_list_1;
GList *name_list_2;
GString *g_string_1=NULL;
GtkStringList  *tuning_object_data_string_object_list=NULL; 
gchar buffer[256];

g_object_get (G_OBJECT (tuning_object),
               "number-of-main-intervals", &number_of_main_intervals,
               "number-of-extended-intervals", &number_of_extended_intervals,
               "interval-array", &interval_array,
               "transposed-interval-array", &transposed_interval_array,
               "interval-ascended-order-index-array", &interval_ascended_order_index_array, 
               "interval-size-in-cents-array", &interval_size_in_cents_array,
               "transposed-interval-size-in-cents-array",&transposed_interval_size_in_cents_array,
               "name-list-1",&name_list_1,
               "name-list-2",&name_list_2, 
               NULL);

if (name_list_1 == NULL)      /* nothing calculated yet: the table stays empty */
{
  g_list_store_remove_all (result);
  return;
}

/* the new rows are collected first, so that the table is updated only once */
GPtrArray *rows = g_ptr_array_new_with_free_func (g_object_unref);

total_number_of_intervals=number_of_main_intervals+number_of_extended_intervals;

for (guint i=0;i<total_number_of_intervals;i++)
  {

   g_debug("*(*interval_array+0)+%d): %f",i,*(*(interval_array+0)+i));
   
   
g_string_1=(GString*) g_list_nth_data (
  name_list_1,
  2*i
);
 g_debug("g_list_nth_data (name_list_1,%d): %s",2*i,g_string_1->str);

g_string_1=(GString*) g_list_nth_data (
  name_list_2,
  2*i
);
 g_debug("g_list_nth_data (name_list_1,%d): %s",2*i,g_string_1->str);


g_debug("*(*interval_array+1)+%d): %f",i,*(*(interval_array+1)+i));

g_string_1=(GString*) g_list_nth_data (
  name_list_1,
  2*i+1
);
 g_debug("g_list_nth_data (name_list_1,%d): %s",2*i+1,g_string_1->str);

g_string_1=(GString*) g_list_nth_data (
  name_list_2,
  2*i+1
);
 g_debug("g_list_nth_data (name_list_1,%d): %s",2*i+1,g_string_1->str);

  }

g_debug("tuning_object_data_string_object_list starts");



for (gint i=total_number_of_intervals-1;i>=0;i--)
{
tuning_object_data_string_object_list=gtk_string_list_new (NULL); 
g_debug("i: %d",i);
g_debug("sizeof (buffer): %ld",sizeof (buffer));
g_string_1=(GString*) g_list_nth_data (
  name_list_1,
  2*i
);
gtk_string_list_append
(
tuning_object_data_string_object_list,
g_string_1->str
);
g_debug("g_list_nth_data (name_list_1,%d): %s",2*i,g_string_1->str);

g_string_1=(GString*) g_list_nth_data (
  name_list_2,
  2*i
);
gtk_string_list_append
(
tuning_object_data_string_object_list,
g_string_1->str
);
g_debug("g_list_nth_data (name_list_1,%d): %s",2*i,g_string_1->str);
g_debug("*(*(interval_array+0)+%d): %f",i,*(*(interval_array+0)+i));
buffer[0]=0;
gtk_string_list_append
(
tuning_object_data_string_object_list,
g_ascii_formatd (buffer,sizeof (buffer),TABLE_NUMBER_FORMAT,*(*(interval_array+0)+i))
);

g_debug("buffer: %s",buffer);

g_debug("*(*(interval_size_in_cents_array+0)+%d): %f",i,*(*(interval_size_in_cents_array+0)+i));
buffer[0]=0;
gtk_string_list_append
(
tuning_object_data_string_object_list,
g_ascii_formatd (buffer,sizeof (buffer),TABLE_NUMBER_FORMAT,*(*(interval_size_in_cents_array+0)+i))
);
g_debug("buffer: %s",buffer);

buffer[0]=0;
gtk_string_list_append
(
tuning_object_data_string_object_list,
g_ascii_formatd (buffer,sizeof (buffer),TABLE_NUMBER_FORMAT,*(*(transposed_interval_array+0)+i))
);

g_debug("buffer: %s",buffer);
buffer[0]=0;
gtk_string_list_append
(
tuning_object_data_string_object_list,
g_ascii_formatd (buffer,sizeof (buffer),TABLE_NUMBER_FORMAT,*(*(transposed_interval_size_in_cents_array+0)+i))
);

guint ascended_order=*(*(interval_ascended_order_index_array+0)+total_number_of_intervals-1-i);
g_debug("ascended_order: %d",ascended_order);
g_debug("*(*(transposed_interval_array+0)+%d): %f",ascended_order,*(*(transposed_interval_array+0)+ascended_order));

g_string_1=(GString*) g_list_nth_data (
  name_list_2,
  2*ascended_order
);

g_debug("ascending_order in terms of a and v: %s",g_string_1->str);

gtk_string_list_append
(
tuning_object_data_string_object_list,
g_string_1->str
);

buffer[0]=0;
gtk_string_list_append
(
tuning_object_data_string_object_list,
g_ascii_formatd (buffer,sizeof (buffer),TABLE_NUMBER_FORMAT,*(*(transposed_interval_array+0)+ascended_order))
);

buffer[0]=0;
gtk_string_list_append
(
tuning_object_data_string_object_list,
g_ascii_formatd (buffer,sizeof (buffer),TABLE_NUMBER_FORMAT,*(*(transposed_interval_size_in_cents_array+0)+ascended_order))
);
g_ptr_array_add (rows, tuning_object_data_string_object_list);
}




for (gint i=0;i<total_number_of_intervals;i++)
{

tuning_object_data_string_object_list=gtk_string_list_new (NULL); 
g_debug("i: %d",i);
g_debug("ii: %d",2*i+1);
g_debug("sizeof (buffer): %ld",sizeof (buffer));
g_string_1=(GString*) g_list_nth_data (
  name_list_1,
  2*i+1
);
gtk_string_list_append
(
tuning_object_data_string_object_list,
g_string_1->str
);
g_debug("g_list_nth_data (name_list_1,%d): %s",2*i+1,g_string_1->str);

g_string_1=(GString*) g_list_nth_data (
  name_list_2,
  2*i+1
);
gtk_string_list_append
(
tuning_object_data_string_object_list,
g_string_1->str
);
g_debug("g_list_nth_data (name_list_1,%d): %s",2*i+1,g_string_1->str);
g_debug("*(*(interval_array+1)+%d): %f",2*i+1,*(*(interval_array+1)+i));
buffer[0]=0;
gtk_string_list_append
(
tuning_object_data_string_object_list,
g_ascii_formatd (buffer,sizeof (buffer),TABLE_NUMBER_FORMAT,*(*(interval_array+1)+i))
);

g_debug("buffer: %s",buffer);

g_debug("*(*(interval_size_in_cents_array+1)+%d): %f",i,*(*(interval_size_in_cents_array+1)+i));
buffer[0]=0;
gtk_string_list_append
(
tuning_object_data_string_object_list,
g_ascii_formatd (buffer,sizeof (buffer),TABLE_NUMBER_FORMAT,*(*(interval_size_in_cents_array+1)+i))
);
g_debug("buffer: %s",buffer);

buffer[0]=0;
gtk_string_list_append
(
tuning_object_data_string_object_list,
g_ascii_formatd (buffer,sizeof (buffer),TABLE_NUMBER_FORMAT,*(*(transposed_interval_array+1)+i))
);

g_debug("buffer: %s",buffer);
buffer[0]=0;
gtk_string_list_append
(
tuning_object_data_string_object_list,
g_ascii_formatd (buffer,sizeof (buffer),TABLE_NUMBER_FORMAT,*(*(transposed_interval_size_in_cents_array+1)+i))
);

guint ascended_order=*(*(interval_ascended_order_index_array+1)+i);
g_debug("ascended_order: %d",ascended_order);
g_debug("*(*(transposed_interval_array+1)+%d): %f",ascended_order,*(*(transposed_interval_array+1)+ascended_order));

g_string_1=(GString*) g_list_nth_data (
  name_list_2,
  2*ascended_order+1
);

g_debug("ascending_order in terms of a and v: %s",g_string_1->str);

gtk_string_list_append
(
tuning_object_data_string_object_list,
g_string_1->str
);

buffer[0]=0;
gtk_string_list_append
(
tuning_object_data_string_object_list,
g_ascii_formatd (buffer,sizeof (buffer),TABLE_NUMBER_FORMAT,*(*(transposed_interval_array+1)+ascended_order))
);

buffer[0]=0;
gtk_string_list_append
(
tuning_object_data_string_object_list,
g_ascii_formatd (buffer,sizeof (buffer),TABLE_NUMBER_FORMAT,*(*(transposed_interval_size_in_cents_array+1)+ascended_order))
);
g_ptr_array_add (rows, tuning_object_data_string_object_list);


}

g_debug("tuning_object_data_string_object_list starts");

/* replace all old rows by the new ones; the table takes its own references */
g_list_store_splice (result, 0, g_list_model_get_n_items (G_LIST_MODEL (result)), rows->pdata, rows->len);
g_ptr_array_unref (rows);

g_debug("g_list_store_splice (result, ...) finished");
}

/* Shows a text below the table, in red if it is an error. */
static void
tuning_app_window_show_message (TuningTab *tab, const gchar *text, gboolean is_error)
{
  gtk_label_set_text (GTK_LABEL (tab->message), text);
  if (is_error)
    gtk_widget_add_css_class (tab->message, "error");
  else
    gtk_widget_remove_css_class (tab->message, "error");
}


/* A value of the tab was changed: calculates the intervals again and updates the table.
 * Audio and visualization can be updated here as well. */
static void
tuning_app_window_update_tuning (TuningTab *tab)
{
  GError *error = NULL;

  if (tab->resetting)      /* wait until all values are back, then update once */
    return;

  g_object_set (tab->tuning_object,
                "fundamental-frequency", gtk_adjustment_get_value (tab->fundamental_frequency),
                "generative-interval", gtk_adjustment_get_value (tab->generative_interval),
                "number-of-main-intervals", (guint) gtk_adjustment_get_value (tab->number_of_main_intervals),
                "number-of-extended-intervals", (guint) gtk_adjustment_get_value (tab->number_of_extended_intervals),
                "total-cent", gtk_adjustment_get_value (tab->total_cent),
                "interval-size-convention-lower-limit", gtk_adjustment_get_value (tab->lower_limit),
                "interval-size-convention-upper-limit", gtk_adjustment_get_value (tab->upper_limit),
                "interval-size-convention-lower-limit-is-set",
                gtk_check_button_get_active (GTK_CHECK_BUTTON (tab->lower_limit_enabled)),
                "interval-size-convention-upper-limit-is-set",
                gtk_check_button_get_active (GTK_CHECK_BUTTON (tab->upper_limit_enabled)),
                NULL);

  if (!tuning_object_calculate_intervals (tab->tuning_object, &error))
    {
      /* the table keeps the last correct results */
      tab->has_error = TRUE;
      tuning_app_window_show_message (tab, error != NULL ? error->message : "calculation failed", TRUE);
      g_clear_error (&error);
      return;
    }

  tab->has_error = FALSE;
  tuning_app_window_show_message (tab, "", FALSE);
  tuning_app_window_fill_table (tab->result, tab->tuning_object);
}


/* Returns a new file name such as "Tuning-1_2026-12-29_13-10-05.txt" that does not exist yet. */
static gchar *
tuning_app_window_new_file_name (const gchar *tuning_name)
{
  gchar *name = g_strdup (tuning_name != NULL && *tuning_name != '\0' ? tuning_name : "tuning");
  GDateTime *now = g_date_time_new_now_local ();
  gchar *time = g_date_time_format (now, "%Y-%m-%d_%H-%M-%S");

  g_strdelimit (name, "/\\:*?\"<>| \t\n", '_');      /* not allowed or unhandy in file names */
  if (*name == '.' || *name == '-')
    *name = '_';

  gchar *file_name = g_strdup_printf ("%s_%s.txt", name, time);

  /* saved twice in the same second: add a number, so that no file is overwritten */
  for (guint i = 2; g_file_test (file_name, G_FILE_TEST_EXISTS); i++)
    {
      g_free (file_name);
      file_name = g_strdup_printf ("%s_%s_%u.txt", name, time, i);
    }

  g_free (time);
  g_date_time_unref (now);
  g_free (name);
  return file_name;
}


/* "Save Tuning": writes the current values of this tuning to a new file in the folder in
 * which the program was started. The file can be opened again with ./tuning_app FILE. */
static void
on_tuning_app_window_save_tuning_button_clicked (GtkWidget *widget G_GNUC_UNUSED, gpointer data)
{
  TuningTab *tab = data;
  GError *error = NULL;
  gchar *message;

  if (tab->has_error)
    {
      /* such a file could not be opened again */
      tuning_app_window_show_message (tab, "Not saved: please correct the values first, or use Reset Tuning.", TRUE);
      return;
    }

  gchar *file_name = tuning_app_window_new_file_name (tuning_object_get_tuning_name (tab->tuning_object));
  gchar *json = tuning_object_to_json (tab->tuning_object);

  if (g_file_set_contents (file_name, json, -1, &error))
    {
      gchar *folder = g_get_current_dir ();
      message = g_strdup_printf ("Saved: %s/%s", folder, file_name);
      tuning_app_window_show_message (tab, message, FALSE);
      g_free (folder);
    }
  else
    {
      message = g_strdup_printf ("Not saved: %s", error->message);
      tuning_app_window_show_message (tab, message, TRUE);
      g_clear_error (&error);
    }

  g_free (message);
  g_free (json);
  g_free (file_name);
}


/* "Reset Tuning": brings back the values the tab was opened with. */
static void
on_tuning_app_window_reset_tuning_button_clicked (GtkWidget *widget G_GNUC_UNUSED, gpointer data)
{
  TuningTab *tab = data;

  tab->resetting = TRUE;
  for (guint a = 0; a < N_SLIDERS; a++)
    {
      gtk_adjustment_set_value (tab->sliders[a], tab->first_values[a]);
      /* also corrects an entry field with a typed number that was not confirmed with Enter */
      g_signal_emit_by_name (tab->sliders[a], "value-changed");
    }
  gtk_check_button_set_active (GTK_CHECK_BUTTON (tab->lower_limit_enabled), tab->first_lower_limit_enabled);
  gtk_check_button_set_active (GTK_CHECK_BUTTON (tab->upper_limit_enabled), tab->first_upper_limit_enabled);
  tab->resetting = FALSE;

  tuning_app_window_update_tuning (tab);
}


void tuning_app_window_add_window_stack(TuningAppWindow *tuning_app_window,TuningObject *tuning_object,guint i)
{
GtkWidget *grid=gtk_grid_new ();
GtkWidget *button;
gtk_grid_set_column_spacing (
  GTK_GRID(grid),
  10
);
 gtk_grid_set_row_spacing (
  GTK_GRID(grid),
  10
);

GtkWidget *scrolled_window=gtk_scrolled_window_new ();

gtk_scrolled_window_set_policy (
  GTK_SCROLLED_WINDOW(scrolled_window),
 GTK_POLICY_AUTOMATIC,
  GTK_POLICY_AUTOMATIC
);

gtk_scrolled_window_set_min_content_height (
  GTK_SCROLLED_WINDOW(scrolled_window),
  200
);

gtk_scrolled_window_set_min_content_width (
  GTK_SCROLLED_WINDOW(scrolled_window),
  400
);

/* the table uses all the remaining width; if it is too narrow, it can be scrolled */
gtk_widget_set_hexpand (scrolled_window, TRUE);

GtkWidget *gtk_box=gtk_box_new (GTK_ORIENTATION_HORIZONTAL,10);
GtkWidget *gtk_save_cancel_tuning_button_box=gtk_box_new (GTK_ORIENTATION_HORIZONTAL,10);
GtkWidget *gtk_main_box=gtk_box_new (GTK_ORIENTATION_VERTICAL,10);





gdouble fundamental_frequency;
gdouble generative_interval;
guint number_of_main_intervals;
guint number_of_extended_intervals;
gdouble total_cent;
gdouble interval_size_convention_lower_limit;
gdouble interval_size_convention_upper_limit;
gboolean interval_size_convention_lower_limit_is_set;
gboolean interval_size_convention_upper_limit_is_set;
gchar *tuning_object_name;



g_object_get (G_OBJECT (tuning_object),
               "tuning-name", &tuning_object_name, 
               "fundamental-frequency", &fundamental_frequency,
               "generative-interval", &generative_interval,
               "number-of-main-intervals", &number_of_main_intervals,
               "number-of-extended-intervals", &number_of_extended_intervals,
               "total-cent", &total_cent,
               "interval-size-convention-lower-limit", &interval_size_convention_lower_limit,
               "interval-size-convention-upper-limit", &interval_size_convention_upper_limit,
               "interval-size-convention-lower-limit-is-set", &interval_size_convention_lower_limit_is_set,
               "interval-size-convention-upper-limit-is-set", &interval_size_convention_upper_limit_is_set,
               NULL);




g_debug("*tuning_object_name->str: %s",tuning_object_name);

g_debug("generative_interval: %f",generative_interval);

g_debug("number_of_main_intervals: %d",number_of_main_intervals);

g_debug("number-of-extended-intervals: %d",number_of_extended_intervals);

GListStore *result;
result = g_list_store_new (GTK_TYPE_STRING_LIST);
GtkWidget *tuning_object_data_string_column_view=gtk_column_view_new (NULL);
//GtkWidget *gtk_stack_switcher;

/* the order of the titles is the order of the texts in each row (see below) */
const gchar *column_titles[] = {
  "Interval",
  "In terms of a and v",
  "Ratio (decimals)",
  "Size in cents",
  "Transposed ratio (decimals)",
  "Transposed interval size in cents",
  "Ascending in terms of a and v",
  "Ascending transposed ratio (decimals)",
  "Ascending transposed size in cents",
};

for (guint column=0;column<G_N_ELEMENTS (column_titles);column++)
  tuning_app_window_add_column (GTK_COLUMN_VIEW(tuning_object_data_string_column_view),
                                column_titles[column],
                                column);


tuning_app_window_fill_table (result, tuning_object);

GtkSingleSelection *selection = gtk_single_selection_new (G_LIST_MODEL (result));   /* takes over "result" */
gtk_column_view_set_model (
  GTK_COLUMN_VIEW(tuning_object_data_string_column_view),
  GTK_SELECTION_MODEL(selection)
   );
g_object_unref (selection);   /* the table keeps its own reference */

gtk_column_view_set_show_column_separators (
  GTK_COLUMN_VIEW(tuning_object_data_string_column_view),
  1
);

/* the sliders and entry fields; the ranges can be changed here */
TuningTab *tab = g_new0 (TuningTab, 1);
tab->tuning_object = g_object_ref (tuning_object);
tab->result = g_object_ref (result);

tab->fundamental_frequency = tuning_app_window_add_field (GTK_GRID (grid), 0,
  "Fundamental Frequency: ", fundamental_frequency, 1.0, 2000.0, 4, NULL);
tab->generative_interval = tuning_app_window_add_field (GTK_GRID (grid), 3,
  "Generative Interval: ", generative_interval, 1.0, 4.0, 4, NULL);
tab->number_of_main_intervals = tuning_app_window_add_field (GTK_GRID (grid), 6,
  "Number of Main Intervals: ", number_of_main_intervals, 1.0, 100.0, 0, NULL);
tab->number_of_extended_intervals = tuning_app_window_add_field (GTK_GRID (grid), 9,
  "Number of Extended Intervals: ", number_of_extended_intervals, 0.0, 100.0, 0, NULL);
tab->total_cent = tuning_app_window_add_field (GTK_GRID (grid), 12,
  "Total Cent: ", total_cent, 1.0, 2400.0, 4, NULL);
tab->lower_limit = tuning_app_window_add_field (GTK_GRID (grid), 15,
  "Interval Size Convention Lower Limit: ", interval_size_convention_lower_limit, 0.1, 4.0, 4,
  &tab->lower_limit_enabled);
tab->upper_limit = tuning_app_window_add_field (GTK_GRID (grid), 19,
  "Interval Size Convention Upper Limit: ", interval_size_convention_upper_limit, 0.1, 4.0, 4,
  &tab->upper_limit_enabled);

gtk_check_button_set_active (GTK_CHECK_BUTTON (tab->lower_limit_enabled), interval_size_convention_lower_limit_is_set);
gtk_check_button_set_active (GTK_CHECK_BUTTON (tab->upper_limit_enabled), interval_size_convention_upper_limit_is_set);

/* always visible, so that the window does not jump when a message appears */
tab->message = gtk_label_new ("");
gtk_label_set_wrap (GTK_LABEL (tab->message), TRUE);      /* a long path must not widen the window */
gtk_label_set_wrap_mode (GTK_LABEL (tab->message), PANGO_WRAP_WORD_CHAR);

/* from now on, every change updates the table */
GtkAdjustment *adjustments[N_SLIDERS] = {
  tab->fundamental_frequency, tab->generative_interval, tab->number_of_main_intervals,
  tab->number_of_extended_intervals, tab->total_cent, tab->lower_limit, tab->upper_limit,
};
for (guint a=0;a<N_SLIDERS;a++)
{
  /* remember the first configuration for "Reset Tuning" */
  tab->sliders[a] = adjustments[a];
  tab->first_values[a] = gtk_adjustment_get_value (adjustments[a]);
  g_signal_connect_swapped (adjustments[a], "value-changed", G_CALLBACK (tuning_app_window_update_tuning), tab);
}
tab->first_lower_limit_enabled = interval_size_convention_lower_limit_is_set;
tab->first_upper_limit_enabled = interval_size_convention_upper_limit_is_set;
g_signal_connect_swapped (tab->lower_limit_enabled, "toggled", G_CALLBACK (tuning_app_window_update_tuning), tab);
g_signal_connect_swapped (tab->upper_limit_enabled, "toggled", G_CALLBACK (tuning_app_window_update_tuning), tab);

/* "tab" is freed together with the tab */
g_object_set_data_full (G_OBJECT (gtk_main_box), "tuning-tab", tab, tuning_tab_free);


/* the sliders and entry fields can be scrolled up and down on small screens */
GtkWidget *grid_scrolled_window=gtk_scrolled_window_new ();
gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW(grid_scrolled_window), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW(grid_scrolled_window), grid);
gtk_widget_set_margin_end (grid, 15);      /* room for the scroll bar */
gtk_widget_set_vexpand (grid_scrolled_window, TRUE);

gtk_box_append (GTK_BOX(gtk_box),grid_scrolled_window);

gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW (scrolled_window), tuning_object_data_string_column_view);

gtk_box_append (GTK_BOX(gtk_box),scrolled_window);


gtk_box_append (GTK_BOX(gtk_main_box),gtk_box);
gtk_box_append (GTK_BOX(gtk_main_box),tab->message);

button = gtk_button_new_with_label("Save Tuning");

gtk_widget_set_hexpand(button, TRUE); 

gtk_widget_set_halign(button, GTK_ALIGN_FILL);
g_signal_connect(button, "clicked", G_CALLBACK(on_tuning_app_window_save_tuning_button_clicked), tab);
gtk_box_append (GTK_BOX(gtk_save_cancel_tuning_button_box),button);

button = gtk_button_new_with_label("Reset Tuning");

gtk_widget_set_hexpand(button, TRUE); 

gtk_widget_set_halign(button, GTK_ALIGN_FILL);
g_signal_connect(button, "clicked", G_CALLBACK(on_tuning_app_window_reset_tuning_button_clicked), tab);
gtk_box_append (GTK_BOX(gtk_save_cancel_tuning_button_box),button);

button = gtk_button_new_with_label("Cancel Tuning");

gtk_widget_set_hexpand(button, TRUE); 


gtk_widget_set_halign(button, GTK_ALIGN_FILL);
g_signal_connect_object(button, "clicked", G_CALLBACK(on_tuning_app_window_cancel_tuning_button_clicked), tuning_object, 0);
gtk_box_append (GTK_BOX(gtk_save_cancel_tuning_button_box),button);

gtk_box_append (GTK_BOX(gtk_main_box),gtk_save_cancel_tuning_button_box);

gchar *str_1 = g_strdup_printf("%u", i);
gchar *str_2 = " ";
gchar *result_str = g_strconcat(tuning_object_name,str_2, str_1, NULL);
gtk_stack_add_titled (GTK_STACK(TUNING_APP_WINDOW(tuning_app_window)->tuning_app_window_stack),
 gtk_main_box,
 str_1,
 result_str
);

/* the stack has its own copies of the texts; str_2 is fixed text and must not be freed */
g_free(str_1);
g_free(result_str);
g_free(tuning_object_name);
}


void
tuning_app_window_activate (TuningAppWindow *tuning_app_window)
{

 g_debug("tuning_app_window_activate"); 

GPtrArray *tuning_object_array = NULL;
TuningApp *tuning_app = NULL;
g_object_get (G_OBJECT (tuning_app_window),"application", &tuning_app,NULL);

g_debug("before g_object_get in tuning_app_win");
g_object_get (
G_OBJECT (tuning_app),
"tuning-object-array", &tuning_object_array,
NULL
);

g_debug("after g_object_get in tuning_app_win");
//g_print("tuning_object_array->len:%d\n",tuning_object_array->len);


guint tuning_object_number;
g_object_get (
G_OBJECT (tuning_app),
"tuning-object-number", &tuning_object_number,
NULL
);

g_debug("tuning_object_number in tuning_app_win:%d",tuning_object_number);
TuningObject *tuning_object;




for (guint i=0; i<tuning_object_number; i++)

{
tuning_object=g_ptr_array_index(tuning_object_array,i);
tuning_app_window_add_window_stack(tuning_app_window,tuning_object,i+1);

}

/* g_object_get() gave us our own references: release them */
if (tuning_object_array != NULL)
  g_ptr_array_unref (tuning_object_array);
g_object_unref (tuning_app);

gtk_stack_switcher_set_stack(
  GTK_STACK_SWITCHER(TUNING_APP_WINDOW(tuning_app_window)->tuning_app_window_stack_switcher),
  GTK_STACK(TUNING_APP_WINDOW(tuning_app_window)->tuning_app_window_stack)
  );


g_signal_connect (
  GTK_BUTTON(tuning_app_window->tuning_app_window_create_new_tuning_button), "clicked", G_CALLBACK (tuning_app_window_create_new_tuning_button_button_clicked),
  NULL);


/*gtk_stack_sidebar_set_stack(
  GTK_STACK_SIDEBAR(TUNING_APP_WINDOW(tuning_app_window)->tuning_app_window_stack_sidebar),
  GTK_STACK(TUNING_APP_WINDOW(tuning_app_window)->tuning_app_window_stack)
  );*/


g_debug("End of machine_learning_app_edit_target_data_window_activate");
}





static void
tuning_app_window_class_init (TuningAppWindowClass *class)
{
 g_debug("tuning_app_window_class_init_1");
  G_OBJECT_CLASS (class)->dispose = tuning_app_window_dispose;



 gtk_widget_class_set_template_from_resource (GTK_WIDGET_CLASS (class),
                                               "/home/evrencan/tuning_app/tuning_app_window.ui");
                                               

gtk_widget_class_bind_template_child (GTK_WIDGET_CLASS (class), TuningAppWindow, tuning_app_window_create_new_tuning_button);

gtk_widget_class_bind_template_child (GTK_WIDGET_CLASS (class), TuningAppWindow, tuning_app_file_menu);


gtk_widget_class_bind_template_child (GTK_WIDGET_CLASS (class), TuningAppWindow, tuning_app_window_stack);

gtk_widget_class_bind_template_child (GTK_WIDGET_CLASS (class), TuningAppWindow, tuning_app_window_stack_switcher);

//gtk_widget_class_bind_template_child (GTK_WIDGET_CLASS (class), TuningAppWindow, tuning_app_window_stack_sidebar);

                                
                                               


 // gtk_widget_class_bind_template_child_private (GTK_WIDGET_CLASS (class), MachineLearningAppEditTargetDataWindow, cancel_button);
}




TuningAppWindow *
tuning_app_window_new (TuningApp *app)
{
g_debug("tuning_app_window_new_1");
//g_print("gtk_window_get_title (win): %s\n",gtk_window_get_title (GTK_WINDOW(win))); 
return g_object_new (TUNING_APP_WINDOW_TYPE, "application", app, NULL);

}