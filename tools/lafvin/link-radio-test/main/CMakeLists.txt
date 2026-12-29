set(LINK ../../../../components/retro-go/libs/link)
idf_component_register(SRCS main.c ${LINK}/rg_linkcore.c ${LINK}/rg_linkble.c
                       INCLUDE_DIRS . ${LINK}
                       REQUIRES bt nvs_flash esp_timer esp_psram)
