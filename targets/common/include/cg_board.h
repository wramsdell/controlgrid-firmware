/*
 * Board support interface every ControlGrid target implements.
 * Application code includes only this, never a part-specific header,
 * so the same firmware builds for the G070 Nucleo and the C051.
 */
#ifndef CONTROLGRID_CG_BOARD_H
#define CONTROLGRID_CG_BOARD_H

#include <stdbool.h>
#include <stdint.h>

/* Clocks to 48 MHz, 1 kHz SysTick, status LED. Call first in main(). */
void cg_board_init(void);

/* Milliseconds since cg_board_init(), wraps after ~49 days. */
uint32_t cg_board_millis(void);

/* Core clock in Hz after cg_board_init(); 48000000 on every target. */
uint32_t cg_board_core_hz(void);

void cg_board_led_set(bool on);
void cg_board_led_toggle(void);

#endif /* CONTROLGRID_CG_BOARD_H */
