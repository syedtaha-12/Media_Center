/*----------------------------------------------------------------------------
 * MP3 player: the board shows up on the PC as a USB speaker.
 * Based on the Keil USBAudio example (usbdmain.c).
 *   - PC sends audio over USB, Timer0 plays one sample every 31.25 us on the DAC
 *   - Potentiometer (AD0.2) sets the volume, counter-clockwise = louder
 *   - Left on the joystick: fully disconnect USB and go back to the menu
 *---------------------------------------------------------------------------*/
#include <LPC17xx.h>
#include "type.h"
#include "usb.h"
#include "usbcfg.h"
#include "usbhw.h"
#include "usbcore.h"
#include "usbaudio.h"
#include "GLCD.h"
#include "KBD.h"
#include "mp3.h"

#define FONT 1                     /* 16x24 font: 20 chars per line */

/* Defined in system_LPC17xx.c (the header in inc\ uses the old name SystemFrequency) */
extern uint32_t SystemCoreClock;
extern void     SystemCoreClockUpdate(void);

/* Set to 0 if the pot turns out louder clockwise on the board */
#define POT_INVERT 0

/* ---- Variables the USB audio files (usbuser.c, adcuser.c) expect ---- */
uint8_t  Mute;                     /* Mute state (set by the PC)        */
uint32_t Volume;                   /* Final volume = PC volume x pot    */

#if USB_DMA
uint32_t *InfoBuf = (uint32_t *)(DMA_BUF_ADR);
short    *DataBuf = (short *)(DMA_BUF_ADR + 4*P_C);
#else
uint32_t InfoBuf[P_C];
short    DataBuf[B_S];             /* Audio sample buffer               */
#endif

uint16_t DataOut;                  /* Buffer read index  (Timer0)       */
uint16_t DataIn;                   /* Buffer write index (USB)          */
uint8_t  DataRun;                  /* 1 = audio is streaming            */

static volatile uint16_t PotVal;   /* Pot value, 0..256                 */
static uint32_t Tick;              /* Counts Timer0 interrupts          */
static uint32_t VUM;               /* adds up how loud the samples are */
static volatile uint32_t Level;    /* average loudness, updated ~30 times/s */

/* Read the potentiometer (AD0.2) */
static void get_potval(void) {
  uint32_t val, pot;

  LPC_ADC->CR |= 0x01000000;              /* Start A/D conversion */
  do {
    val = LPC_ADC->GDR;
  } while ((val & 0x80000000) == 0);      /* Wait until done */
  LPC_ADC->CR &= ~0x01000000;             /* Stop A/D conversion */

  pot = ((val >> 8) & 0xF8) + ((val >> 7) & 0x08);   /* 0..256 */
#if POT_INVERT
  pot = 256 - pot;                        /* counter-clockwise = louder */
#endif
  PotVal = pot;
}

/* Timer0 interrupt: runs 32000 times a second, plays one sample */
void TIMER0_IRQHandler(void) {
  long     val;
  uint32_t cnt;

  if (DataRun) {                          /* Audio is streaming */
    val = DataBuf[DataOut];               /* Next sample */
    cnt = (DataIn - DataOut) & (B_S - 1); /* Samples in buffer */
    if (cnt == (B_S - P_C*P_S)) {         /* Buffer too full: skip one */
      DataOut++;
    }
    if (cnt > (P_C*P_S)) {                /* Enough data: move on */
      DataOut++;
    }
    DataOut &= B_S - 1;
		if (val < 0) VUM -= val; else VUM += val;   /* add up loudness */
    val  *= Volume;                       			/* Apply volume */
    val >>= 16;
    val  += 0x8000;                       			/* DAC is unsigned: add middle point */
    val  &= 0xFFFF;
  } else {
    val = 0x8000;                         			/* Silence */
  }

  if (Mute) {
    val = 0x8000;
  }

  LPC_DAC->CR = val & 0xFFC0;             /* Send to speaker */

  if ((Tick++ & 0x03FF) == 0) {           /* Every 1024th tick (~30 times/s) */
    get_potval();
		Level = VUM >> 10;                    /* average over 1024 samples */
    VUM = 0;
    if (VolCur == 0x8000) {               /* PC volume at minimum */
      Volume = 0;
    } else {
      Volume = VolCur * PotVal;
    }
  }

  LPC_TIM0->IR = 1;                       /* Clear interrupt flag */
}

