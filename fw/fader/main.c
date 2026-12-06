/*
 * ControlGrid fader firmware — bang-bang position control.
 *
 * Hardware (NUCLEO-G071RB prototype, Arduino header):
 *   Pot wiper   PA0  A0   0 V = bottom, 3.3 V = top  → ADC 0–4095
 *   ILIM sense  PA1  A1   0.8 V/A with 10 kΩ RLIM    → ~992 ADC counts/A
 *   Motor IN1   PA8  D7   forward when IN1=H, IN2=L
 *   Motor IN2   PB3  D3   reverse when IN1=L, IN2=H
 *
 * Control behaviour:
 *   - Runs a bang-bang loop every CTRL_PERIOD_MS.
 *   - Drives forward or reverse at full speed when outside the deadband.
 *   - Brakes when inside the deadband (slow decay, low audible noise).
 *   - If ILIM exceeds ILIM_STALL_ADC for STALL_TIME_MS continuously,
 *     sets a fault and stops; LED blinks fast to indicate fault.
 *   - s_target is the placeholder for the RS-485 host position command.
 */
#include <stdint.h>
#include "cg_board.h"

/* Bang-bang tuning. */
#define CTRL_PERIOD_MS   10u    /* control tick period, ms              */
#define POS_DEADBAND     10u    /* pot counts — ~0.25 % of full stroke  */
#define ILIM_STALL_ADC  600u    /* ~600 mA with 10 kΩ RLIM              */
#define STALL_TIME_MS   150u    /* sustained overcurrent → fault        */

/*
 * Target position (0–4095). Set by the RS-485 host in the full firmware;
 * hardcoded to mid-stroke for initial bring-up.
 */
volatile uint16_t s_target = 2048u;

static uint8_t  s_fault;
static uint8_t  s_stalling;
static uint32_t s_stall_since;

static void control_tick(void)
{
    uint16_t pos  = cg_board_pot_read();
    uint16_t ilim = cg_board_ilim_read();
    uint16_t tgt  = s_target;

    if (s_fault) {
        cg_board_motor_brake();
        return;
    }

    if (ilim > ILIM_STALL_ADC) {
        if (!s_stalling) {
            s_stalling   = 1u;
            s_stall_since = cg_board_millis();
        } else if ((uint32_t)(cg_board_millis() - s_stall_since) >= STALL_TIME_MS) {
            s_fault = 1u;
        }
        cg_board_motor_brake();
        return;
    }
    s_stalling = 0u;

    int32_t err = (int32_t)tgt - (int32_t)pos;
    if (err > (int32_t)POS_DEADBAND)
        cg_board_motor_drive(+1);
    else if (err < -(int32_t)POS_DEADBAND)
        cg_board_motor_drive(-1);
    else
        cg_board_motor_brake();
}

int main(void)
{
    cg_board_init();

    uint32_t last_ctrl  = cg_board_millis();
    uint32_t last_blink = last_ctrl;

    for (;;) {
        uint32_t now = cg_board_millis();

        if ((uint32_t)(now - last_ctrl) >= CTRL_PERIOD_MS) {
            last_ctrl = now;
            control_tick();
        }

        /* 1 Hz blink = running normally; 5 Hz = fault. */
        uint32_t blink_half = s_fault ? 100u : 500u;
        if ((uint32_t)(now - last_blink) >= blink_half) {
            last_blink = now;
            cg_board_led_toggle();
        }

        __asm volatile("wfi");
    }
}
