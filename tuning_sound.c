#include <math.h>
#include <string.h>
#include <gio/gio.h>
#include "miniaudio.h"
#include "tuning_sound.h"

#define FADE_TIME   0.03       /* seconds: how long a tone needs from silent to its full volume */
#define GLIDE_TIME  0.02       /* seconds: how fast a tone glides to a new frequency */
#define STOP_DELAY  500        /* milliseconds: the sound card is stopped so long after the last tone */

/* What the window wants to hear */
typedef struct
{
  TuningTone tones[TUNING_SOUND_MAX_TONES];
  guint      n_tones;
  gdouble    volume;
  gboolean   overtones;
} Wanted;

/* One tone that sounds now. Only the sound thread uses it. */
typedef struct
{
  guint      id;
  gdouble    phase;            /* the place in the wave: 0 ... 1 */
  gdouble    frequency;        /* now */
  gdouble    target_frequency; /* the tone glides to this frequency */
  gdouble    gain;             /* the volume now */
  gdouble    target_gain;      /* 0: the tone is ending */
} Voice;

struct _TuningSound
{
  ma_device  device;
  guint      stop_timeout;

  /* miniaudio calculates the samples in its own thread. "wanted" is the only thing that both threads
   * use, and it is protected by the mutex. */
  GMutex     mutex;
  Wanted     wanted;

  /* only used by the sound thread */
  Wanted     current;          /* its own copy of "wanted" */
  Voice      voices[TUNING_SOUND_MAX_TONES * 2];      /* new tones and tones that are ending */
};


/* ---------- the sound thread ---------- */

/* Gives every wanted tone a voice; all other voices end. */
static void
update_voices (TuningSound *self)
{
  /* the sum of all tones must not be louder than 1; one tone alone is as loud as each of two tones */
  const gdouble gain = 0.9 * self->current.volume / MAX (self->current.n_tones, 2);

  for (guint v = 0; v < G_N_ELEMENTS (self->voices); v++)
    self->voices[v].target_gain = 0.0;

  for (guint t = 0; t < self->current.n_tones; t++)
    {
      const TuningTone *tone = &self->current.tones[t];
      Voice *voice = NULL;

      /* the voice that already plays this tone, or a silent one */
      for (guint v = 0; v < G_N_ELEMENTS (self->voices); v++)
        {
          Voice *candidate = &self->voices[v];

          if (candidate->gain > 0.0 && candidate->id == tone->id)
            {
              voice = candidate;
              break;
            }
          if (voice == NULL && candidate->gain <= 0.0 && candidate->target_gain <= 0.0)
            voice = candidate;
        }

      if (voice == NULL)      /* all voices are still ending: the next call tries it again */
        continue;

      if (voice->gain <= 0.0)      /* a new tone */
        {
          voice->id = tone->id;
          voice->phase = 0.0;
          voice->frequency = tone->frequency;
        }
      voice->target_frequency = tone->frequency;
      voice->target_gain = gain;
    }
}

/* The wave at the place "phase". With overtones, overtone number k has the volume 1 / k. */
static gdouble
get_wave (gdouble phase, guint n_partials)
{
  gdouble sum = 0.0;

  for (guint k = 1; k <= n_partials; k++)
    sum += sin (2.0 * G_PI * k * phase) / k;
  return n_partials > 1 ? sum / 1.9 : sum;      /* the highest value of the sum is about 1.85 */
}