/* Turn on ADC, DAC, Timer0 and USB, then connect to the PC */
static void mp3_start(void) {
  uint32_t pclk;

  Mute = 0; DataRun = 0; DataIn = 0; DataOut = 0; Tick = 0;

  /* P0.25 = AD0.2 (pot), P0.26 = AOUT (speaker) */
  LPC_PINCON->PINSEL1 &= ~((0x03 << 18) | (0x03 << 20));
  LPC_PINCON->PINSEL1 |=  ((0x01 << 18) | (0x02 << 20));

  LPC_SC->PCONP |= (1 << 12);             /* Power on ADC */
  LPC_ADC->CR  = 0x00200E04;              /* ADC: channel 2, on */
  LPC_DAC->CR  = 0x00008000;              /* DAC at middle point (silence) */
  get_potval();

  /* Timer0 at 32 kHz. PCLK for Timer0 is CCLK/4 by default */
  SystemCoreClockUpdate();
  switch ((LPC_SC->PCLKSEL0 >> 2) & 0x03) {
    case 0x01: pclk = SystemCoreClock;     break;
    case 0x02: pclk = SystemCoreClock / 2; break;
    case 0x03: pclk = SystemCoreClock / 8; break;
    default:   pclk = SystemCoreClock / 4; break;
  }
  LPC_SC->PCONP |= (1 << 1);              /* Power on Timer0 */
  LPC_TIM0->TCR = 2;                      /* Reset timer */
  LPC_TIM0->MR0 = pclk / DATA_FREQ - 1;
  LPC_TIM0->MCR = 3;                      /* Interrupt + reset on MR0 */
  LPC_TIM0->IR  = 1;
  LPC_TIM0->TCR = 1;                      /* Start */
  NVIC_EnableIRQ(TIMER0_IRQn);

  USB_Init();                             /* USB on */
  USB_Connect(TRUE);                      /* PC now sees a speaker */
}

/* Fully disconnect USB and turn off everything mp3_start() turned on */
static void mp3_stop(void) {
  NVIC_DisableIRQ(TIMER0_IRQn);           /* stop audio interrupt first */
  NVIC_DisableIRQ(USB_IRQn);              /* stop USB interrupt BEFORE disconnect */
  USB_Connect(FALSE);                     /* Soft-disconnect: PC removes the speaker */
  NVIC_ClearPendingIRQ(USB_IRQn);

  /* Hold P2.9 (USB SoftConnect) as a GPIO output, high = pull-up off */
  LPC_PINCON->PINSEL4 &= ~(3 << 18);
  LPC_GPIO2->FIODIR  |= (1 << 9);
  LPC_GPIO2->FIOSET   = (1 << 9);

  LPC_USB->USBClkCtrl = 0;                /* USB clocks off */
  LPC_SC->PCONP &= ~(1UL << 31);          /* USB power off */

  LPC_TIM0->TCR = 0;                      /* Timer0 off */
  NVIC_DisableIRQ(TIMER0_IRQn);
  LPC_TIM0->IR = 1;
  NVIC_ClearPendingIRQ(TIMER0_IRQn);

  DataRun = 0;
  LPC_DAC->CR = 0x00008000;               /* Speaker silent */
  LPC_ADC->CR = 0;                        /* ADC off */
  LPC_SC->PCONP &= ~(1 << 12);
}

/* Splash screen */
static void draw_splash(void) {
  GLCD_Clear(Black);
  GLCD_SetBackColor(Blue);
  GLCD_SetTextColor(White);
  GLCD_DisplayString(0, 0, FONT, (unsigned char *)"     MP3 Player     ");

  GLCD_SetBackColor(Black);
  GLCD_SetTextColor(Yellow);
  GLCD_DisplayString(2, 0, FONT, (unsigned char *)"  ~ USB Speaker ~   ");
  GLCD_SetTextColor(White);
  GLCD_DisplayString(3, 0, FONT, (unsigned char *)" Play music or a    ");
  GLCD_DisplayString(4, 0, FONT, (unsigned char *)" video on the PC    ");
  GLCD_DisplayString(7, 0, FONT, (unsigned char *)" Volume (pot):      ");
  GLCD_SetTextColor(DarkGrey);
  GLCD_DisplayString(9, 0, FONT, (unsigned char *)" Left/Press: menu   ");
}

static void draw_status(uint8_t running) {
  GLCD_SetBackColor(Black);
  if (running) {
    GLCD_SetTextColor(Green);
    GLCD_DisplayString(5, 0, FONT, (unsigned char *)" >> Playing...      ");
  } else {
    GLCD_SetTextColor(Red);
    GLCD_DisplayString(5, 0, FONT, (unsigned char *)" Waiting for audio  ");
  }
}

static void draw_volume(uint16_t pot) {
  GLCD_SetBackColor(DarkGrey);
  GLCD_SetTextColor(Green);
  GLCD_Bargraph(16, 8 * 24, 288, 16, (pot >= 256) ? 1023 : pot * 4);
}

void MP3_Run(void) {
  uint16_t shown_pot = 0xFFFF;            /* force first draw */
  uint8_t  shown_run = 0xFF;
  uint16_t pot;
  uint8_t  run;

  draw_splash();
  mp3_start();

    while ((KBD_Get() & (KBD_LEFT | KBD_SELECT)) == 0) {    /* Left or press = exit */      
    pot = PotVal;
    if (pot != shown_pot) {               									/* only redraw when it changes */
      draw_volume(pot);
      shown_pot = pot;
    }
    run = DataRun && (Level > 50);              						/* real sound, not silence */
    if (run != shown_run) {
      draw_status(run);
      shown_run = run;
    }
  }

  mp3_stop();
  while (KBD_Get() != 0);                 /* wait for Left to be released */
}
