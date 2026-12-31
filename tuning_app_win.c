#include <math.h>
#include <gtk/gtk.h>
#include "tuning_object.h"
#include "tuning_grid_object.h"
#include "tuning_app.h"
#include "tuning_app_win.h"
#include "tuning_app_create_tuning_window.h"
#include "tuning_circle.h"
#include "tuning_bars.h"
#include "tuning_monochord.h"
#include "tuning_sound.h"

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

/* One slider with its first value, for "Reset Tuning" */
typedef struct
{
  GtkAdjustment *adjustment;
  gdouble        first_value;                    /* its value when the tab was opened */
} Slider;

/* Everything that belongs to one tab, so that the callbacks can find it. */
typedef struct
{
  TuningObject  *tuning_object;                  /* own reference */
  GListStore    *result;                         /* rows of the table, own reference */
  GtkWidget     *message;                        /* label for errors and "Saved" */
  GtkWidget     *circle;                         /* page "Circles / Bars": the two circles of notes */
  GtkWidget     *bars;                           /* or the bars, only one of them is visible */
  guint          diagram;                        /* which one, e.g. DIAGRAM_CIRCLES */
  GtkWidget     *circle_message;                 /* label for the values of the clicked note */
  GtkWidget     *circle_bar_length_box;          /* settings that only bars have */
  GtkWidget     *circle_titles[2];               /* titles of the settings: downward, upward */
  GtkWidget     *circle_hide_checks[2];          /* check boxes "Hide ...": downward, upward */
  GtkWidget     *monochord;                      /* page "Monochord": the two strings */
  GtkWidget     *monochord_message;              /* label for the values of the clicked note */

  /* sound */
  GArray        *selected;                       /* guint, the selected tones, see get_tone_id() */
  GPtrArray     *cells;                          /* GtkLabel *, all cells of the table that exist now */
  GtkWidget     *play_button;                    /* toggle button */
  GtkWidget     *overtones_list;
  GtkWidget     *volume;
  GtkWidget     *sound_label;                    /* shows the selected tones and the beats */
  GtkWidget     *cursor_check;                   /* check box "Listen to the cursor" of the monochord */
  gint           cursor_string;                  /* the cursor that is heard: 1 upward, -1 downward, 0 none */
  gboolean       bars_before;                    /* TRUE: this diagram shows the notes before transposition */
  gboolean       monochord_before;

  GtkAdjustment *fundamental_frequency;
  GPtrArray     *generators;                     /* GtkAdjustment *, the value of each generator */
  GPtrArray     *step_lowers;                    /* the steps of each generator; an element is NULL */
  GPtrArray     *step_uppers;                    /* if the generator does not have this step */
  GtkAdjustment *number_of_main_intervals;
  GtkAdjustment *number_of_extended_intervals;
  GtkAdjustment *total_cent;
  GtkAdjustment *lower_limit;
  GtkAdjustment *upper_limit;
  GtkWidget     *lower_limit_enabled;            /* check button */
  GtkWidget     *upper_limit_enabled;            /* check button */

  /* the first configuration, for "Reset Tuning" */
  GArray        *sliders;                        /* Slider, all sliders of the tab */
  gboolean       first_lower_limit_enabled;
  gboolean       first_upper_limit_enabled;
  gboolean       resetting;                      /* TRUE while all values are being reset */
  gboolean       has_error;                      /* TRUE if the current values cannot be calculated */
} TuningTab;

/* There is only one sound card for all tabs. It is opened when something is played for the first time. */
static TuningSound *sound = NULL;
static TuningTab *sound_owner = NULL;      /* the tab that is heard now, or NULL */

/* see "sound" below */
static void tuning_app_window_mark_cell (TuningTab *tab, GtkWidget *label);
static void tuning_app_window_cell_released (GtkGestureClick *gesture, gint n_press, gdouble x, gdouble y, TuningTab *tab);

static void
tuning_tab_free (gpointer data)
{
  TuningTab *tab = data;

  g_array_unref (tab->selected);
  g_ptr_array_unref (tab->cells);
  g_object_unref (tab->tuning_object);
  g_object_unref (tab->result);
  g_ptr_array_unref (tab->generators);
  g_ptr_array_unref (tab->step_lowers);
  g_ptr_array_unref (tab->step_uppers);
  g_array_unref (tab->sliders);
  g_free (tab);
}


