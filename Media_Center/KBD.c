#include <LPC17xx.h>
#include "KBD.h"

/* Set the joystick pins as plain GPIO inputs */
void KBD_Init(void) {
  LPC_SC->PCONP |= (1 << 15);                     /* power on GPIO          */
  LPC_PINCON->PINSEL3 &= ~((3 << 8)  | (3 << 14) |
                           (3 << 16) | (3 << 18) |
                           (3 << 20));            /* P1.20,23-26 = GPIO     */
  LPC_GPIO1->FIODIR &= ~(KBD_MASK << 20);         /* inputs                 */
}

/* Joystick pins read 0 when pressed, so flip the bits */
uint32_t KBD_Get(void) {
  return (~(LPC_GPIO1->FIOPIN >> 20)) & KBD_MASK;
}

/* Small busy wait, used for button debounce */
static void kbd_delay_ms(uint32_t ms) {
  volatile uint32_t i;
  while (ms--) for (i = 0; i < 10000; i++);
}

/* Wait for one joystick press, then wait for release */
uint32_t KBD_WaitKey(void) {
  uint32_t k;
  while ((k = KBD_Get()) == 0);
  kbd_delay_ms(20);
  while (KBD_Get() != 0);
  kbd_delay_ms(20);
  return k;
}
