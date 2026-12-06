/*
 * STM32C051F8P6 board support.
 *
 * Clock: HSI48 with HSIDIV = 1 gives SYSCLK = 48 MHz (reset default is
 * HSIDIV = 4, i.e. 12 MHz).
 *
 * The status LED pin is a placeholder until the fader board pinout is fixed.
 */
#include "cg_board.h"

#include <stdint.h>
#include "stm32c0xx.h"
#include "stm32c0xx_ll_bus.h"
#include "stm32c0xx_ll_gpio.h"
#include "stm32c0xx_ll_rcc.h"
#include "stm32c0xx_ll_system.h"

/* TODO: set from the board pinout */
#define LED_PORT GPIOA
#define LED_PIN  LL_GPIO_PIN_5

static volatile uint32_t s_millis;

void SysTick_Handler(void)
{
    s_millis++;
}

static void clock_init_48mhz(void)
{
    /* 1 wait state is required above 24 MHz; set it before raising the clock */
    LL_FLASH_SetLatency(LL_FLASH_LATENCY_1);
    while (LL_FLASH_GetLatency() != LL_FLASH_LATENCY_1) {
    }

    LL_RCC_SetHSIDiv(LL_RCC_HSI_DIV_1);
    LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
    LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_1);

    SystemCoreClockUpdate();
}

void cg_board_init(void)
{
    clock_init_48mhz();
    SysTick_Config(SystemCoreClock / 1000u);

    LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA);
    LL_GPIO_SetPinMode(LED_PORT, LED_PIN, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinOutputType(LED_PORT, LED_PIN, LL_GPIO_OUTPUT_PUSHPULL);
    LL_GPIO_ResetOutputPin(LED_PORT, LED_PIN);
}

uint32_t cg_board_millis(void)
{
    return s_millis;
}

uint32_t cg_board_core_hz(void)
{
    return SystemCoreClock;
}

void cg_board_led_set(bool on)
{
    if (on) {
        LL_GPIO_SetOutputPin(LED_PORT, LED_PIN);
    } else {
        LL_GPIO_ResetOutputPin(LED_PORT, LED_PIN);
    }
}

void cg_board_led_toggle(void)
{
    LL_GPIO_TogglePin(LED_PORT, LED_PIN);
}

/* TODO: implement once the C051 board pinout is finalised. */
void     cg_board_motor_drive(int8_t dir) { (void)dir; }
void     cg_board_motor_brake(void)       {}
uint16_t cg_board_pot_read(void)          { return 0u; }
uint16_t cg_board_ilim_read(void)         { return 0u; }