static void
tuning_app_window_dispose (GObject *object)
{

 // gtk_widget_dispose_template (GTK_WIDGET (object), MACHINE_LEARNING_APP_EDIT_TARGET_DATA_WINDOW);
  
  G_OBJECT_CLASS (tuning_app_window_parent_class)->dispose (object);

  g_clear_pointer (&sound, tuning_sound_free);      /* closes the sound card */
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


/* Connects one list item of the table with its label */
typedef struct
{
  GPtrArray *cells;      /* own reference to the list of all cells of the tab */
  GtkWidget *label;
} Cell;

/* The table deletes a list item, for example because it gets new rows: its label must not be used any
 * more. GTK calls this function in every version, also if the signal "teardown" does not come. */
static void
cell_free (gpointer data)
{
  Cell *cell = data;

  g_object_set_data (G_OBJECT (cell->label), "list-item", NULL);
  g_ptr_array_remove (cell->cells, cell->label);      /* also releases the label */
  g_ptr_array_unref (cell->cells);
  g_free (cell);
}


/* The table needs a new cell. The table uses a cell for different rows, so the label must know its
 * list item, which knows the present row. */
static void
tuning_app_window_setup_listitem_cb (GtkListItemFactory *factory, GtkListItem *list_item, gpointer data)
{
  TuningTab *tab = data;
  GtkWidget *label = gtk_label_new ("");
  GtkGesture *click = gtk_gesture_click_new ();

  g_object_set_data (G_OBJECT (label), "list-item", list_item);
  g_object_set_data (G_OBJECT (label), "column", g_object_get_data (G_OBJECT (factory), "column"));
  gtk_widget_add_css_class (label, "tuning-cell");
  gtk_widget_set_hexpand (label, TRUE);      /* the whole cell can be clicked, not only the text */
  g_signal_connect (click, "released", G_CALLBACK (tuning_app_window_cell_released), tab);
  gtk_widget_add_controller (label, GTK_EVENT_CONTROLLER (click));      /* takes over the gesture */

  Cell *cell = g_new (Cell, 1);
  cell->cells = g_ptr_array_ref (tab->cells);
  cell->label = label;
  g_ptr_array_add (tab->cells, g_object_ref_sink (label));
  g_object_set_data_full (G_OBJECT (list_item), "cell", cell, cell_free);

  gtk_list_item_set_child (list_item, label);
}


/* The cell gets a row: shows its text. */
static void
tuning_app_window_bind_listitem_cb (GtkListItemFactory *factory, GtkListItem *list_item, gpointer data)
{
  TuningTab *tab = data;
  GtkWidget *label = gtk_list_item_get_child (list_item);
  const guint column = GPOINTER_TO_UINT (g_object_get_data (G_OBJECT (factory), "column"));

  gtk_label_set_label (GTK_LABEL (label), gtk_string_list_get_string (gtk_list_item_get_item (list_item), column));
  tuning_app_window_mark_cell (tab, label);
}


/* Adds one column to the table. "index" says which text of each row it shows. */
static void
tuning_app_window_add_column (GtkColumnView *column_view,
                              const gchar   *title,
                              guint          index,
                              TuningTab     *tab)
{
  GtkListItemFactory *factory = gtk_signal_list_item_factory_new ();

  g_object_set_data (G_OBJECT (factory), "column", GUINT_TO_POINTER (index));
  g_signal_connect (factory, "setup", G_CALLBACK (tuning_app_window_setup_listitem_cb), tab);
  g_signal_connect (factory, "bind", G_CALLBACK (tuning_app_window_bind_listitem_cb), tab);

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


/* The titles of the table for a tuning with a list of generators. The order is the order of the
 * texts in tuning_app_window_fill_grid_table(). "%s" is replaced by the symbols from
 * the config file, see grid_column_title(). */
static const gchar *grid_column_titles[] = {
  "In terms of %s before transposition",
  "In terms of %s after transposition",
  "Ratio before transposition",
  "Ratio (decimals)",
  "Size in cents",
  "Ascending in terms of %s",
  "Ascending ratio (decimals)",
  "Ascending size in cents",
};

/* Returns the title of one column, e.g. "Ascending in terms of v, w and a". Free it with g_free(). */
static gchar *
grid_column_title (TuningObject *tuning_object, guint column)
{
  /* the text before and after "%s"; without "%s", there is only one part */
  gchar **parts = g_strsplit (grid_column_titles[column], "%s", 2);

  const GPtrArray *generators = tuning_grid_object_get_generators (TUNING_GRID_OBJECT (tuning_object));
  GString *symbols = g_string_new (NULL);

  /* v, w ... and at the end a, as in the names of the intervals */
  for (guint n = 1; n < generators->len; n++)
    g_string_append_printf (symbols, "%s%s", n > 1 ? ", " : "",
                            ((const TuningGenerator *) g_ptr_array_index (generators, n))->symbol);
  g_string_append_printf (symbols, " and %s",
                          ((const TuningGenerator *) g_ptr_array_index (generators, 0))->symbol);

  gchar *title = g_strjoinv (symbols->str, parts);      /* puts the symbols between the parts */

  g_strfreev (parts);
  g_string_free (symbols, TRUE);
  return title;
}

/* Adds name, ratio and cents of one interval to a row of the table. Extended intervals get
 * the mark "(ext)". "with_chain": also adds the name and the ratio before transposition. */
static void
append_grid_interval (GtkStringList *row, const TuningGridInterval *interval, gboolean with_chain)
{
  gchar buffer[256];

  if (with_chain)
    gtk_string_list_append (row, interval->chain_name);

  gtk_string_list_take (row, g_strconcat (interval->name, interval->is_extended ? " (ext)" : "", NULL));

  if (with_chain)
    {
      /* a long chain gives very large or very small numbers: then e.g. 1.9175e+05 */
      gboolean is_normal = interval->chain_ratio < 100000.0 && interval->chain_ratio >= 0.001;
      gtk_string_list_append (row, g_ascii_formatd (buffer, sizeof (buffer),
                                                    is_normal ? TABLE_NUMBER_FORMAT : "%.4e",
                                                    interval->chain_ratio));
    }

  gtk_string_list_append (row, g_ascii_formatd (buffer, sizeof (buffer), TABLE_NUMBER_FORMAT, interval->ratio));
  gtk_string_list_append (row, g_ascii_formatd (buffer, sizeof (buffer), TABLE_NUMBER_FORMAT, interval->cents));
}

/* The same as tuning_app_window_fill_table() for a tuning with a list of generators:
 * first upward (0, 1v ...), then downward (1a, 1a - 1v ...), one row for every interval. */
static void
tuning_app_window_fill_grid_table (GListStore *result, TuningGridObject *grid_object)
{
  const GPtrArray *intervals = tuning_grid_object_get_intervals (grid_object);
  const GPtrArray *ascending = tuning_grid_object_get_ascending (grid_object);
  GPtrArray *rows = g_ptr_array_new_with_free_func (g_object_unref);

  /* both lists have the same groups, so row n is in the same group in both */
  for (guint n = 0; intervals != NULL && n < intervals->len; n++)
    {
      GtkStringList *row = gtk_string_list_new (NULL);

      append_grid_interval (row, g_ptr_array_index (intervals, n), TRUE);
      append_grid_interval (row, g_ptr_array_index (ascending, n), FALSE);

      g_ptr_array_add (rows, row);
    }

  /* replace all old rows by the new ones; the table takes its own references */
  g_list_store_splice (result, 0, g_list_model_get_n_items (G_LIST_MODEL (result)), rows->pdata, rows->len);
  g_ptr_array_unref (rows);
}


/* Shows the current results of "tuning_object" in the table: first all old rows are
 * removed, then two rows for every interval are added (upward and downward).
 * It can be called again whenever the intervals were calculated again. */
static void
tuning_app_window_fill_table (GListStore *result, TuningObject *tuning_object)
{
if (TUNING_IS_GRID_OBJECT (tuning_object))      /* a list of generators */
{
  tuning_app_window_fill_grid_table (result, TUNING_GRID_OBJECT (tuning_object));
  return;
}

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


/* A tuning with a plain number as generator has no name before transposition: upward 2v, downward -2v. Free
 * it with g_free(). */
static gchar *
tuning_app_window_get_plain_chain_name (gboolean is_upward, guint step)
{
  return step == 0 ? g_strdup ("0") : g_strdup_printf ("%s%uv", is_upward ? "" : "-", step);
}


/* The choices of the list "Show as", in the same order */
enum { DIAGRAM_CIRCLES, DIAGRAM_VERTICAL_BARS, DIAGRAM_HORIZONTAL_BARS };

/* Creates the notes for the diagrams from the current results of the tuning. The upward notes start
 * with 0, the downward notes start with total cent (1a). On a circle, 0 and 1a are the same point,
 * so both are at the top. */
static GPtrArray *
tuning_app_window_create_notes (TuningTab *tab)
{
  const gdouble frequency = tuning_object_get_fundamental_frequency (tab->tuning_object);
  GPtrArray *notes = g_ptr_array_new_with_free_func (tuning_note_free);

  if (TUNING_IS_GRID_OBJECT (tab->tuning_object))
    {
      const GPtrArray *intervals = tuning_grid_object_get_intervals (TUNING_GRID_OBJECT (tab->tuning_object));

      TuningNote *first[2] = { NULL, NULL };      /* the notes at the top: upward, downward */
      guint n_steps[2] = { 0, 0 };                /* the number of notes: upward, downward */

      /* cents = cents_factor * log (ratio), so that one step of a is total cent */
      const GPtrArray *generators = tuning_grid_object_get_generators (TUNING_GRID_OBJECT (tab->tuning_object));
      const gdouble cents_factor = tuning_object_get_total_cent (tab->tuning_object)
                                 / log (((const TuningGenerator *) g_ptr_array_index (generators, 0))->value);

      for (guint n = 0; intervals != NULL && n < intervals->len; n++)
        {
          const TuningGridInterval *interval = g_ptr_array_index (intervals, n);
          const gboolean is_upward = interval->group == TUNING_GRID_UPWARD;
          gchar *name = g_strconcat (interval->name, interval->is_extended ? " (ext)" : "", NULL);
          TuningNote *note = tuning_note_new (is_upward, interval->chain_name, name,
                                                           interval->chain_ratio,
                                                           cents_factor * log (interval->chain_ratio),
                                                           interval->ratio, interval->cents,
                                                           interval->ratio * frequency);
          TuningNote **top = &first[is_upward ? 0 : 1];

          g_free (name);
          note->step = n_steps[is_upward ? 0 : 1]++;

          if (interval->is_only_a && *top != NULL)      /* e.g. 2a: the same point as 1a */
            {
              tuning_note_add_same_point (*top, note);
              continue;
            }
          if (interval->is_only_a)
            {
              *top = note;
              note->is_first = TRUE;      /* stays at the top in every order */
            }
          g_ptr_array_add (notes, note);
        }
    }
  else
    {
      gdouble **intervals, **cents, **transposed_intervals, **transposed_cents;
      GList *names;
      const guint total = tuning_object_get_number_of_main_intervals (tab->tuning_object)
                        + tuning_object_get_number_of_extended_intervals (tab->tuning_object);

      g_object_get (tab->tuning_object,
                    "interval-array", &intervals,
                    "interval-size-in-cents-array", &cents,
                    "transposed-interval-array", &transposed_intervals,
                    "transposed-interval-size-in-cents-array", &transposed_cents,
                    "name-list-2", &names, NULL);

      /* the names are in the order: upward 0, downward 0, upward 1, downward 1 ... */
      for (guint n = 0; names != NULL && n < 2 * total; n++, names = names->next)
        {
          const guint side = n % 2, i = n / 2;

          /* this calculation stores the size without a sign: a ratio below 1 is negative */
          const gdouble chain_cents = intervals[side][i] < 1.0 ? -fabs (cents[side][i]) : fabs (cents[side][i]);
          gchar *chain_name = tuning_app_window_get_plain_chain_name (side == 0, i);
          TuningNote *note = tuning_note_new (side == 0, chain_name,
                                                           ((const GString *) names->data)->str,
                                                           intervals[side][i], chain_cents,
                                                           transposed_intervals[side][i],
                                                           transposed_cents[side][i],
                                                           transposed_intervals[side][i] * frequency);
          g_free (chain_name);
          note->step = i;
          note->is_first = i == 0;      /* the unison stays at the top, also in ascending order */
          g_ptr_array_add (notes, note);
        }
    }

  return notes;
}


/* Writes the first text below the settings of a diagram: how many notes have no place. */
static void
tuning_app_window_set_diagram_message (GtkWidget *label, guint n_hidden)
{
  gchar *text = n_hidden > 0 ? g_strdup_printf ("%u more notes have no place in the diagram.", n_hidden)
                             : g_strdup ("Click a note to see all its values.");
  gtk_label_set_text (GTK_LABEL (label), text);
  g_free (text);
}

/* Shows the notes on the page "Circles / Bars", in the diagram that is visible now. */
static void
tuning_app_window_fill_circle_page (TuningTab *tab)
{
  GPtrArray *notes = tuning_app_window_create_notes (tab);      /* the diagram owns them */

  tuning_app_window_set_diagram_message (tab->circle_message,
                                         tab->diagram == DIAGRAM_CIRCLES
                                         ? tuning_circle_set_notes (TUNING_CIRCLE (tab->circle), notes)
                                         : tuning_bars_set_notes (TUNING_BARS (tab->bars), notes));
}

/* Shows the notes on the page "Monochord". */
static void
tuning_app_window_fill_monochord_page (TuningTab *tab)
{
  GPtrArray *notes = tuning_app_window_create_notes (tab);      /* the monochord owns them */

  tuning_app_window_set_diagram_message (tab->monochord_message,
                                         tuning_monochord_set_notes (TUNING_MONOCHORD (tab->monochord), notes));
}

/* Shows the current results of the tuning in all diagrams. */
static void
tuning_app_window_fill_diagrams (TuningTab *tab)
{
  tuning_app_window_fill_circle_page (tab);
  tuning_app_window_fill_monochord_page (tab);
}


/* ---------- sound ---------- */

/* A selected tone is one note of the tuning, before or after transposition. It is saved as a number
 * that is made of three parts: the step in its group (0, 1, 2 ...), upward or downward, and before or
 * after transposition. So it stays selected when the values of the tuning are changed. */
#define NO_TONE          G_MAXUINT
#define CURSOR_TONE      (G_MAXUINT - 1)      /* the cursor of the monochord */

static guint
get_tone_id (gboolean is_upward, guint step, gboolean before)
{
  return step * 4 + (is_upward ? 2 : 0) + (before ? 1 : 0);
}

/* Finds the frequency (in Hz) and the name of a tone. Returns FALSE if the tuning does not have it now, for
 * example because the number of intervals is smaller. Free the name with g_free(). */
static gboolean
tuning_app_window_get_tone (TuningTab *tab, guint id, gdouble *frequency, gchar **name)
{
  const guint step = id / 4;
  const gboolean is_upward = (id & 2) != 0, before = (id & 1) != 0;
  const gdouble fundamental = tuning_object_get_fundamental_frequency (tab->tuning_object);

  if (TUNING_IS_GRID_OBJECT (tab->tuning_object))
    {
      const GPtrArray *intervals = tuning_grid_object_get_intervals (TUNING_GRID_OBJECT (tab->tuning_object));
      guint count = 0;

      for (guint n = 0; intervals != NULL && n < intervals->len; n++)
        {
          const TuningGridInterval *interval = g_ptr_array_index (intervals, n);

          if ((interval->group == TUNING_GRID_UPWARD) == is_upward && count++ == step)
            {
              *frequency = fundamental * (before ? interval->chain_ratio : interval->ratio);
              *name = g_strdup (before ? interval->chain_name : interval->name);
              return TRUE;
            }
        }
      return FALSE;
    }

  /* the tuning has only one plain number as generator */
  gdouble **intervals, **transposed_intervals;
  GList *names;
  const guint side = is_upward ? 0 : 1;

  g_object_get (tab->tuning_object, "interval-array", &intervals,
                "transposed-interval-array", &transposed_intervals, "name-list-2", &names, NULL);
  if (names == NULL || step >= tuning_object_get_number_of_main_intervals (tab->tuning_object)
                               + tuning_object_get_number_of_extended_intervals (tab->tuning_object))
    return FALSE;

  *frequency = fundamental * (before ? intervals : transposed_intervals)[side][step];
  *name = before ? tuning_app_window_get_plain_chain_name (is_upward, step)
                 : g_strdup (((const GString *) g_list_nth_data (names, 2 * step + side))->str);
  return TRUE;
}

/* The tone that a cell of the table shows. */
static guint
tuning_app_window_get_cell_tone (TuningTab *tab, guint row, guint column)
{
  if (TUNING_IS_GRID_OBJECT (tab->tuning_object))
    {
      TuningGridObject *grid_object = TUNING_GRID_OBJECT (tab->tuning_object);
      const GPtrArray *intervals = tuning_grid_object_get_intervals (grid_object);
      const gboolean is_ascending = column >= 5;                    /* see grid_column_titles */
      const gboolean before = column == 0 || column == 2;
      guint n_upward = 0;

      if (intervals == NULL || row >= intervals->len)
        return NO_TONE;
      if (is_ascending)      /* this cell shows another note: find its row in the list by steps */
        row = ((const TuningGridInterval *) g_ptr_array_index (tuning_grid_object_get_ascending (grid_object), row))->position;

      for (guint n = 0; n < intervals->len; n++)
        if (((const TuningGridInterval *) g_ptr_array_index (intervals, n))->group == TUNING_GRID_UPWARD)
          n_upward++;
      return row < n_upward ? get_tone_id (TRUE, row, before) : get_tone_id (FALSE, row - n_upward, before);
    }

  /* one plain number as generator: first upward from the last to the first note, then downward */
  guint **ascending;
  const guint total = tuning_object_get_number_of_main_intervals (tab->tuning_object)
                    + tuning_object_get_number_of_extended_intervals (tab->tuning_object);
  const gboolean before = column == 0 || column == 2 || column == 3;      /* see column_titles */

  if (row >= 2 * total)
    return NO_TONE;
  g_object_get (tab->tuning_object, "interval-ascended-order-index-array", &ascending, NULL);
  if (row < total)
    return get_tone_id (TRUE, column >= 6 ? ascending[0][row] : total - 1 - row, before);
  return get_tone_id (FALSE, column >= 6 ? ascending[1][row - total] : row - total, before);
}

static gboolean
tuning_app_window_is_selected (TuningTab *tab, guint id)
{
  for (guint n = 0; n < tab->selected->len; n++)
    if (g_array_index (tab->selected, guint, n) == id)
      return TRUE;
  return FALSE;
}

static void
tuning_app_window_set_css_class (GtkWidget *widget, const gchar *css_class, gboolean is_set)
{
  if (is_set)
    gtk_widget_add_css_class (widget, css_class);
  else
    gtk_widget_remove_css_class (widget, css_class);
}

/* Marks the selected cell, if "label" belongs to one. */
static void
tuning_app_window_mark_cell (TuningTab *tab, GtkWidget *label)
{
  GtkListItem *list_item = g_object_get_data (G_OBJECT (label), "list-item");
  const guint column = GPOINTER_TO_UINT (g_object_get_data (G_OBJECT (label), "column"));
  const guint row = list_item != NULL ? gtk_list_item_get_position (list_item) : GTK_INVALID_LIST_POSITION;
  const guint id = row == GTK_INVALID_LIST_POSITION ? NO_TONE : tuning_app_window_get_cell_tone (tab, row, column);

  tuning_app_window_set_css_class (label, "tuning-cell-selected", id != NO_TONE && tuning_app_window_is_selected (tab, id));
}

/* Marks the selected notes of one diagram. "before": the diagram shows the notes before transposition. */
static void
tuning_app_window_mark_notes (TuningTab *tab, GtkWidget *diagram, gboolean before)
{
  for (GtkWidget *child = gtk_widget_get_first_child (diagram); child != NULL; child = gtk_widget_get_next_sibling (child))
    {
      const TuningNote *note = tuning_note_button_get_note (child);

      if (note != NULL)      /* the monochord also has labels */
        tuning_app_window_set_css_class (child, "tuning-note-selected",
          tuning_app_window_is_selected (tab, get_tone_id (note->is_upward, note->step, before)));
    }
}

/* Marks the selected tones in the table and in all diagrams. It must be called after everything that
 * creates new buttons in a diagram. */
static void
tuning_app_window_mark_selected (TuningTab *tab)
{
  for (guint n = 0; n < tab->cells->len; n++)
    tuning_app_window_mark_cell (tab, g_ptr_array_index (tab->cells, n));

  tuning_app_window_mark_notes (tab, tab->circle, FALSE);
  tuning_app_window_mark_notes (tab, tab->bars, tab->bars_before);
  tuning_app_window_mark_notes (tab, tab->monochord, tab->monochord_before);
}

/* Two tones that nearly fit together become louder and softer: these are the beats. With overtones, not
 * only the tones themselves can beat, e.g. for a fifth 3 * the lower and 2 * the higher tone. Adds
 * the number of beats per second to the text. */
static void
tuning_app_window_append_beats (GString *text, gdouble first, gdouble second, gboolean overtones)
{
  const guint n_partials = overtones ? TUNING_SOUND_N_PARTIALS : 1;

  /* the simplest ratio first, because its beats are the loudest */
  for (guint sum = 2; sum <= 2 * n_partials; sum++)
    for (guint p = 1; p < sum; p++)
      {
        const guint q = sum - p;
        const gdouble beats = fabs (p * first - q * second);

        if (p > n_partials || q > n_partials || beats >= 20.0)      /* faster beats are heard as a rough sound */
          continue;

        if (beats < 0.005)
          g_string_append (text, "   no beats");
        else
          g_string_append_printf (text, "   beats: %.2f per second", beats);
        if (sum > 2)
          g_string_append_printf (text, " (%u × %.2f and %u × %.2f)", p, first, q, second);
        return;
      }
}

/* Plays the selected tones if "Play" is pressed, and writes them below the table. It is called
 * whenever the selection, the tuning or a setting of the sound was changed. */
static void
tuning_app_window_update_sound (TuningTab *tab)
{
  const gboolean overtones = gtk_drop_down_get_selected (GTK_DROP_DOWN (tab->overtones_list)) == 0;
  const gboolean is_playing = gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (tab->play_button));
  TuningTone tones[TUNING_SOUND_MAX_TONES + 1];
  GString *text = g_string_new (NULL);
  guint n_tones = 0;

  for (guint n = 0; n < tab->selected->len; n++)
    {
      const guint id = g_array_index (tab->selected, guint, n);
      gdouble frequency;
      gchar *name;

      if (!tuning_app_window_get_tone (tab, id, &frequency, &name))
        continue;
      g_string_append_printf (text, "%s%s: %.2f Hz", n_tones > 0 ? "  +  " : "", name, frequency);
      tones[n_tones++] = (TuningTone) { id, frequency };
      g_free (name);
    }

  /* the cursor can only be heard while its page is visible */
  if (tab->cursor_string != 0 && gtk_widget_get_mapped (tab->monochord)
      && gtk_check_button_get_active (GTK_CHECK_BUTTON (tab->cursor_check)))
    {
      const gdouble frequency = tuning_monochord_get_cursor_frequency (TUNING_MONOCHORD (tab->monochord), tab->cursor_string > 0);

      g_string_append_printf (text, "%scursor: %.2f Hz", n_tones > 0 ? "  +  " : "", frequency);
      tones[n_tones++] = (TuningTone) { CURSOR_TONE, frequency };
    }

  if (n_tones == 0)
    g_string_append (text, "Click cells or notes to select them. \"Play\" plays all selected ones together.");
  else if (n_tones == 2)
    tuning_app_window_append_beats (text, tones[0].frequency, tones[1].frequency, overtones);

  gtk_label_set_text (GTK_LABEL (tab->sound_label), text->str);
  gtk_button_set_label (GTK_BUTTON (tab->play_button), is_playing ? "■ Stop" : "▶ Play");
  g_string_free (text, TRUE);

  /* only the visible tab is heard */
  if (is_playing && gtk_widget_get_mapped (tab->play_button))
    {
      GError *error = NULL;

      if (sound == NULL && (sound = tuning_sound_new (&error)) == NULL)
        {
          tuning_app_window_show_message (tab, error->message, TRUE);
          g_clear_error (&error);
          gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (tab->play_button), FALSE);      /* calls this function again */
          return;
        }
      tuning_sound_set_volume (sound, gtk_range_get_value (GTK_RANGE (tab->volume)) / 100.0);
      tuning_sound_set_overtones (sound, overtones);
      tuning_sound_set_tones (sound, tones, n_tones);
      sound_owner = tab;
    }
  else if (sound_owner == tab)
    {
      tuning_sound_set_tones (sound, NULL, 0);
      sound_owner = NULL;
    }
}

/* Selects a tone, or removes it from the selection if it was already selected. */
static void
tuning_app_window_toggle_tone (TuningTab *tab, guint id)
{
  guint n = 0;

  while (n < tab->selected->len && g_array_index (tab->selected, guint, n) != id)
    n++;

  if (n < tab->selected->len)
    g_array_remove_index (tab->selected, n);
  else if (tab->selected->len < TUNING_SOUND_MAX_TONES - 1)      /* one place is for the cursor */
    g_array_append_val (tab->selected, id);

  tuning_app_window_mark_selected (tab);
  tuning_app_window_update_sound (tab);
}

/* "Clear": nothing is selected any more. */
static void
tuning_app_window_clear_clicked (TuningTab *tab)
{
  g_array_set_size (tab->selected, 0);
  tab->cursor_string = 0;
  tuning_app_window_mark_selected (tab);
  tuning_app_window_update_sound (tab);
}

/* A cell of the table was clicked. */
static void
tuning_app_window_cell_released (GtkGestureClick *gesture, gint n_press G_GNUC_UNUSED, gdouble x G_GNUC_UNUSED,
                                 gdouble y G_GNUC_UNUSED, TuningTab *tab)
{
  GtkWidget *label = gtk_event_controller_get_widget (GTK_EVENT_CONTROLLER (gesture));
  GtkListItem *list_item = g_object_get_data (G_OBJECT (label), "list-item");

  if (list_item == NULL)      /* the table does not use this cell any more */
    return;

  const guint row = gtk_list_item_get_position (list_item);
  const guint id = tuning_app_window_get_cell_tone (tab, row, GPOINTER_TO_UINT (g_object_get_data (G_OBJECT (label), "column")));

  if (id != NO_TONE)
    tuning_app_window_toggle_tone (tab, id);
}

/* The cursor of the monochord was moved: now it can be heard. If it is exactly on a note, only the
 * note is heard, because two equal tones are only louder. */
static void
tuning_app_window_cursor_moved (TuningMonochord *monochord G_GNUC_UNUSED, gboolean upward, gboolean is_on_note, TuningTab *tab)
{
  tab->cursor_string = is_on_note ? 0 : upward ? 1 : -1;
  tuning_app_window_update_sound (tab);
}

/* Creates the line above the table: "Play" and "Clear", the buttons of the pages, sound and volume. */
static GtkWidget *
tuning_app_window_create_sound_line (TuningTab *tab, GtkWidget *pages_switcher)
{
  static const gchar *overtones_texts[] = { "With overtones", "Pure tone", NULL };
  GtkWidget *line = gtk_center_box_new ();
  GtkWidget *start = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 5);
  GtkWidget *end = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 5);
  GtkWidget *clear_button = gtk_button_new_with_label ("Clear");

  tab->play_button = gtk_toggle_button_new_with_label ("▶ Play");
  gtk_widget_set_tooltip_text (tab->play_button, "Plays all selected cells and notes together");
  gtk_widget_set_tooltip_text (clear_button, "Nothing is selected any more");
  g_signal_connect_swapped (tab->play_button, "toggled", G_CALLBACK (tuning_app_window_update_sound), tab);
  g_signal_connect_swapped (clear_button, "clicked", G_CALLBACK (tuning_app_window_clear_clicked), tab);
  gtk_box_append (GTK_BOX (start), tab->play_button);
  gtk_box_append (GTK_BOX (start), clear_button);

  tab->overtones_list = gtk_drop_down_new_from_strings (overtones_texts);
  tab->volume = gtk_scale_new_with_range (GTK_ORIENTATION_HORIZONTAL, 0.0, 100.0, 1.0);
  gtk_range_set_value (GTK_RANGE (tab->volume), 50.0);
  gtk_widget_set_size_request (tab->volume, 90, -1);
  gtk_widget_set_tooltip_text (tab->volume, "Volume");
  g_signal_connect_swapped (tab->overtones_list, "notify::selected", G_CALLBACK (tuning_app_window_update_sound), tab);
  g_signal_connect_swapped (tab->volume, "value-changed", G_CALLBACK (tuning_app_window_update_sound), tab);
  gtk_box_append (GTK_BOX (end), tab->overtones_list);
  gtk_box_append (GTK_BOX (end), gtk_label_new ("Volume:"));
  gtk_box_append (GTK_BOX (end), tab->volume);

  gtk_center_box_set_start_widget (GTK_CENTER_BOX (line), start);
  gtk_center_box_set_center_widget (GTK_CENTER_BOX (line), pages_switcher);
  gtk_center_box_set_end_widget (GTK_CENTER_BOX (line), end);
  return line;
}


