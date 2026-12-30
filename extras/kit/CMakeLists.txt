idf_component_register(
    SRCS kit_boot.c kit_buttons.c kit_screen.c kit_sound.c
    INCLUDE_DIRS include
    PRIV_REQUIRES app_update esp_driver_gpio esp_driver_i2s esp_driver_sdspi esp_driver_spi esp_lcd esp_partition fatfs sdmmc wear_levelling)
if(NOT KIT_APP_ID)
    set(KIT_APP_ID ${CMAKE_PROJECT_NAME}) # the project's name is the app's id in the store
endif()
target_compile_definitions(${COMPONENT_LIB} PRIVATE KIT_APP_ID="${KIT_APP_ID}")
# app_main() is in here, and the check for the launcher must be kept although nothing calls it
target_link_libraries(${COMPONENT_LIB} INTERFACE "-u app_main" "-u kit_desc")
if("$ENV{KIT_QEMU}" STREQUAL "1") # for tools/lafvin/store_qemu.sh: no screen, sound, buttons or card
    target_compile_definitions(${COMPONENT_LIB} PUBLIC KIT_QEMU=1)
endif()
