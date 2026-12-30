# The app chooses its extra letters: set(APP_FONTS digits numbers) before project()
set(fonts fonts/text.fnt fonts/title.fnt fonts/mono.fnt)
foreach(name ${APP_FONTS})
    list(APPEND fonts fonts/${name}.fnt)
endforeach()
if("$ENV{APP_TEST}" STREQUAL "1") # for tools/tests/apps/qemu.sh: keys from a file, pictures as checksums
    set(plat plat_test.c)
else()
    set(plat plat_kit.c)
endif()
idf_component_register(
    SRCS ui.c card.c ${plat}
    INCLUDE_DIRS include
    REQUIRES kit
    PRIV_REQUIRES esp_driver_ledc esp_rom esp_timer fatfs heap vfs
    EMBED_FILES ${fonts})
if("$ENV{APP_TEST}" STREQUAL "1")
    target_compile_definitions(${COMPONENT_LIB} PUBLIC APP_TEST=1)
endif()
