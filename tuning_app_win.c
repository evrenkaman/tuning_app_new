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

static void
on_tuning_app_window_save_tuning_button_clicked (GtkWidget *widget,
             gpointer   data)
{
g_print("on_tuning_app_window_save_tuning_button_clicked\n");
GtkRoot *root = gtk_widget_get_root (GTK_WIDGET (widget));
GtkWindow *window0 = GTK_WINDOW (root);
g_debug("machine_learning_app_edit_target_labels_create_new_target_button_clicked_root_window_0 : %s",gtk_window_get_title (window0));

TuningAppCreateTuningWindow *win;
  win = tuning_app_create_tuning_window_new (TUNING_APP_WINDOW(window0));




}



void tuning_app_window_adjustment_value_changed_double_callback
(
GtkWidget *widget,
gpointer   data
)
{
gchar buffer[256];
gdouble adjustment_value=gtk_adjustment_get_value(GTK_ADJUSTMENT(widget));

g_ascii_formatd(buffer, sizeof(buffer), "%.4f", adjustment_value);
//g_ascii_dtostr (buffer,sizeof (buffer),fundamental_frequency);
g_debug("adjustment_value is : %s",buffer);
gtk_editable_set_text (GTK_EDITABLE(data),buffer);

}


void tuning_app_window_adjustment_value_changed_int_callback
(
GtkWidget *widget,
gpointer   data
)
{
gchar buffer[256];
gdouble adjustment_value=gtk_adjustment_get_value(GTK_ADJUSTMENT(widget));

g_ascii_formatd(buffer, sizeof(buffer), "%.0f", adjustment_value);
//g_ascii_dtostr (buffer,sizeof (buffer),fundamental_frequency);
g_debug("adjustment_value is : %s",buffer);
gtk_editable_set_text (GTK_EDITABLE(data),buffer);

}

/* Adds the fields for one limit to the grid, starting at "row":
 * title, "Enabled" check button, entry and slider (4 rows). */
static void
tuning_app_window_add_limit_fields (GtkGrid     *grid,
                                    gint         row,
                                    const gchar *title,
                                    gdouble      limit,
                                    gboolean     limit_is_set)
{
  gchar buffer[G_ASCII_DTOSTR_BUF_SIZE];
  gchar *markup = g_strdup_printf ("<big>%s</big>", title);
  GtkWidget *label = gtk_label_new (NULL);
  GtkWidget *check = gtk_check_button_new_with_label ("Enabled");
  GtkWidget *entry = gtk_entry_new ();
  GtkAdjustment *adjustment = gtk_adjustment_new (limit, 0.0, 1.0e2, 0.1, 5.0, 0.0);
  GtkWidget *scale = gtk_scale_new (GTK_ORIENTATION_HORIZONTAL, adjustment);

  gtk_label_set_markup (GTK_LABEL (label), markup);
  g_free (markup);

  gtk_check_button_set_active (GTK_CHECK_BUTTON (check), limit_is_set);
  gtk_editable_set_text (GTK_EDITABLE (entry), g_ascii_dtostr (buffer, sizeof (buffer), limit));
  g_signal_connect (adjustment, "value-changed",
                    G_CALLBACK (tuning_app_window_adjustment_value_changed_double_callback), entry);

  gtk_grid_attach (grid, label, 0, row,     1, 1);
  gtk_grid_attach (grid, check, 0, row + 1, 1, 1);
  gtk_grid_attach (grid, entry, 0, row + 2, 1, 1);
  gtk_grid_attach (grid, scale, 0, row + 3, 1, 1);
}

void tuning_app_window_add_window_stack(TuningAppWindow *tuning_app_window,TuningObject *tuning_object,guint i)
{
GtkWidget *grid=gtk_grid_new ();
GtkWidget *label;
GtkWidget *button;
GtkWidget *gtk_scale;
GtkWidget *gtk_entry;
GtkAdjustment *adjustment;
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
  500
);

