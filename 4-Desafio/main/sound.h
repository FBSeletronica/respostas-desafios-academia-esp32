#ifndef SOUND_H
#define SOUND_H

#include "esp_err.h"

/* Plays the .wav file of the SPIFFS partition and returns when it ends.
 * Accepts PCM of 8 or 16 bits. In stereo files, only the left channel is used.
 */
esp_err_t sound_play(void);

#endif // SOUND_H
