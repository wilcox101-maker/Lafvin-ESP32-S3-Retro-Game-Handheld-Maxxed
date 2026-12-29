/*
 *  sysconfig.h - build settings (takes the place of the file autoconf writes for the PC version)
 */

#ifndef SYSCONFIG_H
#define SYSCONFIG_H

#define HAVE_SDL 0
#undef HAVE_GTK

#define FRODO_BUILTIN_ROMS 0		// Commodore's ROMs are not part of this program
#ifndef FRODO_SAMPLE_FREQ
#define FRODO_SAMPLE_FREQ 32000
#endif

#endif // ndef SYSCONFIG_H
