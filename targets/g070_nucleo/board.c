/*
 * NUCLEO-G070RB prototype board support.
 *
 * Runs the G070 at 48 MHz (not its 64 MHz maximum) so ISR timing and bus
 * reply latency match the STM32C051.
 *
 * Board notes (NUCLEO-G070RB user manual UM2324):
 *   LD4 green user LED : PA5
 *   USART2 PA2/PA3     : ST-LINK virtual COM port, keep for debug logging;
 *                        put the RS-485 bus on USART1.
 *
 * Peripheral gap: the G070 has no TIM2 (32-bit timer); the C051 does.
 * Code that needs TIM2 cannot be prototyped here.
 */
#include "cg_board.h"

#include "stm32g0xx.h"
#include "stm32g0xx_ll_bus.h"
#include "stm32g0xx_ll_gpio.h"
#include "stm32g0xx_ll_rcc.h"
#include "stm32g0xx_ll_system.h"

#define LED_PORT GPIOA
#define LED_PIN  LL_GPIO_PIN_5

static volatile uint32_t s_millis;

void SysTick_Handler(void)
{
    s_millis++;
}

/* HSI16 -> PLL: 16 MHz / M1 * N12 = 192 MHz VCO, / R4 = 48 MHz SYSCLK */
static void clock_init_48mhz(void)
{
    /* 1 wait state covers up to 48 MHz in voltage range 1 (reset default) */
    LL_FLASH_SetLatency(LL_FLASH_LATENCY_1);
    while (LL_FLASH_GetLatency() != LL_FLASH_LATENCY_1) {
    }

    LL_RCC_PLL_ConfigDomain_SYS(LL_RCC_PLLSOURCE_HSI, LL_RCC_PLLM_DIV_1, 12,
                                LL_RCC_PLLR_DIV_4);
    LL_RCC_PLL_Enable();
    while (!LL_RCC_PLL_IsReady()) {
    }
    LL_RCC_PLL_EnableDomain_SYS();

    LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
    LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_PLL);
    while (LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_PLL) {
    }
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