gtk_scrolled_window_set_min_content_width (
  GTK_SCROLLED_WINDOW(scrolled_window),
  900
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
guint total_number_of_intervals;
gdouble total_cent;
gdouble interval_size_convention_lower_limit;
gdouble interval_size_convention_upper_limit;
gboolean interval_size_convention_lower_limit_is_set;
gboolean interval_size_convention_upper_limit_is_set;
gdouble **interval_array; 
guint **interval_ascended_order_index_array;
gdouble **interval_size_in_cents_array;
gdouble **transposed_interval_array;
gdouble **transposed_interval_size_in_cents_array;
GList *name_list_1;
GList *name_list_2;
gchar *tuning_object_name;


GString *g_string_1=NULL;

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
               "interval-array", &interval_array,
               "transposed-interval-array", &transposed_interval_array,
               "interval-ascended-order-index-array", &interval_ascended_order_index_array, 
               "interval-size-in-cents-array", &interval_size_in_cents_array,
               "transposed-interval-size-in-cents-array",&transposed_interval_size_in_cents_array,
               "name-list-1",&name_list_1,
               "name-list-2",&name_list_2, 
               NULL);




g_debug("*tuning_object_name->str: %s",tuning_object_name);

g_debug("generative_interval: %f",generative_interval);

g_debug("number_of_main_intervals: %d",number_of_main_intervals);

g_debug("number-of-extended-intervals: %d",number_of_extended_intervals);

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


GListStore *result;
result = g_list_store_new (GTK_TYPE_STRING_LIST);
GtkWidget *tuning_object_data_string_column_view=gtk_column_view_new (NULL);
//GtkWidget *gtk_stack_switcher;
GtkStringList  *tuning_object_data_string_object_list=NULL; 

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

gchar buffer[256];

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
g_list_store_append (result, tuning_object_data_string_object_list);
g_object_unref (tuning_object_data_string_object_list);   /* the table keeps its own reference */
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
g_list_store_append (result, tuning_object_data_string_object_list);
g_object_unref (tuning_object_data_string_object_list);   /* the table keeps its own reference */


}

g_debug("tuning_object_data_string_object_list starts");

g_debug("g_list_store_append (result, tuning_object_data_string_object_list) finished");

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

//GtkWidget *tuning_parameter_box=gtk_box_new (GTK_ORIENTATION_VERTICAL,5);


  // creates the spinbutton, with no decimal places
g_debug("fundamental_frequency is %f",fundamental_frequency);
g_debug("generative_interval is %f",generative_interval);    
//GValue val_2 = G_VALUE_INIT;
//g_value_init (&val_2, G_TYPE_DOUBLE);
//g_object_get_property (G_OBJECT (tuning_object),"fundamental-frequency", &val_2);
//gdouble fundamental_frequency=g_value_get_double (&val_2);
adjustment = gtk_adjustment_new (fundamental_frequency, 0.0, 1.0e4, 1.0, 5.0, 0.0);
//spin_button = gtk_spin_button_new (adjustment, 1.0, 4);
buffer[0]=0;
g_ascii_formatd(buffer, sizeof(buffer), "%.4f", fundamental_frequency);
//g_ascii_dtostr (buffer,sizeof (buffer),fundamental_frequency);
g_debug("fundamental frequency is : %s",buffer);
gtk_entry=gtk_entry_new ();
gtk_editable_set_text (GTK_EDITABLE(gtk_entry),buffer);

gtk_scale=gtk_scale_new (GTK_ORIENTATION_HORIZONTAL,adjustment);

g_signal_connect (adjustment, "value-changed", G_CALLBACK (tuning_app_window_adjustment_value_changed_double_callback),gtk_entry);

