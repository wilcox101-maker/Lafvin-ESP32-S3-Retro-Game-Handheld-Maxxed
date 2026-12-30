idf_component_register(SRCS main.c REQUIRES kit PRIV_REQUIRES heap)
if("$ENV{KIT_CRASH}" STREQUAL "1")
    target_compile_definitions(${COMPONENT_LIB} PRIVATE KIT_CRASH=1)
endif()
