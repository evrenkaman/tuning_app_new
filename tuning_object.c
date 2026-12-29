#include <math.h>
#include "tuning_object.h"
#include "tuning_config.h"


/* The values of one tuning. They are private: other files and subclasses
 * use the properties or the getters. */
typedef struct
{
  gchar    *tuning_name;
  gdouble   fundamental_frequency;
  gdouble   generative_interval;
  guint     number_of_main_intervals;
  guint     number_of_extended_intervals;
  gdouble   total_cent;
  gdouble   interval_size_convention_upper_limit;
  gdouble   interval_size_convention_lower_limit;
  gboolean  interval_size_convention_upper_limit_is_set;
  gboolean  interval_size_convention_lower_limit_is_set;

  /* Results of calculate_intervals. Row 0 = upward, row 1 = downward intervals;
   * each row has main + extended intervals elements. NULL before the calculation. */
  gdouble  *interval_array[2];
  gdouble  *interval_size_in_cents_array[2];
  gdouble  *transposed_interval_array[2];
  gdouble  *transposed_interval_size_in_cents_array[2];
  guint    *interval_ascended_order_index_array[2];
  GList    *name_list_1;                       /* GString * */
  GList    *name_list_2;                       /* GString * */
} TuningObjectPrivate;

G_DEFINE_TYPE_WITH_PRIVATE (TuningObject, tuning_object, G_TYPE_OBJECT)

#define PRIV(self) ((TuningObjectPrivate *) tuning_object_get_instance_private (self))

enum
{
  PROP_0,
  PROP_TUNING_NAME,
  PROP_FUNDAMENTAL_FREQUENCY,
  PROP_GENERATIVE_INTERVAL,
  PROP_NUMBER_OF_MAIN_INTERVALS,
  PROP_NUMBER_OF_EXTENDED_INTERVALS,
  PROP_TOTAL_CENT,
  PROP_UPPER_LIMIT,
  PROP_LOWER_LIMIT,
  PROP_UPPER_LIMIT_IS_SET,
  PROP_LOWER_LIMIT_IS_SET,

  /* results of the calculation, read-only */
  PROP_INTERVAL_ARRAY,
  PROP_INTERVAL_SIZE_IN_CENTS_ARRAY,
  PROP_TRANSPOSED_INTERVAL_ARRAY,
  PROP_TRANSPOSED_INTERVAL_SIZE_IN_CENTS_ARRAY,
  PROP_INTERVAL_ASCENDED_ORDER_INDEX_ARRAY,
  PROP_NAME_LIST_1,
  PROP_NAME_LIST_2,
  N_PROPS
};

static GParamSpec *properties[N_PROPS] = { NULL };

/* default values */
#define DEFAULT_FUNDAMENTAL_FREQUENCY         200.0
#define DEFAULT_GENERATIVE_INTERVAL           1.5
#define DEFAULT_NUMBER_OF_MAIN_INTERVALS      7
#define DEFAULT_NUMBER_OF_EXTENDED_INTERVALS  0
#define DEFAULT_TOTAL_CENT                    1200.0
#define DEFAULT_UPPER_LIMIT                   2.0
#define DEFAULT_LOWER_LIMIT                   1.0


/* ---------- properties ---------- */