label=gtk_label_new  (NULL);
gtk_label_set_markup (GTK_LABEL (label), "<big>Fundamental Frequency: </big>");
gtk_grid_attach (GTK_GRID (grid), label, 0, 0, 1, 1);
gtk_grid_attach (GTK_GRID (grid), gtk_entry, 0, 1, 1, 1);
gtk_grid_attach (GTK_GRID (grid), gtk_scale, 0, 2, 1, 1);
//g_value_unset (&val_2);


//g_value_init (&val_2, G_TYPE_DOUBLE);
//g_object_get_property (G_OBJECT (tuning_object),"generative-interval", &val_2);
//gdouble generative_interval=g_value_get_double (&val_2);
adjustment = gtk_adjustment_new (generative_interval, 0.0001, 1.0e2, 0.1, 5.0, 0.0);
//spin_button = gtk_spin_button_new (adjustment, 1.0, 4);
buffer[0]=0;
g_ascii_formatd(buffer, sizeof(buffer), "%.4f", generative_interval);

gtk_entry=gtk_entry_new ();
gtk_editable_set_text (GTK_EDITABLE(gtk_entry),buffer);

gtk_scale=gtk_scale_new (GTK_ORIENTATION_HORIZONTAL,adjustment);

g_signal_connect (adjustment, "value-changed", G_CALLBACK (tuning_app_window_adjustment_value_changed_double_callback),gtk_entry);


label=gtk_label_new  (NULL);

buffer[0]=0;
g_ascii_dtostr (buffer,sizeof (buffer),generative_interval);
g_debug("generative_interval is : %s",buffer);


gtk_label_set_markup (GTK_LABEL (label), "<big>Generative Interval: </big>");
gtk_grid_attach (GTK_GRID (grid), label, 0, 3, 1, 1);
//gtk_grid_attach (GTK_GRID (grid), spin_button, 0, 4, 1, 1);
gtk_grid_attach (GTK_GRID (grid), gtk_entry, 0, 4, 1, 1);
gtk_grid_attach (GTK_GRID (grid), gtk_scale, 0, 5, 1, 1);
//g_value_unset (&val_2);



//g_value_init (&val_2, G_TYPE_DOUBLE);
//g_object_get_property (G_OBJECT (tuning_object),"number_of_main_intervals", &val_2);
//gdouble number_of_main_intervals=g_value_get_double (&val_2);
adjustment = gtk_adjustment_new (number_of_main_intervals, 1, 1.0e3, 1.0, 5.0, 0.0);
//spin_button = gtk_spin_button_new (adjustment, 10.0, 0);

buffer[0]=0;
g_ascii_dtostr (buffer,sizeof (buffer),number_of_main_intervals);
g_debug("number_of_main_intervals is : %s",buffer);

gtk_entry=gtk_entry_new ();
gtk_editable_set_text (GTK_EDITABLE(gtk_entry),buffer);

gtk_scale=gtk_scale_new (GTK_ORIENTATION_HORIZONTAL,adjustment);

g_signal_connect (adjustment, "value-changed", G_CALLBACK (tuning_app_window_adjustment_value_changed_int_callback),gtk_entry);

label=gtk_label_new  (NULL);
gtk_label_set_markup (GTK_LABEL (label), "<big>Number of Main Intervals: </big>");
gtk_grid_attach (GTK_GRID (grid), label, 0, 6, 1, 1);
gtk_grid_attach (GTK_GRID (grid), gtk_entry, 0, 7, 1, 1);
gtk_grid_attach (GTK_GRID (grid), gtk_scale, 0, 8, 1, 1);
//gtk_grid_attach (GTK_GRID (grid), spin_button, 0, 7, 1, 1);
//g_value_unset (&val_2);




//g_value_init (&val_2, G_TYPE_DOUBLE);
//g_object_get_property (G_OBJECT (tuning_object),"number_of_extended_intervals", &val_2);
//gdouble number_of_extended_intervals=g_value_get_double (&val_2);
adjustment = gtk_adjustment_new (number_of_extended_intervals, 0.0, 1.0e9, 1.0, 5.0, 0.0);
//spin_button = gtk_spin_button_new (adjustment, 1.0, 0);

