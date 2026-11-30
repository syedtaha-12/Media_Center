#include <LPC17xx.h>
#include "GLCD.h"
#include "LED.h"
#include "KBD.h"
#include "gallery.h"
#include "mp3.h"
#include "snake.h"

#define MENU_ITEMS 3
#define FONT       1          /* 16x24 font: 20 chars wide, 10 lines */

static const char *menu[MENU_ITEMS] = {
  " 1. Photo Gallery   ",
  " 2. MP3 Player      ",
  " 3. Game            "
};

/* Draw the main menu with the selected row highlighted */
static void draw_menu(int sel) {
  int i;

  GLCD_SetBackColor(Blue);
  GLCD_SetTextColor(White);
  GLCD_DisplayString(0, 0, FONT, (unsigned char *)"    Media Center    ");

  for (i = 0; i < MENU_ITEMS; i++) {
    if (i == sel) {
      GLCD_SetBackColor(Blue);
      GLCD_SetTextColor(Yellow);
    } else {
      GLCD_SetBackColor(White);
      GLCD_SetTextColor(Black);
    }
    GLCD_DisplayString(2 + i, 0, FONT, (unsigned char *)menu[i]);
  }

  GLCD_SetBackColor(White);
  GLCD_SetTextColor(DarkGrey);
  GLCD_DisplayString(8, 0, FONT, (unsigned char *)" Up/Down: move      ");
  GLCD_DisplayString(9, 0, FONT, (unsigned char *)" Press/Right: open  ");

  LED_Out(1 << sel);               /* LED shows which option is selected */
}

int main(void) {
  int sel = 0;
  uint32_t key;

  /* SystemInit() already runs in startup_LPC17xx.s before main() */
  LED_Init();
  KBD_Init();
  GLCD_Init();
  GLCD_Clear(White);

  draw_menu(sel);

  while (1) {
    key = KBD_WaitKey();

    if (key == KBD_UP) {
      sel = (sel == 0) ? MENU_ITEMS - 1 : sel - 1;
      draw_menu(sel);
    } else if (key == KBD_DOWN) {
      sel = (sel + 1) % MENU_ITEMS;
      draw_menu(sel);
    } else if (key == KBD_SELECT || key == KBD_RIGHT) {
      switch (sel) {
        case 0: Gallery_Run(); break;
        case 1: MP3_Run(); break;
        case 2: Snake_Run(); break;
      }
      GLCD_Clear(White);           /* back to the menu */
      draw_menu(sel);
    }
  }
}
