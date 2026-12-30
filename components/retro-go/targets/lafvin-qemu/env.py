IDF_TARGET = "esp32s3"
FW_FORMAT = "none"
PROJECT_APPS['gbsp'][2] = 3 * 524288
PROJECT_APPS['prboom-go'][2] = 2 * 1048576  # Doom's app with the C64 in it
PROJECT_APPS['fmsx'][2] = 2 * 1048576
PROJECT_APPS['gwenesis'][2] = 2 * 1048576  # the Mega Drive's app with PICO-8 in it
DEFAULT_APPS = "gbsp"