buffer[0]=0;
g_ascii_dtostr (buffer,sizeof (buffer),number_of_extended_intervals);
g_debug("number_of_extended_intervals is : %s",buffer);

gtk_entry=gtk_entry_new ();
gtk_editable_set_text (GTK_EDITABLE(gtk_entry),buffer);

gtk_scale=gtk_scale_new (GTK_ORIENTATION_HORIZONTAL,adjustment);

g_signal_connect (adjustment, "value-changed", G_CALLBACK (tuning_app_window_adjustment_value_changed_int_callback),gtk_entry);

label=gtk_label_new  (NULL);
gtk_label_set_markup (GTK_LABEL (label), "<big>Number of Extended Intervals: </big>");
gtk_grid_attach (GTK_GRID (grid), label, 0, 9, 1, 1);
gtk_grid_attach (GTK_GRID (grid), gtk_entry, 0, 10, 1, 1);
gtk_grid_attach (GTK_GRID (grid), gtk_scale, 0, 11, 1, 1);

//gtk_grid_attach (GTK_GRID (grid), spin_button, 0, 10, 1, 1);
//g_value_unset (&val_2);



//g_value_init (&val_2, G_TYPE_DOUBLE);
//g_object_get_property (G_OBJECT (tuning_object),"total_cent_in_octave", &val_2);
//gdouble total_cent_in_octave=g_value_get_double (&val_2);
adjustment = gtk_adjustment_new (total_cent, 0.0, 1.0e5, 10.0, 5.0, 0.0);
//spin_button = gtk_spin_button_new (adjustment, 1.0, 6);

buffer[0]=0;
g_ascii_dtostr (buffer,sizeof (buffer),total_cent);
g_debug("total_cent is : %s",buffer);

gtk_entry=gtk_entry_new ();
gtk_editable_set_text (GTK_EDITABLE(gtk_entry),buffer);

gtk_scale=gtk_scale_new (GTK_ORIENTATION_HORIZONTAL,adjustment);

g_signal_connect (adjustment, "value-changed", G_CALLBACK (tuning_app_window_adjustment_value_changed_double_callback),gtk_entry);


label=gtk_label_new  (NULL);
gtk_label_set_markup (GTK_LABEL (label), "<big>Total Cent: </big>");
gtk_grid_attach (GTK_GRID (grid), label, 0, 12, 1, 1);
gtk_grid_attach (GTK_GRID (grid), gtk_entry, 0, 13, 1, 1);
gtk_grid_attach (GTK_GRID (grid), gtk_scale, 0, 14, 1, 1);
//gtk_grid_attach (GTK_GRID (grid), spin_button, 0, 12, 1, 1);
//g_value_unset (&val_2);


tuning_app_window_add_limit_fields (GTK_GRID (grid), 15, "Interval Size Convention Lower Limit: ",
                                    interval_size_convention_lower_limit,
                                    interval_size_convention_lower_limit_is_set);
tuning_app_window_add_limit_fields (GTK_GRID (grid), 19, "Interval Size Convention Upper Limit: ",
                                    interval_size_convention_upper_limit,
                                    interval_size_convention_upper_limit_is_set);


gtk_box_append (GTK_BOX(gtk_box),grid);

gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW (scrolled_window), tuning_object_data_string_column_view);

gtk_box_append (GTK_BOX(gtk_box),scrolled_window);


gtk_box_append (GTK_BOX(gtk_main_box),gtk_box);

button = gtk_button_new_with_label("Save Tuning");

gtk_widget_set_hexpand(button, TRUE); 

gtk_widget_set_halign(button, GTK_ALIGN_FILL);
g_signal_connect(button, "clicked", G_CALLBACK(on_tuning_app_window_save_tuning_button_clicked), NULL);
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