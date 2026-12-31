# This file is injected late into rg_tool.py, you can run arbitrary python code here
# For example override python variables or set environment variables with os.putenv

# Versions count on from the builds before: PROJECT_VER=1.0.20-beta makes remaxxed-1.0.20-beta.img. The kit's update list
# has room for 27 characters of the name. No spaces: GitHub changes them.
PROJECT_NAME = "Retro-Go-ReMaxxed"
IMG_FILE = "remaxxed-{version}.img"

# Espressif chip in the device
IDF_TARGET = "esp32s3"
# .fw file format, if supported by the device
FW_FORMAT = "none"
# Default apps to build when none is specified (comment to build all)
# DEFAULT_APPS = "launcher prboom-go"

# The stock partition sizes come from 4 MB devices. This kit has 16 MB of flash,
# so every app gets room to grow (the launcher carries the USB drive mode here).
PROJECT_APPS['launcher'][2]   = 2 * 1048576
PROJECT_APPS['retro-core'][2] = 2 * 1048576
PROJECT_APPS['prboom-go'][2]  = 2 * 1048576
PROJECT_APPS['gwenesis'][2]   = 2 * 1048576
PROJECT_APPS['fmsx'][2]       = 2 * 1048576

# The updater app installs a firmware image from the card. It goes last so that the launcher
# stays the first app, which is the one the boot loader starts on a freshly flashed kit.
PROJECT_APPS['updater'][2]    = 1 * 1048576

# Apps added later go after the updater, so that the ones above keep their place in flash.
PROJECT_APPS['gbsp'][2]       = 3 * 524288
PROJECT_APPS['quake'][2]      = 3 * 524288
# Kept empty, for apps that a later version may load from the card: a slot added later would need a USB flash.
# The last 64 KB of the flash stay free, because the image ends with a 256 byte footer behind the last slot
# and esptool refuses a file that is larger than the flash.
PROJECT_APPS['extra']         = [0, 16, 1920 * 1024]
DEFAULT_APPS = "launcher retro-core prboom-go gwenesis fmsx updater gbsp quake extra"
BLANK_APPS = ["extra"]

# An image for a public download holds none of the old, non-commercial cores (docs/lafvin/licences.md).
# RG_PUBLIC_BUILD=1 stops the build if a switch asks for one.
if os.getenv("RG_PUBLIC_BUILD") == "1":
    for switch in ("SNES_OLD_CORE", "MSX_OLD_CORE", "SMS_OLD_Z80", "MD_OLD_Z80", "MD_OLD_68K"):
        if os.getenv(switch) == "1":
            raise SystemExit(f"{switch}=1 brings in code that may not be published with this firmware")
