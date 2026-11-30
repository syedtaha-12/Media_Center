#ifndef KBD_H
#define KBD_H

#include <stdint.h>

/* Joystick directions on the MCB1700 (port 1, pins 20-26) */
#define KBD_SELECT  0x01   /* P1.20 - press in the middle */
#define KBD_UP      0x08   /* P1.23 */
#define KBD_RIGHT   0x10   /* P1.24 */
#define KBD_DOWN    0x20   /* P1.25 */
#define KBD_LEFT    0x40   /* P1.26 */
#define KBD_MASK    0x79

void     KBD_Init(void);
uint32_t KBD_Get(void);     /* returns which direction is held, 0 if none */
uint32_t KBD_WaitKey(void); /* waits for one press + release, returns the key */

#endif
