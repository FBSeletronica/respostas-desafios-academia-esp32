#ifndef FILES_H
#define FILES_H

#include <stddef.h>
#include "esp_err.h"
#include "esp_partition.h"

#define FILES_MOUNT_POINT   "/storage"
#define FILES_CHANGELOG     FILES_MOUNT_POINT "/changelog.txt"

esp_err_t files_mount(void);
void files_unmount(void);

/* SPIFFS partition */
const esp_partition_t *files_partition(void);

/* Version of the files, from version.txt. It is "none" if the partition is damaged */
void files_get_version(char *version, size_t size);

#endif // FILES_H