/* A note was clicked: shows all values and selects its tone. */
static void
tuning_app_window_note_clicked (GtkWidget *diagram, const TuningNote *note, TuningTab *tab)
{
  const gboolean is_monochord = diagram == tab->monochord;
  const gboolean before = is_monochord ? tab->monochord_before : diagram == tab->bars && tab->bars_before;

  tuning_app_window_toggle_tone (tab, get_tone_id (note->is_upward, note->step, before));

  GString *text = g_string_new (NULL);

  /* all notes on this button, e.g. 1a and 2a */
  for (; note != NULL; note = note->same_point)
    {
      g_string_append_printf (text, "%s%s\n%s\n\nName before transposition: %s\nRatio before transposition: %.6g\nRatio: %.6f\n"
                              "Size in cents before transposition: %.4f\nSize in cents: %.4f\n"
                              "Frequency before transposition: %.7g Hz\nFrequency: %.4f Hz",
                              text->len > 0 ? "\n\n" : "",
                              note->name, note->is_upward ? "upward" : "downward",
                              note->chain_name, note->chain_ratio, note->ratio, note->chain_cents, note->cents,
                              note->chain_frequency, note->frequency);
      if (is_monochord)
        {
          g_string_append (text, "\nDistance from the start: ");
          g_string_append_printf (text, tuning_note_get_distance_format (note->distance), note->distance);
        }
    }

  gtk_label_set_text (GTK_LABEL (is_monochord ? tab->monochord_message : tab->circle_message), text->str);
  g_string_free (text, TRUE);
}


