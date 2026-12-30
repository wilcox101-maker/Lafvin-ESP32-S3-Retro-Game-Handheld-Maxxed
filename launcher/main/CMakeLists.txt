set(COMPONENT_SRCDIRS ".")
set(COMPONENT_ADD_INCLUDEDIRS ".")
register_component()
rg_setup_compile_options(-O2 -Wno-error=format -Wno-error=char-subscripts)

# STORETEST=1: extra apps start themselves and the results go to the serial port (store_selftest.c)
if("$ENV{STORETEST}" STREQUAL "1")
    component_compile_options(-DSTORE_SELFTEST)
endif()

# add_custom_command(OUTPUT images.c
#                    COMMAND python ${COMPONENT_DIR}/gen_images.py
#                    VERBATIM)
# add_custom_target(images DEPENDS images.c)
# add_dependencies(${COMPONENT_LIB} images)
