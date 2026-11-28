/*
 * ControlGrid fader firmware.
 *
 * Bring-up stage: blinks the status LED at 1 Hz to prove the clock, SysTick
 * and flashing path. The protocol library is linked so the target build
 * exercises it from day one.
 */
#include "cg_board.h"
#include "controlgrid/cg_proto.h"

/* Kept so the linker does not discard the protocol code during bring-up. */
static uint8_t s_tx[CG_FRAME_MAX];
volatile size_t g_boot_frame_len;

int main(void)
{
    cg_board_init();

    /* Build a PING to the host once at boot; nothing transmits it yet. */
    g_boot_frame_len = cg_frame_build(s_tx, sizeof s_tx, CG_ADDR_HOST,
                                      CG_ADDR_UNASSIGNED, 0, CG_CMD_PING,
                                      NULL, 0);

    uint32_t last = cg_board_millis();
    for (;;) {
        uint32_t now = cg_board_millis();
        if ((uint32_t)(now - last) >= 500u) {
            last = now;
            cg_board_led_toggle();
        }
        __asm volatile("wfi");
    }
}
