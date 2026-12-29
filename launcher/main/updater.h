#include <stdbool.h>

void updater_show_dialog(void);
// Installing a firmware image that is already on the card (no network needed)
bool updater_can_install(void);
void updater_install_image(const char *path);
void updater_pick_image(void);
