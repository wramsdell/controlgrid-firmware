/*
 * Board support interface every ControlGrid target implements.
 * Application code includes only this, never a part-specific header,
 * so the same firmware builds for the G070 Nucleo and the C051.
 */
#ifndef CONTROLGRID_CG_BOARD_H
#define CONTROLGRID_CG_BOARD_H

#include <stdbool.h>
#include <stdint.h>

/* Clocks to 48 MHz, 1 kHz SysTick, status LED, motor, ADC. Call first. */
void cg_board_init(void);

/* Milliseconds since cg_board_init(), wraps after ~49 days. */
uint32_t cg_board_millis(void);

/* Core clock in Hz after cg_board_init(); 48000000 on every target. */
uint32_t cg_board_core_hz(void);

void cg_board_led_set(bool on);
void cg_board_led_toggle(void);

/*
 * Motor drive — MP1911 H-bridge via IN1/IN2.
 *   dir > 0 : forward  (IN1=H IN2=L)
 *   dir < 0 : reverse  (IN1=L IN2=H)
 *   dir = 0 : coast    (IN1=L IN2=L; MP1911 enters sleep after ~1 ms)
 * cg_board_motor_brake() : slow-decay brake (IN1=H IN2=H)
 */
void cg_board_motor_drive(int8_t dir);
void cg_board_motor_brake(void);

/*
 * ADC — 12-bit (0–4095), Vref = 3.3 V.
 * pot  : wiper voltage; 0 V = bottom of travel, 3.3 V = top.
 * ilim : MP1911 ILIM pin voltage; 0.8 V/A with 10 kΩ RLIM → ~992 ADC/A.
 */
uint16_t cg_board_pot_read(void);
uint16_t cg_board_ilim_read(void);

#endif /* CONTROLGRID_CG_BOARD_H */
