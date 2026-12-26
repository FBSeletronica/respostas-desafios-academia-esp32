idf_component_register(SRCS "main.c" "light.c" "notifier.c" "provisioning.c" "screen.c" "settings.c" "sound.c"
                       INCLUDE_DIRS "."
                       EMBED_TXTFILES "index.html")

# Creates the SPIFFS image with the files of the data folder. "idf.py flash" also writes it
spiffs_create_partition_image(storage ../data FLASH_IN_PROJECT)
