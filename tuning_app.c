#include "tuning_app.h"
#include "tuning_app_win.h"
//#include "tuning_object.h"

typedef enum
{
  PROP_TUNING_OBJECT = 1,
  PROP_TUNING_OBJECT_ARRAY,
  PROP_TUNING_OBJECT_NUMBER,
  N_PROPERTIES
} TuningAppProperty;

static GParamSpec *obj_properties[N_PROPERTIES] = { NULL, };


struct _TuningApp
{
  GtkApplication parent;
  guint tuning_object_number;
  GPtrArray *tuning_object_array;
  TuningObject *tuning_object;
};

G_DEFINE_TYPE(TuningApp, tuning_app, GTK_TYPE_APPLICATION);


static void
tuning_app_set_property
                         (
                          GObject      *object,
                          guint         property_id,
                          const GValue *value,
                          GParamSpec   *pspec
                         )
{
  TuningApp *self = TUNING_APP (object);

    

  switch ((TuningAppProperty) property_id)
    {

    case PROP_TUNING_OBJECT_NUMBER:
       self->tuning_object_number=g_value_get_uint (value);
        
       g_debug ("self->tuning_object_number: %d",self->tuning_object_number);
     
      break;
    
    case PROP_TUNING_OBJECT:
      g_set_object (&self->tuning_object, g_value_get_object (value));   /* takes its own reference */
      //self->tuning_object_number=self->tuning_object_number+1;
      g_debug ("self->tuning_object");
     break;

   case PROP_TUNING_OBJECT_ARRAY:
      
      //GPtrArray *tuning_object_array = g_ptr_array_new_with_free_func(g_object_unref);
      /* release the old array, then keep an own reference to the new one */
      g_clear_pointer (&self->tuning_object_array, g_ptr_array_unref);
      self->tuning_object_array = g_value_dup_boxed (value);
      //self->tuning_object_number=self->tuning_object_number+1;
      g_debug ("self->tuning_object_array");
     break;
   
    
  default:
      /* We don't have any other property... */
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break; 
    }
}


static void
tuning_app_get_property 
                         (
                          GObject    *object,
                          guint       property_id,
                          GValue     *value,
                          GParamSpec *pspec
                         )
{
  TuningApp *self = TUNING_APP (object);

  switch ((TuningAppProperty) property_id)
    {

        case PROP_TUNING_OBJECT_NUMBER:
        g_debug ("self->tuning_object_number is %d",self->tuning_object_number);
        g_value_set_uint (value, self->tuning_object_number);
        break;
     
       case PROP_TUNING_OBJECT:
       g_value_set_object (value, G_OBJECT(self->tuning_object));
      break;

    
     case PROP_TUNING_OBJECT_ARRAY:
      g_value_set_boxed(value,self->tuning_object_array) ;
      g_debug ("self->tuning_object_array");
     break;

  

  default:
      /* We don't have any other property... */
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}





/* called when the app is no longer used: release what it still holds */
static void
tuning_app_finalize (GObject *object)
{
  TuningApp *self = TUNING_APP (object);

  g_clear_object (&self->tuning_object);
  g_clear_pointer (&self->tuning_object_array, g_ptr_array_unref);

  G_OBJECT_CLASS (tuning_app_parent_class)->finalize (object);
}

static void
tuning_app_init (TuningApp *app)
{
}

static void
new_tuning_menu_activated (GSimpleAction *action,
                       GVariant      *parameter,
                       gpointer       app)
{
g_print("new_tuning_menu_activated \n");
}

static void
open_tuning_menu_activated (GSimpleAction *action,
                       GVariant      *parameter,
                       gpointer       app)
{
g_print("open_tuning_menu_activated \n");

}

static void
save_tuning_menu_activated (GSimpleAction *action,
                       GVariant      *parameter,
                       gpointer       app)
{

g_print("save_tuning_menu_activated \n");
}

static void
save_as_tuning_menu_activated (GSimpleAction *action,
                       GVariant      *parameter,
                       gpointer       app)
{
  g_print("save_as_tuning_menu_activated\n");

}

static void
quit_activated (GSimpleAction *action,
                GVariant      *parameter,
                gpointer       app)
{
  g_application_quit (G_APPLICATION (app));
}


static GActionEntry app_entries[] =
{
  { "create_new_tuning", new_tuning_menu_activated, NULL, NULL, NULL },
  { "open_tuning", open_tuning_menu_activated, NULL, NULL, NULL },
  { "save_tuning", save_tuning_menu_activated, NULL, NULL, NULL },
  { "save_as_tuning", save_as_tuning_menu_activated, NULL, NULL, NULL },
  { "quit", quit_activated, NULL, NULL, NULL }
};


static void
tuning_app_startup (GApplication *app)
{
  const char *quit_accels[2] = { "<Ctrl>Q", NULL };

  G_APPLICATION_CLASS (tuning_app_parent_class)->startup (app);

  g_set_application_name("My Tuning Application");   /* startup runs only once */

  g_action_map_add_action_entries (G_ACTION_MAP (app),
                                   app_entries, G_N_ELEMENTS (app_entries),
                                   app);
  gtk_application_set_accels_for_action (GTK_APPLICATION (app),
                                         "app.quit",
                                         quit_accels);
}


static void
tuning_app_activate (GApplication *app)
{
  g_debug("this is tuning_app_activate");
  TuningAppWindow *win;
  win = tuning_app_window_new (TUNING_APP (app));
  gtk_window_present (GTK_WINDOW (win));
  tuning_app_window_activate (win);
  
}

static void
tuning_app_class_init (TuningAppClass *class)
{
   GObjectClass *object_class = G_OBJECT_CLASS (class);
    object_class->set_property = tuning_app_set_property;
   object_class->get_property = tuning_app_get_property; 
   object_class->finalize = tuning_app_finalize;
 

   obj_properties[PROP_TUNING_OBJECT_NUMBER] =
    g_param_spec_uint (
                       "tuning-object-number",
  		       "Tuning Object Number",
  		       "Tuning Object Number",
			0,
                        G_MAXUINT,
                        0,
                        G_PARAM_READWRITE
                       ); 


  
  obj_properties[PROP_TUNING_OBJECT] =g_param_spec_object (
  					"tuning-object",
  					"Tuning Object",
  					"Tuning Object",
  					TUNING_OBJECT_TYPE,
  					G_PARAM_READWRITE
						);

  obj_properties[PROP_TUNING_OBJECT_ARRAY] =g_param_spec_boxed (
  					"tuning-object-array",
  					"Tuning Object Array",
  					"Tuning Object Array",
  					G_TYPE_PTR_ARRAY,
  					G_PARAM_READWRITE
						);
 
  g_debug("before g_object_class_install_property");
  g_object_class_install_properties (
  object_class,
  N_PROPERTIES,
  obj_properties
  );
  
g_debug("after g_object_class_install_property"); 
  
   G_APPLICATION_CLASS (class)->startup = tuning_app_startup;
   G_APPLICATION_CLASS (class)->activate = tuning_app_activate;
 
  
  
}

TuningApp *
tuning_app_new (void)
{
  return g_object_new (TUNING_APP_TYPE,
                       "application-id", "org.gtk.tuningapp",
                       "flags", G_APPLICATION_NON_UNIQUE,   /* every start gets its own window and tunings */
                       NULL
			);
}