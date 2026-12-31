#ifndef TUNING_SOUND_H
#define TUNING_SOUND_H

/* Plays several tones at the same time with miniaudio. This file knows nothing about tunings and
 * windows: it only gets a list of frequencies.
 *
 * Every tone has an id. If tuning_sound_set_tones() is called again with the same id and another
 * frequency, the tone glides softly to the new frequency. New tones start softly and old tones end
 * softly, so there are no clicks. */

#include <glib.h>

G_BEGIN_DECLS

#define TUNING_SOUND_MAX_TONES 16

typedef struct _TuningSound TuningSound;

typedef struct
{
  guint   id;
  gdouble frequency;      /* in Hz */
} TuningTone;

/* Opens the sound card. Returns NULL and sets "error" if that is not possible. */
TuningSound *tuning_sound_new           (GError          **error);
void         tuning_sound_free          (TuningSound      *self);

/* From now on, exactly these tones are played; 0 tones: silence. */
void         tuning_sound_set_tones     (TuningSound      *self,
                                         const TuningTone *tones,
                                         guint             n_tones);

/* 0.0 (silent) ... 1.0 (loud) */
void         tuning_sound_set_volume    (TuningSound      *self,
                                         gdouble           volume);

/* TRUE: every tone also has the overtones 2, 3 ... 8 times the frequency, as a real string.
 * Then beats can also be heard for e.g. a fifth: 3 * the lower and 2 * the higher tone. */
void         tuning_sound_set_overtones (TuningSound      *self,
                                         gboolean          overtones);

/* How many overtones there are, with the tone itself */
#define TUNING_SOUND_N_PARTIALS 8

G_END_DECLS

#endif /* TUNING_SOUND_H */