/* Calculates the next samples: "n_frames" values, one after another. */
static void
render (TuningSound *self, gfloat *samples, guint n_frames, gdouble sample_rate)
{
  /* the sound thread must never wait: if the window is just writing, it takes the new values next time */
  if (g_mutex_trylock (&self->mutex))
    {
      self->current = self->wanted;
      g_mutex_unlock (&self->mutex);
    }
  update_voices (self);
  memset (samples, 0, n_frames * sizeof (gfloat));

  const gdouble fade_step = 0.45 / (FADE_TIME * sample_rate);
  const gdouble glide = 1.0 - exp (-1.0 / (GLIDE_TIME * sample_rate));

  for (guint v = 0; v < G_N_ELEMENTS (self->voices); v++)
    {
      Voice *voice = &self->voices[v];
      guint n_partials = 1;

      if (voice->gain <= 0.0 && voice->target_gain <= 0.0)
        continue;

      /* overtones above the half of the sample rate would sound as wrong, lower tones */
      if (self->current.overtones)
        while (n_partials < TUNING_SOUND_N_PARTIALS
               && (n_partials + 1) * MAX (voice->frequency, voice->target_frequency) < 0.45 * sample_rate)
          n_partials++;

      for (guint n = 0; n < n_frames; n++)
        {
          voice->gain += CLAMP (voice->target_gain - voice->gain, -fade_step, fade_step);
          voice->frequency += (voice->target_frequency - voice->frequency) * glide;
          samples[n] += (gfloat) (voice->gain * get_wave (voice->phase, n_partials));

          voice->phase += voice->frequency / sample_rate;
          voice->phase -= floor (voice->phase);
        }
    }
}

/* miniaudio calls this function whenever the sound card needs new samples. */
static void
on_data (ma_device *device, void *output, const void *input G_GNUC_UNUSED, ma_uint32 n_frames)
{
  render (device->pUserData, output, n_frames, device->sampleRate);
}


/* ---------- the window thread ---------- */

TuningSound *
tuning_sound_new (GError **error)
{
  TuningSound *self = g_new0 (TuningSound, 1);
  ma_device_config config = ma_device_config_init (ma_device_type_playback);

  g_mutex_init (&self->mutex);
  self->wanted.volume = 0.5;

  config.playback.format   = ma_format_f32;
  config.playback.channels = 1;            /* miniaudio copies it to the left and the right side */
  config.dataCallback      = on_data;
  config.pUserData         = self;

  ma_result result = ma_device_init (NULL, &config, &self->device);

  /* without a sound card, miniaudio takes a "null" device that plays nothing */
  if (result == MA_SUCCESS && self->device.pContext->backend == ma_backend_null)
    {
      ma_device_uninit (&self->device);
      result = MA_NO_DEVICE;
    }

  if (result != MA_SUCCESS)
    {
      g_set_error (error, G_IO_ERROR, G_IO_ERROR_FAILED, "No sound: %s", ma_result_description (result));
      g_mutex_clear (&self->mutex);
      g_free (self);
      return NULL;
    }
  return self;
}

void
tuning_sound_free (TuningSound *self)
{
  if (self == NULL)
    return;

  g_clear_handle_id (&self->stop_timeout, g_source_remove);
  ma_device_uninit (&self->device);      /* waits until the sound thread has ended */
  g_mutex_clear (&self->mutex);
  g_free (self);
}

/* The last tone has ended: the sound card has nothing to do. */
static gboolean
on_stop_timeout (gpointer data)
{
  TuningSound *self = data;

  self->stop_timeout = 0;
  ma_device_stop (&self->device);
  return G_SOURCE_REMOVE;
}

void
tuning_sound_set_tones (TuningSound *self, const TuningTone *tones, guint n_tones)
{
  n_tones = MIN (n_tones, TUNING_SOUND_MAX_TONES);

  g_mutex_lock (&self->mutex);
  for (guint n = 0; n < n_tones; n++)
    self->wanted.tones[n] = tones[n];
  self->wanted.n_tones = n_tones;
  g_mutex_unlock (&self->mutex);

  if (n_tones > 0)
    {
      g_clear_handle_id (&self->stop_timeout, g_source_remove);
      if (!ma_device_is_started (&self->device) && ma_device_start (&self->device) != MA_SUCCESS)
        g_warning ("The sound card cannot be started.");
    }
  else if (self->stop_timeout == 0 && ma_device_is_started (&self->device))
    self->stop_timeout = g_timeout_add (STOP_DELAY, on_stop_timeout, self);
}

void
tuning_sound_set_volume (TuningSound *self, gdouble volume)
{
  g_mutex_lock (&self->mutex);
  self->wanted.volume = CLAMP (volume, 0.0, 1.0);
  g_mutex_unlock (&self->mutex);
}

void
tuning_sound_set_overtones (TuningSound *self, gboolean overtones)
{
  g_mutex_lock (&self->mutex);
  self->wanted.overtones = overtones;
  g_mutex_unlock (&self->mutex);
}
