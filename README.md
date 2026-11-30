# Media Center on the Keil MCB1700 (LPC1768)

A media center for the Keil MCB1700 board (NXP LPC1768, ARM Cortex-M3), written in embedded C with Keil µVision.
Final project for COE718 Embedded Systems Design at Toronto Metropolitan University (Fall 2026).

![Main menu running on the MCB1700](docs/board_menu.jpg)

## Features

- **Main menu** on the 320 x 240 LCD, controlled with the joystick. An LED shows the selected option.
- **Photo Gallery:** three full-width images stored in flash as RGB565 arrays. Left/Right to browse, press to go back.
- **MP3 Player:** the board shows up on the PC as a USB speaker. Audio streams over USB and plays through the on-board DAC and speaker. The potentiometer sets the volume, and the USB connection is fully closed when you leave.
- **Snake with Levels:** joystick-controlled Snake with three levels that get faster and add obstacles, a score, a session high score, pause, and LEDs that show the level.

## How it works

![System block diagram](docs/block_diagram.png)

The program is one main loop with no RTOS. The menu calls `Gallery_Run()`, `MP3_Run()` or `Snake_Run()`, and each returns to the menu when you exit. Three interrupts handle the timing-critical work, and each is only on while its feature runs:

| Interrupt | Rate | Job |
| --- | --- | --- |
| Timer0 | 32 kHz | Sends one audio sample to the DAC; reads the potentiometer every 1024 ticks |
| USB | on USB events | Talks to the PC and receives audio through DMA |
| SysTick | 1 kHz | Millisecond clock that times the snake's moves |

![Audio data path](docs/audio_path.png)

![Program flow chart](docs/flow_chart.png)

## Building

1. Open `Media_Center/Blinky.uvprojx` in Keil µVision 5.
2. Pick the **LPC1768 Flash** target, build (F7) and flash (F8).
3. For the MP3 player, connect the board's **USB Device** port to the PC and choose the new USB speaker as the sound output.

The full program is about 358 KB, so it needs a licensed copy of Keil. The free version stops at 32 KB, so the **Laptop Test** target swaps the images for tiny placeholders to check that the code compiles and links. Don't flash the Laptop Test build.

## Project layout

| Path | Contents |
| --- | --- |
| `main.c`, `KBD.c/.h` | Menu and joystick driver |
| `gallery.c/.h`, `images.h`, `img_*.c` | Photo gallery and image data |
| `mp3.c/.h`, `USB/` | MP3 player and the Keil USB Audio driver |
| `snake.c/.h` | Snake game |
| `MediaCenter.sct` | Memory map; puts the USB DMA buffers in USB RAM at 0x20080000 |
| `tools/img2c.ps1` | Converts an image to an RGB565 C array |
| `GLCD_SPI_LPC1700.c`, `LED.c`, `startup_LPC17xx.s`, `system_LPC17xx.c` | Keil / CMSIS board files |

## Problems found and fixed on the board

- **Frozen screen in the MP3 player:** the Keil USB driver enabled the start-of-frame interrupt but never cleared its flag, so the USB interrupt fired back to back and starved the main loop. Fixed by clearing `FRAME_INT` in `USB_IRQHandler`.
- **Freeze when leaving the MP3 player:** the USB interrupt could clear the flag the disconnect command was waiting for. Fixed by disabling interrupts before disconnecting.
- **Joystick directions mixed up:** the direction bits were on the wrong pins; corrected after testing each direction.
- **Stack size** raised from 512 bytes to 2 KB to leave room for nested interrupts.
