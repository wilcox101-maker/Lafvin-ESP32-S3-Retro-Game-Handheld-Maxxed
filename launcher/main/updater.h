#include <stdbool.h>

void updater_show_dialog(void);
// Installing a firmware image that is already on the card (no network needed)
bool updater_can_install(void);
// downloaded: such a file must be signed, and is deleted if it isn't or is damaged
void updater_install_image(const char *path, bool downloaded);
void updater_pick_image(void);
