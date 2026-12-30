set(COMPONENT_SRCDIRS ".")
set(COMPONENT_ADD_INCLUDEDIRS ".")
register_component()
rg_setup_compile_options(-O2 -Wno-error=format -Wno-error=char-subscripts)

# USB drive mode answers for the card itself (usbdrive.c)
if("${IDF_TARGET}" STREQUAL "esp32s3")
    target_link_options(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=tud_msc_read10_cb" "-Wl,--wrap=tud_msc_write10_cb")
endif()

# STORETEST=1: extra apps start themselves and the results go to the serial port (store_selftest.c)
if("$ENV{STORETEST}" STREQUAL "1")
    set(STORE_MEMORY "$ENV{STORE_FREE_KB}+0" "$ENV{STORE_LARGEST_KB}+0") # an empty one becomes 0
    list(GET STORE_MEMORY 0 STORE_FREE)
    list(GET STORE_MEMORY 1 STORE_LARGEST)
    component_compile_options(-DSTORE_SELFTEST "-DSTORE_FREE_KB=(${STORE_FREE})" "-DSTORE_LARGEST_KB=(${STORE_LARGEST})")
endif()

# add_custom_command(OUTPUT images.c
#                    COMMAND python ${COMPONENT_DIR}/gen_images.py
#                    VERBATIM)
# add_custom_target(images DEPENDS images.c)
# add_dependencies(${COMPONENT_LIB} images)
