#pragma once
// Runs Tyrian with the data files next to app->romPath (tyrian.hdt). Never returns.
void tyrian_main(void);
// The other path: Doom was started, so hand Tyrian's variables to the heap. Call it once.
void tyr_release_memory(void);
