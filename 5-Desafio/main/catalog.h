#ifndef CATALOG_H
#define CATALOG_H

#include <stdbool.h>
#include "esp_err.h"
#include "version.h"

#define CATALOG_MAX     30

typedef enum {
    UPDATE_FIRMWARE,        // Full firmware
    UPDATE_DELTA,           // Only the difference from another version
    UPDATE_FILES,           // SPIFFS partition
} update_type_t;

typedef struct {
    update_type_t type;
    char version[VERSION_SIZE];
    char from[VERSION_SIZE];    // Delta: version that must be running
    char file[96];
    char sha256[65];            // Files: SHA-256 of the image, in hexadecimal
} update_t;

/* Downloads catalog.json from the update server. Returns the number of updates, or -1 */
int catalog_download(void);

/* Update of the last download. Returns NULL if it does not exist */
const update_t *catalog_get(int index);

const char *catalog_type_name(update_type_t type);

/* A delta can only be installed over the version it was created from */
bool catalog_can_install(const update_t *update);

#endif // CATALOG_H
