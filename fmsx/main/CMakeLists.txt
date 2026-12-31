if("$ENV{MSX_OLD_CORE}" STREQUAL "1")
    set(COMPONENT_SRCS "main_fmsx.c")
else()
    set(COMPONENT_SRCS "main.c" "main_zx.c" "main_vic20.c" "../../retro-core/main/frame_skip.c")
endif()
set(COMPONENT_ADD_INCLUDEDIRS "." "../../retro-core/main")
register_component()
rg_setup_compile_options(-O2)
# MSXTEST=1: buttons come from a list and the serial port reports, see msx_selftest.h
if("$ENV{MSXTEST}" STREQUAL "1")
    component_compile_options(-DMSXTEST=1)
endif()
if("$ENV{ZXTEST}" STREQUAL "1") # The same for the Spectrum, see zx_selftest.h
    component_compile_options(-DZXTEST=1)
endif()
if("$ENV{VICTEST}" STREQUAL "1") # And for the VIC-20, see vic20_selftest.h
    component_compile_options(-DVICTEST=1)
endif()
