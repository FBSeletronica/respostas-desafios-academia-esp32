#ifndef VERSION_H
#define VERSION_H

#include "esp_err.h"

#define VERSION_SIZE 32     // Same size used by ESP-IDF

/* Version of the running firmware, set by PROJECT_VER in CMakeLists.txt */
const char *version_running(void);

/* Compares the running version with the one saved in the NVS. Call it once, in the start */
void version_check(void);

/* Tells the bootloader that this firmware works and saves its version in the NVS.
 * Without this call, the next restart goes back to the previous firmware.
 */
void version_confirm(void);

/* Saves the version that will run after the restart, to know if the update worked */
esp_err_t version_expect(const char *version);

/* Text for the user. Example: "Updated to v1.1.0 (it was v1.0.0)" */
const char *version_message(void);

#endif // VERSION_H