static void
tuning_object_set_property (GObject      *object,
                            guint         prop_id,
                            const GValue *value,
                            GParamSpec   *pspec)
{
  TuningObjectPrivate *priv = PRIV (TUNING_OBJECT (object));

  switch (prop_id)
    {
    case PROP_TUNING_NAME:
      g_free (priv->tuning_name);
      priv->tuning_name = g_value_dup_string (value);
      break;
    case PROP_FUNDAMENTAL_FREQUENCY:
      priv->fundamental_frequency = g_value_get_double (value);
      break;
    case PROP_GENERATIVE_INTERVAL:
      priv->generative_interval = g_value_get_double (value);
      break;
    case PROP_NUMBER_OF_MAIN_INTERVALS:
      priv->number_of_main_intervals = g_value_get_uint (value);
      break;
    case PROP_NUMBER_OF_EXTENDED_INTERVALS:
      priv->number_of_extended_intervals = g_value_get_uint (value);
      break;
    case PROP_TOTAL_CENT:
      priv->total_cent = g_value_get_double (value);
      break;
    case PROP_UPPER_LIMIT:
      priv->interval_size_convention_upper_limit = g_value_get_double (value);
      break;
    case PROP_LOWER_LIMIT:
      priv->interval_size_convention_lower_limit = g_value_get_double (value);
      break;
    case PROP_UPPER_LIMIT_IS_SET:
      priv->interval_size_convention_upper_limit_is_set = g_value_get_boolean (value);
      break;
    case PROP_LOWER_LIMIT_IS_SET:
      priv->interval_size_convention_lower_limit_is_set = g_value_get_boolean (value);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
tuning_object_get_property (GObject    *object,
                            guint       prop_id,
                            GValue     *value,
                            GParamSpec *pspec)
{
  TuningObjectPrivate *priv = PRIV (TUNING_OBJECT (object));

  switch (prop_id)
    {
    case PROP_TUNING_NAME:
      g_value_set_string (value, priv->tuning_name);
      break;
    case PROP_FUNDAMENTAL_FREQUENCY:
      g_value_set_double (value, priv->fundamental_frequency);
      break;
    case PROP_GENERATIVE_INTERVAL:
      g_value_set_double (value, priv->generative_interval);
      break;
    case PROP_NUMBER_OF_MAIN_INTERVALS:
      g_value_set_uint (value, priv->number_of_main_intervals);
      break;
    case PROP_NUMBER_OF_EXTENDED_INTERVALS:
      g_value_set_uint (value, priv->number_of_extended_intervals);
      break;
    case PROP_TOTAL_CENT:
      g_value_set_double (value, priv->total_cent);
      break;
    case PROP_UPPER_LIMIT:
      g_value_set_double (value, priv->interval_size_convention_upper_limit);
      break;
    case PROP_LOWER_LIMIT:
      g_value_set_double (value, priv->interval_size_convention_lower_limit);
      break;
    case PROP_UPPER_LIMIT_IS_SET:
      g_value_set_boolean (value, priv->interval_size_convention_upper_limit_is_set);
      break;
    case PROP_LOWER_LIMIT_IS_SET:
      g_value_set_boolean (value, priv->interval_size_convention_lower_limit_is_set);
      break;

    /* These pointers still belong to the TuningObject: do not free them. They are
     * valid until the next calculation or until the object is freed. */
    case PROP_INTERVAL_ARRAY:
      g_value_set_pointer (value, priv->interval_array);
      break;
    case PROP_INTERVAL_SIZE_IN_CENTS_ARRAY:
      g_value_set_pointer (value, priv->interval_size_in_cents_array);
      break;
    case PROP_TRANSPOSED_INTERVAL_ARRAY:
      g_value_set_pointer (value, priv->transposed_interval_array);
      break;
    case PROP_TRANSPOSED_INTERVAL_SIZE_IN_CENTS_ARRAY:
      g_value_set_pointer (value, priv->transposed_interval_size_in_cents_array);
      break;
    case PROP_INTERVAL_ASCENDED_ORDER_INDEX_ARRAY:
      g_value_set_pointer (value, priv->interval_ascended_order_index_array);
      break;
    case PROP_NAME_LIST_1:
      g_value_set_pointer (value, priv->name_list_1);
      break;
    case PROP_NAME_LIST_2:
      g_value_set_pointer (value, priv->name_list_2);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}


/* ---------- memory for the results ---------- */

static void
free_gstring (gpointer string)
{
  g_string_free (string, TRUE);
}

static void
tuning_object_clear_results (TuningObjectPrivate *priv)
{
  for (guint row = 0; row < 2; row++)
    {
      g_clear_pointer (&priv->interval_array[row], g_free);
      g_clear_pointer (&priv->interval_size_in_cents_array[row], g_free);
      g_clear_pointer (&priv->transposed_interval_array[row], g_free);
      g_clear_pointer (&priv->transposed_interval_size_in_cents_array[row], g_free);
      g_clear_pointer (&priv->interval_ascended_order_index_array[row], g_free);
    }
  g_list_free_full (priv->name_list_1, free_gstring);
  g_list_free_full (priv->name_list_2, free_gstring);
  priv->name_list_1 = NULL;
  priv->name_list_2 = NULL;
}

static void
tuning_object_allocate_results (TuningObjectPrivate *priv, guint size)
{
  for (guint row = 0; row < 2; row++)
    {
      priv->interval_array[row]                          = g_new0 (gdouble, size);
      priv->interval_size_in_cents_array[row]            = g_new0 (gdouble, size);
      priv->transposed_interval_array[row]               = g_new0 (gdouble, size);
      priv->transposed_interval_size_in_cents_array[row] = g_new0 (gdouble, size);
      priv->interval_ascended_order_index_array[row]     = g_new0 (guint, size);
    }
}


/* ---------- virtual function: default version ---------- */

/* The test messages below use g_debug(), so they are hidden in a normal start.
 * To see them: G_MESSAGES_DEBUG=all ./tuning_app tuning_config.txt */
static gboolean
tuning_object_real_calculate_intervals (TuningObject *tuning_object, GError **error)
{

   g_debug("this is calculate_intervals(TuningObject *tuning_object, GError **error)");

  TuningObjectPrivate *self_priv = tuning_object_get_instance_private (tuning_object);
  gchar *tuning_object_name;
  gdouble fundamental_frequency;
  gdouble generative_interval;
  guint number_of_main_intervals;
  guint number_of_extended_intervals;
  gdouble total_cent;     
  gboolean interval_size_convention_lower_limit_is_set;
  gboolean interval_size_convention_upper_limit_is_set; 
  gdouble interval_size_convention_lower_limit;
  gdouble interval_size_convention_upper_limit;
  

   g_object_get (G_OBJECT (tuning_object),
               "tuning-name", &tuning_object_name, 
               "fundamental-frequency", &fundamental_frequency,
               "generative-interval", &generative_interval,
               "number-of-main-intervals", &number_of_main_intervals,
               "number-of-extended-intervals", &number_of_extended_intervals,
               "total-cent", &total_cent,
               "interval-size-convention-lower-limit-is-set", &interval_size_convention_lower_limit_is_set,
               "interval-size-convention-upper-limit-is-set", &interval_size_convention_upper_limit_is_set,
               "interval-size-convention-lower-limit", &interval_size_convention_lower_limit,
               "interval-size-convention-upper-limit", &interval_size_convention_upper_limit, 
               NULL);

  /* Check the limits first: with these values the while loops below would never end. */
  const gchar *problem=NULL;

  if(interval_size_convention_upper_limit_is_set && interval_size_convention_lower_limit_is_set)
  {
    /* the loops use upper limit / lower limit, which must be greater than 1 */
    if(interval_size_convention_upper_limit <= interval_size_convention_lower_limit)
      problem="the upper limit must be greater than the lower limit";
  }
  else if(interval_size_convention_upper_limit_is_set)
  {
    /* the loop divides by the upper limit alone */
    if(interval_size_convention_upper_limit <= 1.0)
      problem="without a lower limit, the upper limit must be greater than 1";
  }
  else if(interval_size_convention_lower_limit_is_set)
  {
    /* only a lower limit: one step multiplies by 1 / lower limit, so it must be less than 1 */
    if(interval_size_convention_lower_limit >= 1.0)
      problem="without an upper limit, the lower limit must be less than 1";
  }

  /* Check the number of intervals: the largest number in the calculation is
   * generative_interval^(number of intervals - 1). If it is larger than G_MAXDOUBLE
   * (about 1.8e308) it becomes infinite. Infinity divided by the ratio is still
   * infinity, so the while loops would never end.
   * The logarithms are compared, because the number itself would already be infinite.
   * Example: generative interval 1.5 allows up to 1751 intervals. */
  gdouble largest_exponent=(gdouble) number_of_main_intervals+number_of_extended_intervals-1.0;

  if(problem==NULL && largest_exponent*fabs(log(generative_interval)) >= log(G_MAXDOUBLE))
    problem="too many intervals for this generative interval, the numbers become too large";

  if(problem!=NULL)
  {
    g_set_error (error, TUNING_CONFIG_ERROR, TUNING_CONFIG_ERROR_VALUE,
                 "cannot calculate the intervals: %s", problem);
    g_free (tuning_object_name);
    return FALSE;
  }

gdouble interval_size_convention_ratio=interval_size_convention_upper_limit/interval_size_convention_lower_limit;


   g_debug("tuning_object_name is %s\nfundamental_frequency is %f\ngenerative_interval is %f\nnumber_of_main_intervals is %d\nnumber_of_extended_intervals is %d\ntotal_cent is %f\ninterval_size_convention_lower_limit_is_set %d\ninterval_size_convention_upper_limit_is_set %d\ninterval_size_convention_lower_limit is %f\ninterval_size_convention_upper_limit is %f\ninterval_size_convention_ratio is %f",tuning_object_name,
fundamental_frequency,generative_interval,number_of_main_intervals,
number_of_extended_intervals,total_cent,interval_size_convention_lower_limit_is_set,
interval_size_convention_upper_limit_is_set,interval_size_convention_lower_limit,
interval_size_convention_upper_limit,interval_size_convention_ratio);

     
  gdouble interval_ratio_0=0.0;
  gdouble interval_ratio_1=0.0;
  
  gdouble interval_size_in_cents_0=0.0;
  gdouble interval_size_in_cents_1=0.0;
  

  //GListStore *list_store=tuning_object->name_lists_store;
  GList *g_list_1=NULL;
  GList *g_list_2=NULL;
  GString *g_string_0=NULL;


  //list_store=g_list_store_new (G_TYPE_GLIST); 
  guint counter_a=0;
 //g_print("number_of_main_intervals: %d\n",number_of_main_intervals); 
 //g_print("total_cent: %f\n",total_cent); 
 
g_debug("number_of_extended_intervals: %d",number_of_extended_intervals); 

gdouble ir_0=0.0;
gdouble ir_1=0.0;
guint int_index_0=0;
guint int_index_1=0;
guint temp_index_0=0;

gdouble ir_2=0.0;
gdouble ir_3=0.0;
guint int_index_2=0;
guint int_index_3=0;
guint temp_index_1=0;
gdouble log_generative_interval=log(generative_interval);
guint total_interval_size=number_of_main_intervals+number_of_extended_intervals;

  /* free the results of an earlier calculation and make room for the new ones */
  tuning_object_clear_results (self_priv);
  tuning_object_allocate_results (self_priv, total_interval_size);



 for (guint i=0;i<total_interval_size;i++) 
     {
       counter_a=0;
       gchar *my_string = g_strdup_printf("%i", i);
       gchar *my_string_2;
       gchar *my_string_3;
      //gdouble interval_ratio_0= pow(generative_interval,i);
      //gdouble interval_ratio_1= pow(generative_interval,i);
      
      interval_ratio_0= exp(i*log_generative_interval);
      interval_ratio_1= exp(i*log_generative_interval);
      
     
      
      g_debug("extended interval_ratio_0 %d : %f",i,interval_ratio_0);
     
       
      //g_print("my_string_2: %s\n",my_string_2); 
      //g_print("interval_ratio_0 %d : %f\n",i,interval_ratio_0);
      
      if(interval_size_convention_upper_limit_is_set ==1)
      {

       if(interval_size_convention_lower_limit_is_set ==1)
      {    
          g_debug("There are both upper and lower limit");
          /* Both limits are set, so total_cent covers the whole range between them:
           * interval_size_convention_ratio = upper limit / lower limit.
           * Example: 1.5 / 0.75 = 2, so a factor of 2 is total_cent cents. */
          interval_size_in_cents_0=(total_cent/log(interval_size_convention_ratio))*log(interval_ratio_0); 
      g_debug("interval_size_in_cents_0: %f",interval_size_in_cents_0);
      *(*(self_priv->interval_array+0)+i)=interval_ratio_0; 
      *(*(self_priv->interval_size_in_cents_array+0)+i)=interval_size_in_cents_0;
 
        while( interval_ratio_1 > interval_size_convention_upper_limit)
      {
         counter_a=counter_a+1;
         interval_ratio_1= interval_ratio_1/interval_size_convention_ratio;
      }
       interval_size_in_cents_1=(total_cent/log(interval_size_convention_ratio))*log(interval_ratio_1);  
      *(*(self_priv->transposed_interval_array+0)+i)=interval_ratio_1;
      *(*(self_priv->interval_ascended_order_index_array+0)+i)=i;
      *(*(self_priv->transposed_interval_size_in_cents_array+0)+i)=interval_size_in_cents_1;  
       g_debug("*(*(self_priv->interval_ascended_order_index_array+0)+%d)  : %d",i,*(*(self_priv->interval_ascended_order_index_array+0)+i));  
       g_debug("interval_ratio in octave %d : %f",i,interval_ratio_1);
      
      if(i==0)
      {
      my_string_2=g_strdup ("octave");
      my_string_3=g_strdup ("a"); 
      }
      else
      {
      my_string_2=g_strconcat ("int(",my_string,")", NULL);
      my_string_3=g_strdup_printf("%iv - %ia", i, counter_a);
     }
      }
      else
      {
          g_debug("There is only upperlimit");
          interval_size_in_cents_0=(total_cent/log(interval_size_convention_upper_limit))*log(interval_ratio_0); 
      g_debug("interval_size_in_cents_0: %f",interval_size_in_cents_0);
      *(*(self_priv->interval_array+0)+i)=interval_ratio_0; 
      *(*(self_priv->interval_size_in_cents_array+0)+i)=interval_size_in_cents_0;
 
        while( interval_ratio_1 > interval_size_convention_upper_limit)
      {
         counter_a=counter_a+1;
         interval_ratio_1= interval_ratio_1/interval_size_convention_upper_limit;
      }
       interval_size_in_cents_1=(total_cent/log(interval_size_convention_upper_limit))*log(interval_ratio_1);  
      *(*(self_priv->transposed_interval_array+0)+i)=interval_ratio_1;
      *(*(self_priv->interval_ascended_order_index_array+0)+i)=i;
      *(*(self_priv->transposed_interval_size_in_cents_array+0)+i)=interval_size_in_cents_1;  
       g_debug("*(*(self_priv->interval_ascended_order_index_array+0)+%d)  : %d",i,*(*(self_priv->interval_ascended_order_index_array+0)+i));  
       g_debug("interval_ratio in octave %d : %f",i,interval_ratio_1);
      
      if(i==0)
      {
      my_string_2=g_strdup ("upper octave");
      my_string_3=g_strdup ("u_a"); 
      }
      else
      {
      my_string_2=g_strconcat ("int(",my_string,")", NULL);
      my_string_3=g_strdup_printf("%iv - %iu_a", i, counter_a);
     }
      }
      }
      else
      {
      g_debug("There is no upper limit");
      interval_size_in_cents_0=(total_cent)*log(interval_ratio_0); 
      g_debug("interval_size_in_cents_0: %f",interval_size_in_cents_0);
      *(*(self_priv->interval_array+0)+i)=interval_ratio_0; 
      *(*(self_priv->interval_size_in_cents_array+0)+i)=interval_size_in_cents_0;

      /* No upper limit: the interval is not transposed, but it is still written to the
       * transposed arrays, so that they always hold a result for every interval. */
      interval_size_in_cents_1=(total_cent)*log(interval_ratio_1);
      *(*(self_priv->transposed_interval_array+0)+i)=interval_ratio_1;
      *(*(self_priv->transposed_interval_size_in_cents_array+0)+i)=interval_size_in_cents_1;
 
      *(*(self_priv->interval_ascended_order_index_array+0)+i)=i;
      g_debug("*(*(self_priv->interval_ascended_order_index_array+0)+%d)  : %d",i,*(*(self_priv->interval_ascended_order_index_array+0)+i));  

      my_string_2=g_strconcat ("int(",my_string,")", NULL);
      my_string_3=g_strdup_printf("%iv", i);

       }
      
      //g_print("my_string_2: %s\n",my_string_2); 
      //g_print("my_string_3: %s\n",my_string_3); 


     g_string_0=g_string_new (my_string_2);
     g_list_1=g_list_append(g_list_1,g_string_0);
     g_string_0=g_string_new (my_string_3);
     g_list_2=g_list_append(g_list_2,g_string_0);
     
     g_debug("my_string_2 is %s  interval_ratio_0: %f         my_string_3 is: %s   	interval_ration_1 is: %f",my_string_2, interval_ratio_0, my_string_3, interval_ratio_1);   

      /* the lists have their own copies of the names */
      g_free (my_string);
      g_free (my_string_2);
      g_free (my_string_3);

       counter_a=0;
       my_string = g_strdup_printf("%i", -1*i);
       g_debug("extended my_string: %s",my_string);
       //gdouble interval_ratio_0= 1.0/pow(generative_interval , i);
       //gdouble interval_ratio_1= 1.0/pow(generative_interval , i);
       interval_ratio_0= 1.0/(exp(i*log(generative_interval)));
       interval_ratio_1= 1.0/(exp(i*log(generative_interval))); 

     if(interval_size_convention_lower_limit_is_set ==1)
      {

       if(interval_size_convention_upper_limit_is_set ==1)
      {  
       g_debug("There are both upper and lower limit");     
      g_debug("extended interval_ratio_0 %d : %f",i,interval_ratio_0);

       interval_size_in_cents_0=(total_cent/log(interval_size_convention_ratio))*fabs(log(interval_ratio_0)); 
       g_debug("extended interval_size_in_cents_0 %d : %f",i,interval_size_in_cents_0);
       
       *(*(self_priv->interval_array+1)+i)=interval_ratio_1;
       *(*(self_priv->interval_size_in_cents_array+1)+i)=interval_size_in_cents_0;
       //g_print("interval_ratio %d : %f\n",i,interval_ratio);
       
      while(interval_ratio_1 < interval_size_convention_lower_limit)
      {
         counter_a=counter_a+1;
         interval_ratio_1= interval_ratio_1*interval_size_convention_ratio;
      }
      *(*(self_priv->transposed_interval_array+1)+i)=interval_ratio_1;
      interval_size_in_cents_1=(total_cent/log(interval_size_convention_ratio))*log(interval_ratio_1);
       *(*(self_priv->transposed_interval_size_in_cents_array+1)+i)=interval_size_in_cents_1; 
      *(*(self_priv->interval_ascended_order_index_array+1)+i)=i;
      if(i==0)
      {
      my_string_2=g_strdup ("octave");
      my_string_3=g_strdup ("a"); 
      }
      else
      {
      my_string_2=g_strconcat ("int(",my_string,")", NULL);
      g_debug("extended my_string_2: %s",my_string_2);
      my_string_3=g_strdup_printf("%ia - %iv", counter_a, i);
     }     
    }
     else
       {
          g_debug("There is only lower limit");

            interval_size_in_cents_0=(total_cent/log(1.0/interval_size_convention_lower_limit))*fabs(log(interval_ratio_0)); 
             
       *(*(self_priv->interval_array+1)+i)=interval_ratio_1;
       *(*(self_priv->interval_size_in_cents_array+1)+i)=interval_size_in_cents_0;
       //g_print("interval_ratio %d : %f\n",i,interval_ratio);
       
      while(interval_ratio_1 < interval_size_convention_lower_limit)
      {
         counter_a=counter_a+1;
         interval_ratio_1= interval_ratio_1/interval_size_convention_lower_limit;   /* = multiply by 1 / lower limit */
      }
      *(*(self_priv->transposed_interval_array+1)+i)=interval_ratio_1;
      interval_size_in_cents_1=(total_cent/log(1.0/interval_size_convention_lower_limit))*log(interval_ratio_1);
       *(*(self_priv->transposed_interval_size_in_cents_array+1)+i)=interval_size_in_cents_1; 
      *(*(self_priv->interval_ascended_order_index_array+1)+i)=i;
      if(i==0)
      {
      my_string_2=g_strdup ("lower octave");
      my_string_3=g_strdup ("l_a"); 
      }
      else
      {
      my_string_2=g_strconcat ("int(",my_string,")", NULL);
      my_string_3=g_strdup_printf("%il_a - %iv", counter_a, i);
     } 


       }
     } 
    else
      {
        g_debug("There is no lower limit");

       interval_size_in_cents_0=(total_cent)*fabs(log(interval_ratio_0)); 
           
       *(*(self_priv->interval_array+1)+i)=interval_ratio_1;
       *(*(self_priv->interval_size_in_cents_array+1)+i)=interval_size_in_cents_0;
       //g_print("interval_ratio %d : %f\n",i,interval_ratio);
       
       *(*(self_priv->transposed_interval_array+1)+i)=interval_ratio_1;
      interval_size_in_cents_1=(total_cent)*log(interval_ratio_1);
       *(*(self_priv->transposed_interval_size_in_cents_array+1)+i)=interval_size_in_cents_1; 
      *(*(self_priv->interval_ascended_order_index_array+1)+i)=i;
      
      my_string_2=g_strconcat ("int(",my_string,")", NULL);
      my_string_3=g_strdup_printf("%iv", i);
                  
      }

      g_string_0=g_string_new (my_string_2);
      g_list_1=g_list_append(g_list_1,g_string_0);
      g_string_0=g_string_new (my_string_3);
      g_list_2=g_list_append(g_list_2,g_string_0); 

g_debug("my_string_2 is %s  interval_ratio_0: %f         my_string_3 is: %s   	interval_ration_1 is: %f",my_string_2, interval_ratio_0, my_string_3, interval_ratio_1); 

      /* the lists have their own copies of the names */
      g_free (my_string);
      g_free (my_string_2);
      g_free (my_string_3);





     }




for (guint i=0;i<number_of_main_intervals+number_of_extended_intervals-1;i++)
{
  for (guint j=0;j<number_of_main_intervals+number_of_extended_intervals-i-1; j++)
   {
      
      int_index_0=*(*(self_priv->interval_ascended_order_index_array+0)+j);
      int_index_1=*(*(self_priv->interval_ascended_order_index_array+0)+j+1); 
      ir_0=*(*(self_priv->transposed_interval_array+0)+int_index_0);
      ir_1=*(*(self_priv->transposed_interval_array+0)+int_index_1);  

      int_index_2=*(*(self_priv->interval_ascended_order_index_array+1)+j);
      int_index_3=*(*(self_priv->interval_ascended_order_index_array+1)+j+1); 
      ir_2=*(*(self_priv->transposed_interval_array+1)+int_index_2);
      ir_3=*(*(self_priv->transposed_interval_array+1)+int_index_3);  
     
     if(ir_0 > ir_1 )
       {
           temp_index_0=*(*(self_priv->interval_ascended_order_index_array+0)+j);
           *(*(self_priv->interval_ascended_order_index_array+0)+j)=*(*(self_priv->interval_ascended_order_index_array+0)+j+1);
           *(*(self_priv->interval_ascended_order_index_array+0)+j+1)=temp_index_0;     
       }

      if(ir_2 > ir_3 )   /* downward intervals: also from small to large */
       {
           temp_index_1=*(*(self_priv->interval_ascended_order_index_array+1)+j);
           *(*(self_priv->interval_ascended_order_index_array+1)+j)=*(*(self_priv->interval_ascended_order_index_array+1)+j+1);
           *(*(self_priv->interval_ascended_order_index_array+1)+j+1)=temp_index_1;     
       }

         
   }
}


for (guint i=0;i< number_of_main_intervals+number_of_extended_intervals;i++)
{
guint index=*(*(self_priv->interval_ascended_order_index_array+1)+i);
g_debug("*(*(self_priv->interval_ascended_order_index_array+1)+%d): %d",i,*(*(self_priv->interval_ascended_order_index_array+1)+i));
g_debug("*(*(self_priv->transposed_interval_array+1)+%d): %f",index,*(*(self_priv->transposed_interval_array+1)+index));
}


 

g_debug("******************************************");  

 









/*g_print("before g_list_store_append\n");  
g_list_store_append (
  list_store,
  g_list_1
);
g_print("after g_list_store_append\n");
g_list_store_append (
  list_store,
  g_list_2
);*/



g_debug("g_list_length (g_list_1): %d\tg_list_length (g_list_2): %d",g_list_length (g_list_1),g_list_length (g_list_2));

self_priv->name_list_1=g_list_1;
self_priv->name_list_2=g_list_2;
g_debug("this is calculate_intervals(TuningObject *tuning_object, GError **error) ends");
  g_free (tuning_object_name);
  return TRUE;
}


/* ---------- creating and freeing ---------- */

static void
tuning_object_finalize (GObject *object)
{
  TuningObjectPrivate *priv = PRIV (TUNING_OBJECT (object));

  g_free (priv->tuning_name);
  tuning_object_clear_results (priv);

  G_OBJECT_CLASS (tuning_object_parent_class)->finalize (object);
}

static void
tuning_object_class_init (TuningObjectClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  const GParamFlags flags = G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS;

  object_class->set_property = tuning_object_set_property;
  object_class->get_property = tuning_object_get_property;
  object_class->finalize     = tuning_object_finalize;

  klass->calculate_intervals = tuning_object_real_calculate_intervals;

  /* G_MINDOUBLE is the smallest positive number, so these values must be > 0 */
  properties[PROP_TUNING_NAME] =
    g_param_spec_string ("tuning-name", NULL, NULL,
                         NULL, flags);
  properties[PROP_FUNDAMENTAL_FREQUENCY] =
    g_param_spec_double ("fundamental-frequency", NULL, NULL,
                         G_MINDOUBLE, G_MAXDOUBLE, DEFAULT_FUNDAMENTAL_FREQUENCY, flags);
  properties[PROP_GENERATIVE_INTERVAL] =
    g_param_spec_double ("generative-interval", NULL, NULL,
                         G_MINDOUBLE, G_MAXDOUBLE, DEFAULT_GENERATIVE_INTERVAL, flags);
  properties[PROP_NUMBER_OF_MAIN_INTERVALS] =
    g_param_spec_uint ("number-of-main-intervals", NULL, NULL,
                       1, G_MAXUINT, DEFAULT_NUMBER_OF_MAIN_INTERVALS, flags);
  properties[PROP_NUMBER_OF_EXTENDED_INTERVALS] =
    g_param_spec_uint ("number-of-extended-intervals", NULL, NULL,
                       0, G_MAXUINT, DEFAULT_NUMBER_OF_EXTENDED_INTERVALS, flags);
  properties[PROP_TOTAL_CENT] =
    g_param_spec_double ("total-cent", NULL, NULL,
                         G_MINDOUBLE, G_MAXDOUBLE, DEFAULT_TOTAL_CENT, flags);
  properties[PROP_UPPER_LIMIT] =
    g_param_spec_double ("interval-size-convention-upper-limit", NULL, NULL,
                         G_MINDOUBLE, G_MAXDOUBLE, DEFAULT_UPPER_LIMIT, flags);
  properties[PROP_LOWER_LIMIT] =
    g_param_spec_double ("interval-size-convention-lower-limit", NULL, NULL,
                         G_MINDOUBLE, G_MAXDOUBLE, DEFAULT_LOWER_LIMIT, flags);
  properties[PROP_UPPER_LIMIT_IS_SET] =
    g_param_spec_boolean ("interval-size-convention-upper-limit-is-set", NULL, NULL,
                          FALSE, flags);
  properties[PROP_LOWER_LIMIT_IS_SET] =
    g_param_spec_boolean ("interval-size-convention-lower-limit-is-set", NULL, NULL,
                          FALSE, flags);

  /* results of the calculation: other files can read them, but not set them */
  const GParamFlags read_only = G_PARAM_READABLE | G_PARAM_STATIC_STRINGS;

  properties[PROP_INTERVAL_ARRAY] =
    g_param_spec_pointer ("interval-array", NULL, NULL, read_only);
  properties[PROP_INTERVAL_SIZE_IN_CENTS_ARRAY] =
    g_param_spec_pointer ("interval-size-in-cents-array", NULL, NULL, read_only);
  properties[PROP_TRANSPOSED_INTERVAL_ARRAY] =
    g_param_spec_pointer ("transposed-interval-array", NULL, NULL, read_only);
  properties[PROP_TRANSPOSED_INTERVAL_SIZE_IN_CENTS_ARRAY] =
    g_param_spec_pointer ("transposed-interval-size-in-cents-array", NULL, NULL, read_only);
  properties[PROP_INTERVAL_ASCENDED_ORDER_INDEX_ARRAY] =
    g_param_spec_pointer ("interval-ascended-order-index-array", NULL, NULL, read_only);
  properties[PROP_NAME_LIST_1] =
    g_param_spec_pointer ("name-list-1", NULL, NULL, read_only);
  properties[PROP_NAME_LIST_2] =
    g_param_spec_pointer ("name-list-2", NULL, NULL, read_only);

  g_object_class_install_properties (object_class, N_PROPS, properties);
}

static void
tuning_object_init (TuningObject *self)
{
  TuningObjectPrivate *priv = PRIV (self);

  /* fields that are not listed here start as 0 / NULL / FALSE */
  priv->fundamental_frequency                = DEFAULT_FUNDAMENTAL_FREQUENCY;
  priv->generative_interval                  = DEFAULT_GENERATIVE_INTERVAL;
  priv->number_of_main_intervals             = DEFAULT_NUMBER_OF_MAIN_INTERVALS;
  priv->number_of_extended_intervals         = DEFAULT_NUMBER_OF_EXTENDED_INTERVALS;
  priv->total_cent                           = DEFAULT_TOTAL_CENT;
  priv->interval_size_convention_upper_limit = DEFAULT_UPPER_LIMIT;
  priv->interval_size_convention_lower_limit = DEFAULT_LOWER_LIMIT;
}


/* ---------- public functions ---------- */

TuningObject *
tuning_object_new (void)
{
  return g_object_new (TUNING_OBJECT_TYPE, NULL);
}

/* The configuration must come from tuning_config_load(), which checks that
 * every array has one value per tuning. */
TuningObject *
tuning_object_new_from_config (const TuningConfig *config,
                               guint               index)
{
  g_return_val_if_fail (config != NULL, NULL);
  g_return_val_if_fail (index < config->number_of_tuning, NULL);

  guint64 main_intervals     = g_array_index (config->number_of_main_intervals, guint64, index);
  guint64 extended_intervals = g_array_index (config->number_of_extended_intervals, guint64, index);

  TuningObject *self =
         g_object_new (TUNING_OBJECT_TYPE,
                       "tuning-name",
                       (const gchar *) g_ptr_array_index (config->tuning_name, index),
                       "fundamental-frequency",
                       g_array_index (config->fundamental_frequency, gdouble, index),
                       "generative-interval",
                       g_array_index (config->generative_interval, gdouble, index),
                       "number-of-main-intervals",
                       (guint) MIN (main_intervals, G_MAXUINT),
                       "number-of-extended-intervals",
                       (guint) MIN (extended_intervals, G_MAXUINT),
                       "total-cent",
                       g_array_index (config->total_cent, gdouble, index),
                       NULL);

  /* 0 means that the limit is not set (null in the file) */
  gdouble upper = g_array_index (config->interval_size_convention_upper_limit, gdouble, index);
  gdouble lower = g_array_index (config->interval_size_convention_lower_limit, gdouble, index);

  if (upper > 0.0)
    g_object_set (self, "interval-size-convention-upper-limit", upper,
                  "interval-size-convention-upper-limit-is-set", TRUE, NULL);
  if (lower > 0.0)
    g_object_set (self, "interval-size-convention-lower-limit", lower,
                  "interval-size-convention-lower-limit-is-set", TRUE, NULL);

  return self;
}

gboolean
tuning_object_calculate_intervals (TuningObject  *self,
                                   GError       **error)
{
  g_return_val_if_fail (TUNING_IS_OBJECT (self), FALSE);
  g_return_val_if_fail (error == NULL || *error == NULL, FALSE);

  return TUNING_OBJECT_GET_CLASS (self)->calculate_intervals (self, error);
}


/* Prints one row of the results in sorted order: row 0 = upward, row 1 = downward. */
static void
print_row (TuningObjectPrivate *priv, guint row, const gchar *title)
{
  /* the name lists hold upward 0, downward 0, upward 1, downward 1, ... */
  guint size = g_list_length (priv->name_list_1) / 2;

  g_print ("  %s\n", title);
  g_print ("    %-14s %-16s %14s %12s %10s\n",
           "name", "steps", "interval", "transposed", "cents");

  for (guint i = 0; i < size; i++)
    {
      guint    index  = priv->interval_ascended_order_index_array[row][i];
      GString *name_1 = g_list_nth_data (priv->name_list_1, 2 * index + row);
      GString *name_2 = g_list_nth_data (priv->name_list_2, 2 * index + row);

      g_print ("    %-14s %-16s %14.6f %12.6f %10.2f\n",
               name_1->str, name_2->str,
               priv->interval_array[row][index],
               priv->transposed_interval_array[row][index],
               priv->transposed_interval_size_in_cents_array[row][index]);
    }
}

/* Prints the results of the last calculation to the terminal. */
void
tuning_object_print_intervals (TuningObject *self)
{
  g_return_if_fail (TUNING_IS_OBJECT (self));

  TuningObjectPrivate *priv = PRIV (self);

  if (priv->name_list_1 == NULL)
    {
      g_print ("  no intervals calculated\n");
      return;
    }
  print_row (priv, 0, "Upward intervals");
  print_row (priv, 1, "Downward intervals");
}


/* ---------- saving ---------- */

/* Adds "text" with quotes; characters that JSON does not allow are escaped. */
static void
append_json_string (GString *json, const gchar *text)
{
  g_string_append_c (json, '"');
  for (const gchar *c = text != NULL ? text : ""; *c != '\0'; c++)
    {
      if (*c == '"' || *c == '\\')
        g_string_append_printf (json, "\\%c", *c);
      else if ((guchar) *c < 0x20)
        g_string_append_printf (json, "\\u%04x", (guint) (guchar) *c);
      else
        g_string_append_c (json, *c);
    }
  g_string_append_c (json, '"');
}

/* Adds one line with a decimal number, or null if it is not set. The full precision is
 * kept, always with a dot. */
static void
append_json_double (GString *json, const gchar *key, gdouble number, gboolean is_set, const gchar *end)
{
  gchar buffer[G_ASCII_DTOSTR_BUF_SIZE];

  g_string_append_printf (json, "  \"%s\" : [%s]%s\n", key,
                          is_set ? g_ascii_dtostr (buffer, sizeof (buffer), number) : "null", end);
}

gchar *
tuning_object_to_json (TuningObject *self)
{
  g_return_val_if_fail (TUNING_IS_OBJECT (self), NULL);

  TuningObjectPrivate *priv = PRIV (self);
  GString *json = g_string_new ("{\n  \"tuning-name\" : [");

  append_json_string (json, priv->tuning_name);
  g_string_append (json, "],\n  \"interface-is-active\" : 1,\n  \"number-of-tuning\" : 1,\n");
  append_json_double (json, "fundamental-frequency", priv->fundamental_frequency, TRUE, ",");
  append_json_double (json, "generative-interval", priv->generative_interval, TRUE, ",");
  g_string_append_printf (json, "  \"number-of-main-intervals\" : [%u],\n", priv->number_of_main_intervals);
  g_string_append_printf (json, "  \"number-of-extended-intervals\" : [%u],\n", priv->number_of_extended_intervals);
  append_json_double (json, "total-cent", priv->total_cent, TRUE, ",");
  append_json_double (json, "interval-size-convention-upper-limit", priv->interval_size_convention_upper_limit,
                      priv->interval_size_convention_upper_limit_is_set, ",");
  append_json_double (json, "interval-size-convention-lower-limit", priv->interval_size_convention_lower_limit,
                      priv->interval_size_convention_lower_limit_is_set, "");
  g_string_append (json, "}\n");

  return g_string_free (json, FALSE);
}


/* ---------- getters ---------- */

const gchar *
tuning_object_get_tuning_name (TuningObject *self)
{
  g_return_val_if_fail (TUNING_IS_OBJECT (self), NULL);
  return PRIV (self)->tuning_name;
}

gdouble
tuning_object_get_fundamental_frequency (TuningObject *self)
{
  g_return_val_if_fail (TUNING_IS_OBJECT (self), 0.0);
  return PRIV (self)->fundamental_frequency;
}

gdouble
tuning_object_get_generative_interval (TuningObject *self)
{
  g_return_val_if_fail (TUNING_IS_OBJECT (self), 0.0);
  return PRIV (self)->generative_interval;
}

guint
tuning_object_get_number_of_main_intervals (TuningObject *self)
{
  g_return_val_if_fail (TUNING_IS_OBJECT (self), 0);
  return PRIV (self)->number_of_main_intervals;
}

guint
tuning_object_get_number_of_extended_intervals (TuningObject *self)
{
  g_return_val_if_fail (TUNING_IS_OBJECT (self), 0);
  return PRIV (self)->number_of_extended_intervals;
}

gdouble
tuning_object_get_total_cent (TuningObject *self)
{
  g_return_val_if_fail (TUNING_IS_OBJECT (self), 0.0);
  return PRIV (self)->total_cent;
}

gdouble
tuning_object_get_interval_size_convention_upper_limit (TuningObject *self)
{
  g_return_val_if_fail (TUNING_IS_OBJECT (self), 0.0);
  return PRIV (self)->interval_size_convention_upper_limit;
}

gdouble
tuning_object_get_interval_size_convention_lower_limit (TuningObject *self)
{
  g_return_val_if_fail (TUNING_IS_OBJECT (self), 0.0);
  return PRIV (self)->interval_size_convention_lower_limit;
}