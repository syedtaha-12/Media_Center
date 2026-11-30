/*----------------------------------------------------------------------------
 * Snake with Levels
 *   - Joystick steers, press = pause, coloured 10x10 blocks on a grid
 *   - Each food: snake +1 block, score + 10 x level
 *   - Level up every 5 foods (max 3): snake gets faster, level 2 and 3 add obstacles
 *   - SysTick (1 ms) times the moves; only changed blocks are redrawn
 *   - LEDs show the level. Game Over: Press = play again, Left = menu
 *---------------------------------------------------------------------------*/
#include <LPC17xx.h>
#include <stdio.h>
#include <stdlib.h>
#include "GLCD.h"
#include "LED.h"
#include "KBD.h"
#include "snake.h"

extern uint32_t SystemCoreClock;          /* from system_LPC17xx.c */

#define FONT        1                     /* 16x24 font, 20 chars per line */

/* ---- Grid: 32 x 21 cells of 10x10 pixels, under the score bar ---- */
#define CELL        10
#define COLS        32                    /* 32 * 10 = 320 pixels */
#define ROWS        21                    /* 21 * 10 = 210 pixels */
#define GRID_Y      30                    /* grid starts below the score bar */
#define MAX_LEN     ((COLS - 2) * (ROWS - 2))

/* What is in each cell */
#define EMPTY       0
#define WALL        1
#define BODY        2
#define FOOD        3
#define OBSTACLE    4

/* Colours (RGB565) */
#define C_BG        Black
#define C_WALL      DarkGrey
#define C_HEAD      Yellow
#define C_BODY      Green
#define C_FOOD      Red
#define C_OBST      0xFC00               /* orange */

/* Game rules */
#define FOODS_PER_LEVEL  5
#define MAX_LEVEL        3
#define OBST_PER_LEVEL   8               /* new obstacles at level 2 and 3 */

static const uint16_t step_ms[MAX_LEVEL + 1] = { 0, 180, 130, 90 };

/* Directions */
enum { DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT };
static const int8_t dx[4] = {  0, 0, -1, 1 };
static const int8_t dy[4] = { -1, 1,  0, 0 };

/* ---- Game state ---- */
static uint8_t  grid[ROWS][COLS];
static uint8_t  sx[MAX_LEN], sy[MAX_LEN]; /* snake cells, ring buffer */
static uint16_t head, tail, len;          /* indexes into sx/sy        */
static uint8_t  dir, next_dir;
static uint16_t score, foods;
static uint8_t  level;
static uint16_t high_score;               /* best score this session  */

/* ---- 1 ms timer (SysTick) ---- */
static volatile uint32_t ms;

void SysTick_Handler(void) {
  ms++;
}

/* ---- Drawing helpers ---- */

/* Solid rectangle: Bargraph at full value fills the whole box */
static void fill_rect(unsigned int x, unsigned int y, unsigned int w, unsigned int h,
                      unsigned short color) {
  GLCD_SetTextColor(color);
  GLCD_Bargraph(x, y, w, h, 1024);
}

/* Draw one grid cell: a 1-pixel black gap around each block looks nicer */
static void draw_cell(int c, int r, unsigned short color) {
  unsigned int x = c * CELL, y = GRID_Y + r * CELL;

  GLCD_SetBackColor(C_BG);
  fill_rect(x, y, CELL, CELL, C_BG);                /* clear the cell */
  if (color != C_BG) {
    fill_rect(x + 1, y + 1, CELL - 2, CELL - 2, color);
  }
}

static void draw_header(uint8_t paused) {
  char line[24];

  GLCD_SetBackColor(Blue);
  GLCD_SetTextColor(White);
  if (paused) {
    sprintf(line, " PAUSED  press=play ");
  } else {
    sprintf(line, "Score %-5u Level %u ", (unsigned)score, (unsigned)level);
  }
  GLCD_DisplayString(0, 0, FONT, (unsigned char *)line);
}

static void show_level_leds(void) {
  LED_Out((1 << level) - 1);             /* level 1 = 1 LED, 2 = 2 LEDs, 3 = 3 LEDs */
}

/* ---- Game logic ---- */

