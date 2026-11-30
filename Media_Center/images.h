#ifndef IMAGES_H
#define IMAGES_H

/* Gallery images: RGB565 (2 bytes per pixel), flipped vertically.
   Each array is defined ONCE in its img_*.c file; here we only declare it (extern). */

#define RONALDO_WIDTH             (320)
#define RONALDO_HEIGHT            (180)
#define RONALDO_BYTES_PER_PIXEL   (2)
#define RONALDO_PIXEL_DATA        ((unsigned char *) ronaldo_pixel_data)
extern const unsigned char ronaldo_pixel_data[];

#define BATMAN_WIDTH              (320)
#define BATMAN_HEIGHT             (180)
#define BATMAN_BYTES_PER_PIXEL    (2)
#define BATMAN_PIXEL_DATA         ((unsigned char *) batman_pixel_data)
extern const unsigned char batman_pixel_data[];

#define SAMURAI_WIDTH             (320)
#define SAMURAI_HEIGHT            (165)
#define SAMURAI_BYTES_PER_PIXEL   (2)
#define SAMURAI_PIXEL_DATA        ((unsigned char *) samurai_pixel_data)
extern const unsigned char samurai_pixel_data[];

#endif
