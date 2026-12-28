#include <stdbool.h>

// True when this build and this board can present the storage card to a PC over USB
bool usbdrive_available(void);
// Hands the card to the PC until the user leaves, then restarts. Returns only if it could not start.
void usbdrive_run(void);
