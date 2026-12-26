idf_component_register(SRCS "main.c" "catalog.c" "download.c" "files.c" "updater.c" "version.c" "web.c" "wifi.c"
                       INCLUDE_DIRS "."
                       EMBED_TXTFILES "index.html")

# Creates the SPIFFS image with the files of the data folder. "idf.py flash" also writes it
spiffs_create_partition_image(storage ../data FLASH_IN_PROJECT)
