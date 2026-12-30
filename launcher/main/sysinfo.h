#pragma once

// The System page: memory, card, chip, radio and app sizes. Returns when the user leaves it.
// controls is called for A and shows the page's settings.
void sysinfo_run(void (*controls)(void));