/* ---------- parts that both diagram pages have ---------- */

/* The values of all checked check boxes that are in the same box as "check". Every check box knows
 * its value (TuningNoteShow). */
static TuningNoteShow
tuning_app_window_get_show (GtkWidget *check)
{
  TuningNoteShow show = 0;

  for (GtkWidget *child = gtk_widget_get_first_child (gtk_widget_get_parent (check)); child != NULL;
       child = gtk_widget_get_next_sibling (child))
    if (GTK_IS_CHECK_BUTTON (child) && gtk_check_button_get_active (GTK_CHECK_BUTTON (child)))
      show |= GPOINTER_TO_UINT (g_object_get_data (G_OBJECT (child), "show"));

  return show;
}

/* Adds a title to the settings of a diagram. */
static GtkWidget *
tuning_app_window_add_title (GtkWidget *box, const gchar *title)
{
  GtkWidget *label = gtk_label_new (title);

  gtk_label_set_xalign (GTK_LABEL (label), 0.0);
  gtk_box_append (GTK_BOX (box), label);
  return label;
}

/* Adds a list of texts. "callback" is called when another text was chosen. */
static GtkWidget *
tuning_app_window_add_list (GtkWidget *box, const gchar **texts, GCallback callback, TuningTab *tab)
{
  GtkWidget *drop_down = gtk_drop_down_new_from_strings (texts);

  g_signal_connect (drop_down, "notify::selected", callback, tab);
  gtk_box_append (GTK_BOX (box), drop_down);
  return drop_down;
}

