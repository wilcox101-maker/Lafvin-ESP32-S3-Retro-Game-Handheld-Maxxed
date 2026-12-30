idf_component_register(SRCS main.c buttons.c facts.c REQUIRES kit
    PRIV_REQUIRES app_update esp_driver_rmt esp_driver_tsens esp_event esp_partition esp_psram esp_timer esp_wifi fatfs heap sdmmc spi_flash)
if("$ENV{KIT_CRASH}" STREQUAL "1")
    target_compile_definitions(${COMPONENT_LIB} PRIVATE KIT_CRASH=1)
endif()
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-format-truncation) # lines are cut at the screen's edge on purpose
