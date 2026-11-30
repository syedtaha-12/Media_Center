#include <stdio.h>
#include "GLCD.h"
#include "KBD.h"
#include "images.h"
#include "gallery.h"

#define FONT  1                    /* 16x24 font: 20 chars per line */
#define NUM_PICS 3

typedef struct {
  const char    *name;
  unsigned int   w, h;
  unsigned char *data;
} Picture;

static const Picture pics[NUM_PICS] = {
  { "Ronaldo",  RONALDO_WIDTH,  RONALDO_HEIGHT,  RONALDO_PIXEL_DATA  },
  { "Batman",   BATMAN_WIDTH,   BATMAN_HEIGHT,   BATMAN_PIXEL_DATA   },
  { "Samurai",  SAMURAI_WIDTH,  SAMURAI_HEIGHT,  SAMURAI_PIXEL_DATA  }
};

/* Draw picture number n centred above the caption line (the top 216 pixels) */
static void show_pic(int n) {
  char line[21];
  const Picture *p = &pics[n];

  GLCD_Clear(Black);
  GLCD_Bitmap((320 - p->w) / 2, (216 - p->h) / 2, p->w, p->h, p->data);

  sprintf(line, "<  %d/%d %-9s  >", n + 1, NUM_PICS, p->name);
  GLCD_SetBackColor(Black);
  GLCD_SetTextColor(White);
  GLCD_DisplayString(9, 0, FONT, (unsigned char *)line);
}

void Gallery_Run(void) {
  int n = 0;
  uint32_t key;

  show_pic(n);

  while (1) {
    key = KBD_WaitKey();
    if (key == KBD_RIGHT) {
      n = (n + 1) % NUM_PICS;              /* next picture, wraps to first */
      show_pic(n);
    } else if (key == KBD_LEFT) {
      n = (n == 0) ? NUM_PICS - 1 : n - 1; /* previous picture */
      show_pic(n);
    } else if (key == KBD_SELECT) {
      return;                              /* press joystick: back to menu */
    }
  }
}
