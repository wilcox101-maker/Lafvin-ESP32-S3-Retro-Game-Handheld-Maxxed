# Shared by the app, the core and xjit, so that their memory layouts always agree.
# GBAJIT=0 in the environment builds the interpreter alone (a fallback for testing).
if(IDF_TARGET STREQUAL "esp32s3" AND NOT "$ENV{GBAJIT}" STREQUAL "0")
    set(GBSP_CORE "s3")
else()
    set(GBSP_CORE "orig")
endif()