/* Adds a check box "Hide ..." for the upward or downward notes. */
static GtkWidget *
tuning_app_window_add_hide_check (GtkWidget *box, const gchar *title, gboolean upward, GCallback callback, TuningTab *tab)
{
  GtkWidget *check = gtk_check_button_new_with_label (title);

  g_object_set_data (G_OBJECT (check), "upward", GINT_TO_POINTER (upward));
  g_signal_connect (check, "toggled", callback, tab);
  gtk_box_append (GTK_BOX (box), check);
  return check;
}

/* Adds the check boxes "Show on the buttons" and the label for the values of a note, which is returned. */
static GtkWidget *
tuning_app_window_add_show_checks (GtkWidget *box, gboolean with_distance, GCallback callback, TuningTab *tab)
{
  static const struct { const gchar *title; TuningNoteShow show; gboolean is_active; } checks[] = {
    { "Name before transposition",      TUNING_NOTE_SHOW_CHAIN_NAME,      FALSE },
    { "Name",                           TUNING_NOTE_SHOW_NAME,            TRUE  },
    { "Ratio before transposition",     TUNING_NOTE_SHOW_CHAIN_RATIO,     FALSE },
    { "Ratio",                          TUNING_NOTE_SHOW_RATIO,           FALSE },
    { "Cents before transposition",     TUNING_NOTE_SHOW_CHAIN_CENTS,     FALSE },
    { "Size in cents",                  TUNING_NOTE_SHOW_CENTS,           TRUE  },
    { "Frequency before transposition", TUNING_NOTE_SHOW_CHAIN_FREQUENCY, FALSE },
    { "Frequency",                      TUNING_NOTE_SHOW_FREQUENCY,       FALSE },
    { "Distance from the start",        TUNING_NOTE_SHOW_DISTANCE,        FALSE },
  };

  gtk_widget_set_margin_top (tuning_app_window_add_title (box, "Show on the buttons:"), 10);
  for (guint n = 0; n < G_N_ELEMENTS (checks); n++)
    {
      if (checks[n].show == TUNING_NOTE_SHOW_DISTANCE && !with_distance)
        continue;

      GtkWidget *check = gtk_check_button_new_with_label (checks[n].title);

      gtk_check_button_set_active (GTK_CHECK_BUTTON (check), checks[n].is_active);
      g_object_set_data (G_OBJECT (check), "show", GUINT_TO_POINTER (checks[n].show));
      g_signal_connect (check, "toggled", callback, tab);
      gtk_box_append (GTK_BOX (box), check);
    }

  GtkWidget *message = tuning_app_window_add_title (box, "");
  gtk_label_set_wrap (GTK_LABEL (message), TRUE);
  gtk_label_set_selectable (GTK_LABEL (message), TRUE);      /* the values can be copied */
  gtk_widget_set_margin_top (message, 20);
  return message;
}

/* Creates a page: on the left side the diagram, on the right side its settings. Both can be scrolled,
 * because many notes need a large diagram, and small screens have no space for all settings. */
static GtkWidget *
tuning_app_window_create_diagram_page (GtkWidget *diagram, GtkWidget *settings)
{
  GtkWidget *page = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 10);
  GtkWidget *scrolled_window = gtk_scrolled_window_new ();
  GtkWidget *settings_scrolled_window = gtk_scrolled_window_new ();

  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scrolled_window), diagram);
  gtk_widget_set_hexpand (scrolled_window, TRUE);
  gtk_widget_set_vexpand (scrolled_window, TRUE);
  gtk_box_append (GTK_BOX (page), scrolled_window);

  gtk_widget_set_size_request (settings, 230, -1);      /* the diagram must not move when the text changes */
  gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (settings_scrolled_window), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (settings_scrolled_window), settings);
  gtk_box_append (GTK_BOX (page), settings_scrolled_window);
  return page;
}


/* ---------- the page "Circles / Bars" ---------- */

/* One of the check boxes was changed: writes the checked values on the buttons. */
static void
tuning_app_window_circle_check_toggled (GtkWidget *check, TuningTab *tab)
{
  tuning_circle_set_show (TUNING_CIRCLE (tab->circle), tuning_app_window_get_show (check));
  tuning_bars_set_show (TUNING_BARS (tab->bars), tuning_app_window_get_show (check));
}

/* Another order was chosen for one circle. The texts of the list are in the same order as the
 * values of TuningNoteOrder, so the number of the chosen text is the value. */