/* Pick a random empty cell, not too close to the snake's head */
static int random_empty(int *c, int *r, int keep_away) {
  int tries, i, cc, rr, hx = sx[head], hy = sy[head];

  for (tries = 0; tries < 2000; tries++) {
    cc = 1 + rand() % (COLS - 2);
    rr = 1 + rand() % (ROWS - 2);
    if (grid[rr][cc] != EMPTY) continue;
    if (keep_away && abs(cc - hx) + abs(rr - hy) < 4) continue;
    *c = cc; *r = rr;
    return 1;
  }
  for (i = 0; i < COLS * ROWS; i++) {     /* fallback: first empty cell */
    cc = i % COLS; rr = i / COLS;
    if (grid[rr][cc] == EMPTY) { *c = cc; *r = rr; return 1; }
  }
  return 0;                               /* board is full */
}

static void place_food(void) {
  int c, r;
  if (random_empty(&c, &r, 0)) {
    grid[r][c] = FOOD;
    draw_cell(c, r, C_FOOD);
  }
}

static void add_obstacles(int count) {
  int c, r;
  while (count--) {
    if (!random_empty(&c, &r, 1)) return;
    grid[r][c] = OBSTACLE;
    draw_cell(c, r, C_OBST);
  }
}

/* Reset everything and draw the starting screen */
static void new_game(void) {
  int r, c, i;

  GLCD_Clear(C_BG);
  score = 0; foods = 0; level = 1;

  for (r = 0; r < ROWS; r++) {
    for (c = 0; c < COLS; c++) {
      if (r == 0 || r == ROWS - 1 || c == 0 || c == COLS - 1) {
        grid[r][c] = WALL;
        draw_cell(c, r, C_WALL);
      } else {
        grid[r][c] = EMPTY;
      }
    }
  }

  /* Snake: 3 blocks in the middle, moving right */
  len = 3; tail = 0; head = len - 1;
  for (i = 0; i < len; i++) {
    sx[i] = COLS / 2 - 2 + i;
    sy[i] = ROWS / 2;
    grid[sy[i]][sx[i]] = BODY;
    draw_cell(sx[i], sy[i], (i == head) ? C_HEAD : C_BODY);
  }
  dir = next_dir = DIR_RIGHT;

  place_food();
  draw_header(0);
  show_level_leds();
}

/* Move the snake one step. Returns 0 if the snake crashed. */
static int step(void) {
  int nx, ny, grow;
  uint8_t what;

  dir = next_dir;
  nx = sx[head] + dx[dir];
  ny = sy[head] + dy[dir];
  what = grid[ny][nx];
  grow = (what == FOOD);

  /* Not eating: tail moves away first, so moving into the old tail is allowed */
  if (!grow) {
    grid[sy[tail]][sx[tail]] = EMPTY;
    draw_cell(sx[tail], sy[tail], C_BG);
    tail = (tail + 1) % MAX_LEN;
    len--;
    what = grid[ny][nx];                  /* re-check after tail moved */
  }

  if (what == WALL || what == OBSTACLE || what == BODY) {
    return 0;                             /* crash */
  }

  draw_cell(sx[head], sy[head], C_BODY);  /* old head becomes body */
  head = (head + 1) % MAX_LEN;
  sx[head] = nx; sy[head] = ny;
  grid[ny][nx] = BODY;
  len++;
  draw_cell(nx, ny, C_HEAD);

  if (grow) {
    foods++;
    score += 10 * level;
    if (foods % FOODS_PER_LEVEL == 0 && level < MAX_LEVEL) {
      level++;                            /* faster + new obstacles */
      add_obstacles(OBST_PER_LEVEL);
      show_level_leds();
    }
    place_food();
    draw_header(0);
  }
  return 1;
}

/* Read the joystick: turn (but never straight back), or toggle pause on press */
static void read_joystick(uint8_t *paused, uint32_t *last_key) {
  uint32_t k = KBD_Get();
  uint32_t pressed = k & ~(*last_key);    /* only keys that just went down */
  *last_key = k;

  if (pressed & KBD_SELECT) {
    *paused = !*paused;
    draw_header(*paused);
    return;
  }
  if (*paused) return;

  if      ((k & KBD_UP)    && dir != DIR_DOWN)  next_dir = DIR_UP;
  else if ((k & KBD_DOWN)  && dir != DIR_UP)    next_dir = DIR_DOWN;
  else if ((k & KBD_LEFT)  && dir != DIR_RIGHT) next_dir = DIR_LEFT;
  else if ((k & KBD_RIGHT) && dir != DIR_LEFT)  next_dir = DIR_RIGHT;
}

