# Ultimate Pinball player: needs the ESP32-S3's speed and 8 MB of PSRAM; on other chips the component is empty
if(IDF_TARGET STREQUAL "esp32s3")
    set(COMPONENT_SRCDIRS ".")
    set(COMPONENT_ADD_INCLUDEDIRS ".")
    set(COMPONENT_REQUIRES fatfs)        # x86.c reads and writes its working file through FATFS itself
    register_component()
    rg_setup_compile_options(-O2 -Wno-error -Wno-unused -Wno-sign-compare -ffp-contract=off)
else()
    idf_component_register(INCLUDE_DIRS ".")
endif()