static void
tuning_app_window_circle_order_changed (GtkDropDown *drop_down, GParamSpec *pspec G_GNUC_UNUSED, TuningTab *tab)
{
  gboolean upward = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (drop_down), "upward"));
  TuningNoteOrder order = (TuningNoteOrder) gtk_drop_down_get_selected (drop_down);

  tuning_circle_set_order (TUNING_CIRCLE (tab->circle), upward, order);
  tuning_bars_set_order (TUNING_BARS (tab->bars), upward, order);
  tuning_app_window_mark_selected (tab);
}

/* "Hide outer circle" or "Hide inner circle" was changed. */
static void
tuning_app_window_circle_hide_toggled (GtkCheckButton *check, TuningTab *tab)
{
  gboolean upward = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (check), "upward"));
  gboolean hidden = gtk_check_button_get_active (check);

  tuning_circle_set_hidden (TUNING_CIRCLE (tab->circle), upward, hidden);
  tuning_bars_set_hidden (TUNING_BARS (tab->bars), upward, hidden);
  tuning_app_window_mark_selected (tab);
}

/* The settings are the same for circles and bars, only their titles are different. */
static void
tuning_app_window_update_circle_titles (TuningTab *tab)
{
  const guint is_bars = tab->diagram == DIAGRAM_CIRCLES ? 0 : 1;
  static const gchar *titles[2][2] = {           /* [is_bars][upward] */
    { "Inner circle (downward):", "Outer circle (upward):" },
    { "Downward bars:",           "Upward bars:"           },
  };
  static const gchar *hide_titles[2][2] = {
    { "Hide inner circle",  "Hide outer circle" },
    { "Hide downward bars", "Hide upward bars"  },
  };

  for (guint upward = 0; upward < 2; upward++)
    {
      gtk_label_set_text (GTK_LABEL (tab->circle_titles[upward]), titles[is_bars][upward]);
      gtk_check_button_set_label (GTK_CHECK_BUTTON (tab->circle_hide_checks[upward]), hide_titles[is_bars][upward]);
    }

  gtk_widget_set_visible (tab->circle_bar_length_box, is_bars);
}

/* Circles or bars were chosen: shows this diagram and hides the other one. */
static void
tuning_app_window_circle_view_changed (GtkDropDown *drop_down, GParamSpec *pspec G_GNUC_UNUSED, TuningTab *tab)
{
  tab->diagram = gtk_drop_down_get_selected (drop_down);

  tuning_bars_set_horizontal (TUNING_BARS (tab->bars), tab->diagram == DIAGRAM_HORIZONTAL_BARS);
  gtk_widget_set_visible (tab->circle, tab->diagram == DIAGRAM_CIRCLES);
  gtk_widget_set_visible (tab->bars, tab->diagram != DIAGRAM_CIRCLES);

  tuning_app_window_update_circle_titles (tab);
  tuning_app_window_fill_circle_page (tab);
  tuning_app_window_mark_selected (tab);
}

/* "After transposition" (0) or "Before transposition" (1) */
static const gchar *transposition_texts[] = { "After transposition", "Before transposition", NULL };

/* Another length of the bars was chosen. */
static void
tuning_app_window_circle_bar_length_changed (GtkDropDown *drop_down, GParamSpec *pspec G_GNUC_UNUSED, TuningTab *tab)
{
  tab->bars_before = gtk_drop_down_get_selected (drop_down) == 1;
  tuning_bars_set_before (TUNING_BARS (tab->bars), tab->bars_before);
  tuning_app_window_mark_selected (tab);
}

/* Adds the settings of one circle: a title, the list "By steps", "Ascending", "Descending" and a
 * check box to hide the circle. tuning_app_window_update_circle_titles() sets the titles. */
static void
tuning_app_window_add_circle_settings (TuningTab *tab, GtkWidget *box, gboolean upward)
{
  static const gchar *orders[] = { "By steps", "Ascending", "Descending", NULL };

  tab->circle_titles[upward ? 1 : 0] = tuning_app_window_add_title (box, NULL);

  GtkWidget *drop_down = tuning_app_window_add_list (box, orders, G_CALLBACK (tuning_app_window_circle_order_changed), tab);
  g_object_set_data (G_OBJECT (drop_down), "upward", GINT_TO_POINTER (upward));

  tab->circle_hide_checks[upward ? 1 : 0] =
    tuning_app_window_add_hide_check (box, NULL, upward, G_CALLBACK (tuning_app_window_circle_hide_toggled), tab);
}

static GtkWidget *
tuning_app_window_create_circle_page (TuningTab *tab)
{
  static const gchar *views[] = { "Circles", "Bars (vertical)", "Bars (horizontal)", NULL };
  GtkWidget *settings = gtk_box_new (GTK_ORIENTATION_VERTICAL, 5);

  tab->circle = tuning_circle_new ();
  tab->bars   = tuning_bars_new ();

  /* only one diagram is visible and gets all the space, see tuning_app_window_circle_view_changed() */
  GtkWidget *diagrams[] = { tab->circle, tab->bars };
  GtkWidget *diagram_box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  for (guint n = 0; n < G_N_ELEMENTS (diagrams); n++)
    {
      g_signal_connect (diagrams[n], "note-clicked", G_CALLBACK (tuning_app_window_note_clicked), tab);
      gtk_widget_set_vexpand (diagrams[n], TRUE);
      gtk_widget_set_visible (diagrams[n], diagrams[n] == tab->circle);
      gtk_box_append (GTK_BOX (diagram_box), diagrams[n]);
    }

  tuning_app_window_add_title (settings, "Show as:");
  tuning_app_window_add_list (settings, views, G_CALLBACK (tuning_app_window_circle_view_changed), tab);

  tab->circle_bar_length_box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 5);      /* not visible for circles */
  tuning_app_window_add_title (tab->circle_bar_length_box, "Length of the bars (cents):");
  tuning_app_window_add_list (tab->circle_bar_length_box, transposition_texts,
                              G_CALLBACK (tuning_app_window_circle_bar_length_changed), tab);
  gtk_box_append (GTK_BOX (settings), tab->circle_bar_length_box);

  tuning_app_window_add_circle_settings (tab, settings, TRUE);
  tuning_app_window_add_circle_settings (tab, settings, FALSE);
  tuning_app_window_update_circle_titles (tab);

  tab->circle_message = tuning_app_window_add_show_checks (settings, FALSE,
                                                           G_CALLBACK (tuning_app_window_circle_check_toggled), tab);
  return tuning_app_window_create_diagram_page (diagram_box, settings);
}


/* ---------- the page "Monochord" ---------- */

/* One of the check boxes was changed: writes the checked values on the buttons. */
static void
tuning_app_window_monochord_check_toggled (GtkWidget *check, TuningTab *tab)
{
  tuning_monochord_set_show (TUNING_MONOCHORD (tab->monochord), tuning_app_window_get_show (check));
}

/* "Hide upward string" or "Hide downward string" was changed. */
static void
tuning_app_window_monochord_hide_toggled (GtkCheckButton *check, TuningTab *tab)
{
  tuning_monochord_set_hidden (TUNING_MONOCHORD (tab->monochord),
                               GPOINTER_TO_INT (g_object_get_data (G_OBJECT (check), "upward")),
                               gtk_check_button_get_active (check));
  tuning_app_window_mark_selected (tab);
}

/* The places after or before transposition were chosen. */
static void
tuning_app_window_monochord_places_changed (GtkDropDown *drop_down, GParamSpec *pspec G_GNUC_UNUSED, TuningTab *tab)
{
  tab->monochord_before = gtk_drop_down_get_selected (drop_down) == 1;
  tuning_monochord_set_before (TUNING_MONOCHORD (tab->monochord), tab->monochord_before);
  tuning_app_window_mark_selected (tab);
  tuning_app_window_update_sound (tab);      /* the cursor can have another frequency now */
}

/* Another total string length was entered, e.g. 650 (mm). */
static void
tuning_app_window_total_length_changed (GtkSpinButton *spin_button, TuningTab *tab)
{
  tuning_monochord_set_total_length (TUNING_MONOCHORD (tab->monochord), gtk_spin_button_get_value (spin_button));
  tuning_app_window_mark_selected (tab);
}