/* Title screen. Returns 1 = start (press), 0 = back to menu (Left).
   The time the player waits is used as the random seed. */
static int title_screen(void) {
  uint32_t k;

  GLCD_Clear(C_BG);
  GLCD_SetBackColor(Blue);
  GLCD_SetTextColor(White);
  GLCD_DisplayString(0, 0, FONT, (unsigned char *)"   Snake w/ Levels  ");
  GLCD_SetBackColor(C_BG);
  GLCD_SetTextColor(White);
  GLCD_DisplayString(2, 0, FONT, (unsigned char *)" Joystick: steer    ");
  GLCD_DisplayString(3, 0, FONT, (unsigned char *)" Press: pause       ");
  GLCD_SetTextColor(Red);
  GLCD_DisplayString(4, 0, FONT, (unsigned char *)" Red: food          ");
  GLCD_SetTextColor(C_OBST);
  GLCD_DisplayString(5, 0, FONT, (unsigned char *)" Orange: obstacle   ");
  GLCD_SetTextColor(Yellow);
  GLCD_DisplayString(6, 0, FONT, (unsigned char *)" 5 foods = level up ");
  GLCD_SetTextColor(Green);
  GLCD_DisplayString(8, 0, FONT, (unsigned char *)" Press to start     ");
  GLCD_SetTextColor(DarkGrey);
  GLCD_DisplayString(9, 0, FONT, (unsigned char *)" Left: menu         ");

  while (1) {
    k = KBD_WaitKey();
    if (k == KBD_LEFT) return 0;
    if (k == KBD_SELECT) break;
  }
  srand(ms);                              /* different food positions every game */
  return 1;
}

/* Game Over screen. Returns 1 = play again, 0 = back to menu */
static int game_over_screen(void) {
  char line[24];
  uint32_t k;

  if (score > high_score) high_score = score;

  GLCD_SetBackColor(Red);
  GLCD_SetTextColor(White);
  GLCD_DisplayString(3, 0, FONT, (unsigned char *)"     GAME  OVER     ");
  GLCD_SetBackColor(C_BG);
  sprintf(line, "  Score:      %-5u ", (unsigned)score);
  GLCD_DisplayString(5, 0, FONT, (unsigned char *)line);
  GLCD_SetTextColor(Yellow);
  sprintf(line, "  High score: %-5u ", (unsigned)high_score);
  GLCD_DisplayString(6, 0, FONT, (unsigned char *)line);
  GLCD_SetTextColor(White);
  GLCD_DisplayString(8, 0, FONT, (unsigned char *)" Press: play again  ");
  GLCD_DisplayString(9, 0, FONT, (unsigned char *)" Left: menu         ");

  while (KBD_Get() != 0);                 /* let go of the joystick first */
  while (1) {
    k = KBD_WaitKey();
    if (k == KBD_LEFT)   return 0;
    if (k == KBD_SELECT) return 1;
  }
}

void Snake_Run(void) {
  uint32_t next_move, last_key;
  uint8_t  paused, alive;

  ms = 0;
  SysTick_Config(SystemCoreClock / 1000);  /* 1 ms tick */

  if (!title_screen()) {
    SysTick->CTRL = 0;
    return;
  }

  do {
    new_game();
    paused = 0; alive = 1;
    last_key = KBD_Get();
    next_move = ms + step_ms[level];

    while (alive) {
      read_joystick(&paused, &last_key);
      if (paused) {
        next_move = ms + step_ms[level];   /* don't jump right after unpausing */
      } else if ((int32_t)(ms - next_move) >= 0) {
        next_move += step_ms[level];
        alive = step();
      }
    }
  } while (game_over_screen());

  SysTick->CTRL = 0;                       /* stop the timer */
  LED_Out(0);
}
