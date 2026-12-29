if("$ENV{RG_PUBLIC_BUILD}" STREQUAL "1")
    # Snes9x may not be combined with the GPL code around it, so a public build has a placeholder in its place
    set(COMPONENT_SRCS "public_build.c")
else()
    set(COMPONENT_SRCDIRS "src")
endif()
set(COMPONENT_ADD_INCLUDEDIRS ".")
set(COMPONENT_REQUIRES "retro-go")
register_component()
rg_setup_compile_options(
    -Wno-unused-function
    -Wno-unused-variable
    -Wno-array-bounds
    -Wno-implicit-fallthrough
    -DRIGHTSHIFT_IS_SAR
    -DFAST_LSB_WORD_ACCESS
    -DNO_ZERO_LUT
    -O2
)