static GtkWidget *
tuning_app_window_create_monochord_page (TuningTab *tab)
{
  GtkWidget *settings = gtk_box_new (GTK_ORIENTATION_VERTICAL, 5);

  tab->monochord = tuning_monochord_new ();
  g_signal_connect (tab->monochord, "note-clicked", G_CALLBACK (tuning_app_window_note_clicked), tab);
  g_signal_connect (tab->monochord, "cursor-moved", G_CALLBACK (tuning_app_window_cursor_moved), tab);

  tuning_app_window_add_title (settings, "Places on the string:");
  tuning_app_window_add_list (settings, transposition_texts,
                              G_CALLBACK (tuning_app_window_monochord_places_changed), tab);

  /* the unit is free, e.g. mm or cm */
  GtkWidget *total_length_input = gtk_spin_button_new_with_range (0.01, 100000.0, 1.0);
  gtk_spin_button_set_digits (GTK_SPIN_BUTTON (total_length_input), 2);
  gtk_spin_button_set_value (GTK_SPIN_BUTTON (total_length_input), 1.0);
  g_signal_connect (total_length_input, "value-changed", G_CALLBACK (tuning_app_window_total_length_changed), tab);
  tuning_app_window_add_title (settings, "Total string length:");
  gtk_box_append (GTK_BOX (settings), total_length_input);

  tuning_app_window_add_hide_check (settings, "Hide upward string", TRUE,
                                    G_CALLBACK (tuning_app_window_monochord_hide_toggled), tab);
  tuning_app_window_add_hide_check (settings, "Hide downward string", FALSE,
                                    G_CALLBACK (tuning_app_window_monochord_hide_toggled), tab);

  tab->cursor_check = gtk_check_button_new_with_label ("Listen to the cursor");
  gtk_check_button_set_active (GTK_CHECK_BUTTON (tab->cursor_check), TRUE);
  g_signal_connect_swapped (tab->cursor_check, "toggled", G_CALLBACK (tuning_app_window_update_sound), tab);
  gtk_box_append (GTK_BOX (settings), tab->cursor_check);

  tab->monochord_message = tuning_app_window_add_show_checks (settings, TRUE,
                                                              G_CALLBACK (tuning_app_window_monochord_check_toggled), tab);
  return tuning_app_window_create_diagram_page (tab->monochord, settings);
}


