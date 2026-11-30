/* Placeholder images, used ONLY by the "Laptop Test" build target.
   The free Keil version can't link programs over 32 KB, so this target swaps
   the real img_*.c files for these tiny arrays to check that everything else links.
   Do NOT flash the Laptop Test build: the gallery would show garbage. */
#include "images.h"

const unsigned char ronaldo_pixel_data[2] = {0, 0};
const unsigned char batman_pixel_data[2]  = {0, 0};
const unsigned char samurai_pixel_data[2] = {0, 0};