/* The colors of the notes: blue for upward, orange for downward. */
static void
tuning_app_window_load_circle_colors (void)
{
  static gboolean is_loaded = FALSE;

  if (is_loaded)
    return;
  is_loaded = TRUE;

  GtkCssProvider *provider = gtk_css_provider_new ();
  const gchar *css =
    ".tuning-note { padding: 3px 7px; min-width: 24px; min-height: 20px; background-image: none; font-size: 90%; }"
    ".tuning-note-up { background-color: #cfe2f7; color: #10304f; }"
    ".tuning-note-up:hover { background-color: #aecdf0; }"
    ".tuning-note-down { background-color: #fbe3c8; color: #4f3010; }"
    ".tuning-note-down:hover { background-color: #f5cb9b; }"
    ".tuning-note-selected, .tuning-note-selected:hover { background-color: #1b7a3d; color: #ffffff; }"
    ".tuning-cell { padding: 0px 4px; border-radius: 4px; }"
    ".tuning-cell:hover { background-color: rgba(27, 122, 61, 0.2); }"
    ".tuning-cell-selected, .tuning-cell-selected:hover { background-color: #1b7a3d; color: #ffffff; }";

#if GTK_CHECK_VERSION (4, 12, 0)
  gtk_css_provider_load_from_string (provider, css);
#else
  gtk_css_provider_load_from_data (provider, css, -1);      /* the old name of the function */
#endif
  gtk_style_context_add_provider_for_display (gdk_display_get_default (), GTK_STYLE_PROVIDER (provider),
                                              GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
  g_object_unref (provider);
}


/* Writes the values of the generator sliders into the tuning object. */
static void
tuning_app_window_update_generators (TuningTab *tab)
{
  for (guint n = 0; n < tab->generators->len; n++)
    {
      gdouble value = gtk_adjustment_get_value (g_ptr_array_index (tab->generators, n));

      if (TUNING_IS_GRID_OBJECT (tab->tuning_object))
        tuning_grid_object_set_generator_value (TUNING_GRID_OBJECT (tab->tuning_object), n, value);
      else                                       /* a plain number: only one generator */
        g_object_set (tab->tuning_object, "generative-interval", value, NULL);
    }

  /* a plain number has no steps: then the lists are empty */
  for (guint n = 0; n < tab->step_lowers->len; n++)
    {
      GtkAdjustment *lower = g_ptr_array_index (tab->step_lowers, n);
      GtkAdjustment *upper = g_ptr_array_index (tab->step_uppers, n);

      if (lower != NULL)
        tuning_grid_object_set_step_lower (TUNING_GRID_OBJECT (tab->tuning_object), n,
                                           (gint) gtk_adjustment_get_value (lower));
      if (upper != NULL)
        tuning_grid_object_set_step_upper (TUNING_GRID_OBJECT (tab->tuning_object), n,
                                           (gint) gtk_adjustment_get_value (upper));
    }
}


/* A value of the tab was changed: calculates the intervals again and updates the table, the diagrams
 * and the tones that are played now. */
static void
tuning_app_window_update_tuning (TuningTab *tab)
{
  GError *error = NULL;

  if (tab->resetting)      /* wait until all values are back, then update once */
    return;

  g_object_set (tab->tuning_object,
                "fundamental-frequency", gtk_adjustment_get_value (tab->fundamental_frequency),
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
  tuning_app_window_update_generators (tab);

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
  tuning_app_window_fill_diagrams (tab);
  tuning_app_window_mark_selected (tab);
  tuning_app_window_update_sound (tab);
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
  for (guint n = 0; n < tab->sliders->len; n++)
    {
      const Slider *slider = &g_array_index (tab->sliders, Slider, n);

      gtk_adjustment_set_value (slider->adjustment, slider->first_value);
      /* also corrects an entry field with a typed number that was not confirmed with Enter */
      g_signal_emit_by_name (slider->adjustment, "value-changed");
    }
  gtk_check_button_set_active (GTK_CHECK_BUTTON (tab->lower_limit_enabled), tab->first_lower_limit_enabled);
  gtk_check_button_set_active (GTK_CHECK_BUTTON (tab->upper_limit_enabled), tab->first_upper_limit_enabled);
  tab->resetting = FALSE;

  tuning_app_window_update_tuning (tab);
}


/* From now on, every change of this slider updates the table. Its first value is remembered for
 * "Reset Tuning". NULL (a step that is not set) is ignored. */
static void
tuning_app_window_connect_slider (TuningTab *tab, GtkAdjustment *adjustment)
{
  if (adjustment == NULL)
    return;

  const Slider slider = { adjustment, gtk_adjustment_get_value (adjustment) };

  g_array_append_val (tab->sliders, slider);
  g_signal_connect_swapped (adjustment, "value-changed", G_CALLBACK (tuning_app_window_update_tuning), tab);
}


/* Adds the slider "Step Lower" or "Step Upper" of one generator at "*row" and moves "*row" on.
 * Returns NULL and adds nothing if the generator does not have this step. */
static GtkAdjustment *
tuning_app_window_add_step (GtkGrid *grid, gint *row, const gchar *title, const gchar *symbol,
                            gboolean is_set, gint step)
{
  if (!is_set)
    return NULL;

  gchar *full_title = g_strdup_printf ("%s of %s: ", title, symbol);
  GtkAdjustment *adjustment = tuning_app_window_add_field (grid, *row, full_title, step, -20.0, 20.0, 0, NULL);

  g_free (full_title);
  *row += 3;
  return adjustment;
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

gboolean is_grid = TUNING_IS_GRID_OBJECT (tuning_object);      /* a list of generators, a, v ... */
guint n_titles = is_grid ? G_N_ELEMENTS (grid_column_titles) : G_N_ELEMENTS (column_titles);

/* everything that belongs to this tab; the cells of the table need it for the sound */
TuningTab *tab = g_new0 (TuningTab, 1);
tab->tuning_object = g_object_ref (tuning_object);
tab->result = g_object_ref (result);
tab->selected = g_array_new (FALSE, FALSE, sizeof (guint));
tab->cells = g_ptr_array_new_with_free_func (g_object_unref);

for (guint column=0;column<n_titles;column++)
{
  gchar *title = is_grid ? grid_column_title (tuning_object, column) : g_strdup (column_titles[column]);
  tuning_app_window_add_column (GTK_COLUMN_VIEW(tuning_object_data_string_column_view),
                                title,
                                column,
                                tab);
  g_free (title);
}


tuning_app_window_fill_table (result, tuning_object);

/* the cells are selected by tuning_app_window_cell_released(), so the table itself selects no rows */
GtkNoSelection *selection = gtk_no_selection_new (G_LIST_MODEL (result));   /* takes over "result" */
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
tab->generators = g_ptr_array_new ();
tab->step_lowers = g_ptr_array_new ();
tab->step_uppers = g_ptr_array_new ();
tab->sliders = g_array_new (FALSE, FALSE, sizeof (Slider));

gint row = 0;
tab->fundamental_frequency = tuning_app_window_add_field (GTK_GRID (grid), row,
  "Fundamental Frequency: ", fundamental_frequency, 1.0, 2000.0, 4, NULL);
row += 3;

if (is_grid)
{
  const GPtrArray *generators = tuning_grid_object_get_generators (TUNING_GRID_OBJECT (tuning_object));

  for (guint n = 0; n < generators->len; n++)
  {
    const TuningGenerator *generator = g_ptr_array_index (generators, n);
    gchar *title = g_strdup_printf ("Generator %s: ", generator->symbol);

    g_ptr_array_add (tab->generators, tuning_app_window_add_field (GTK_GRID (grid), row, title,
      generator->value, n == 0 ? 1.01 : 1.0, 4.0, 4, NULL));      /* the first one, a, must be > 1 */
    row += 3;
    g_free (title);

    g_ptr_array_add (tab->step_lowers, tuning_app_window_add_step (GTK_GRID (grid), &row, "Step Lower",
      generator->symbol, generator->step_lower_is_set, generator->step_lower));
    g_ptr_array_add (tab->step_uppers, tuning_app_window_add_step (GTK_GRID (grid), &row, "Step Upper",
      generator->symbol, generator->step_upper_is_set, generator->step_upper));
  }
}
else
{
  g_ptr_array_add (tab->generators, tuning_app_window_add_field (GTK_GRID (grid), row,
    "Generative Interval: ", generative_interval, 1.0, 4.0, 4, NULL));
  row += 3;
}

tab->number_of_main_intervals = tuning_app_window_add_field (GTK_GRID (grid), row,
  "Number of Main Intervals: ", number_of_main_intervals, 1.0, 100.0, 0, NULL);
row += 3;
tab->number_of_extended_intervals = tuning_app_window_add_field (GTK_GRID (grid), row,
  "Number of Extended Intervals: ", number_of_extended_intervals, 0.0, 100.0, 0, NULL);
row += 3;
tab->total_cent = tuning_app_window_add_field (GTK_GRID (grid), row,
  "Total Cent: ", total_cent, 1.0, 1e5, 4, NULL);
row += 3;
tab->lower_limit = tuning_app_window_add_field (GTK_GRID (grid), row,
  "Interval Size Convention Lower Limit: ", interval_size_convention_lower_limit, 0.1, 4.0, 4,
  &tab->lower_limit_enabled);
row += 4;      /* one row more for "Enabled" */
tab->upper_limit = tuning_app_window_add_field (GTK_GRID (grid), row,
  "Interval Size Convention Upper Limit: ", interval_size_convention_upper_limit, 0.1, 4.0, 4,
  &tab->upper_limit_enabled);

gtk_check_button_set_active (GTK_CHECK_BUTTON (tab->lower_limit_enabled), interval_size_convention_lower_limit_is_set);
gtk_check_button_set_active (GTK_CHECK_BUTTON (tab->upper_limit_enabled), interval_size_convention_upper_limit_is_set);

/* always visible, so that the window does not jump when a message appears */
tab->message = gtk_label_new ("");
gtk_label_set_wrap (GTK_LABEL (tab->message), TRUE);      /* a long path must not widen the window */
gtk_label_set_wrap_mode (GTK_LABEL (tab->message), PANGO_WRAP_WORD_CHAR);

/* from now on, every change updates the table */
tuning_app_window_connect_slider (tab, tab->fundamental_frequency);
for (guint n = 0; n < tab->generators->len; n++)
  tuning_app_window_connect_slider (tab, g_ptr_array_index (tab->generators, n));
for (guint n = 0; n < tab->step_lowers->len; n++)
{
  tuning_app_window_connect_slider (tab, g_ptr_array_index (tab->step_lowers, n));
  tuning_app_window_connect_slider (tab, g_ptr_array_index (tab->step_uppers, n));
}
tuning_app_window_connect_slider (tab, tab->number_of_main_intervals);
tuning_app_window_connect_slider (tab, tab->number_of_extended_intervals);
tuning_app_window_connect_slider (tab, tab->total_cent);
tuning_app_window_connect_slider (tab, tab->lower_limit);
tuning_app_window_connect_slider (tab, tab->upper_limit);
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

/* three pages: "Table", "Circles / Bars" and "Monochord"; the buttons above them change the page */
GtkWidget *pages = gtk_stack_new ();
GtkWidget *pages_switcher = gtk_stack_switcher_new ();
GtkWidget *pages_box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 5);
tuning_app_window_load_circle_colors ();
gtk_stack_add_titled (GTK_STACK(pages), scrolled_window, "table", "Table");
gtk_stack_add_titled (GTK_STACK(pages), tuning_app_window_create_circle_page (tab), "circles", "Circles / Bars");
gtk_stack_add_titled (GTK_STACK(pages), tuning_app_window_create_monochord_page (tab), "monochord", "Monochord");
gtk_stack_switcher_set_stack (GTK_STACK_SWITCHER(pages_switcher), GTK_STACK(pages));
gtk_box_append (GTK_BOX(pages_box), tuning_app_window_create_sound_line (tab, pages_switcher));
gtk_box_append (GTK_BOX(pages_box), pages);
gtk_box_append (GTK_BOX(gtk_box), pages_box);
tuning_app_window_fill_diagrams (tab);


gtk_box_append (GTK_BOX(gtk_main_box),gtk_box);

/* one line for the selected tones and the messages, so that the diagrams keep their space */
GtkWidget *message_box = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 20);
gtk_widget_set_halign (message_box, GTK_ALIGN_CENTER);
tab->sound_label = gtk_label_new ("");
gtk_label_set_ellipsize (GTK_LABEL (tab->sound_label), PANGO_ELLIPSIZE_END);
gtk_box_append (GTK_BOX(message_box), tab->sound_label);
gtk_box_append (GTK_BOX(message_box), tab->message);
gtk_box_append (GTK_BOX(gtk_main_box), message_box);

/* the cursor is only heard on the page "Monochord", and only the visible tab is heard */
g_signal_connect_swapped (tab->monochord, "map", G_CALLBACK (tuning_app_window_update_sound), tab);
g_signal_connect_swapped (tab->monochord, "unmap", G_CALLBACK (tuning_app_window_update_sound), tab);
g_signal_connect_swapped (tab->play_button, "map", G_CALLBACK (tuning_app_window_update_sound), tab);
g_signal_connect_swapped (tab->play_button, "unmap", G_CALLBACK (tuning_app_window_update_sound), tab);
tuning_app_window_update_sound (tab);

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

/* The number of the tab must be unique. If tunings were cancelled, "i" can already be used
 * by another tab: then take the next free number. */
GtkStack *stack = GTK_STACK(tuning_app_window->tuning_app_window_stack);
gchar *str_1 = g_strdup_printf("%u", i);
while (gtk_stack_get_child_by_name (stack, str_1) != NULL)
{
  g_free (str_1);
  i++;
  str_1 = g_strdup_printf("%u", i);
}
gchar *str_2 = " ";
gchar *result_str = g_strconcat(tuning_object_name,str_2, str_1, NULL);
gtk_stack_add_titled (stack,
 gtk_main_box,
 str_1,
 result_str
);

/* show the new tab */
gtk_stack_set_visible_child (stack, gtk_main_box);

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

/* at the start, show the first tuning */
GtkWidget *first_tab = gtk_widget_get_first_child (tuning_app_window->tuning_app_window_stack);
if (first_tab != NULL)
  gtk_stack_set_visible_child (GTK_STACK(tuning_app_window->tuning_app_window_stack), first_tab);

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