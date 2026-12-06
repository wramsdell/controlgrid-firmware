/*
 * NUCLEO-G071RB prototype board support.
 *
 * Runs the G071 at 48 MHz (not its 64 MHz maximum) so ISR timing and bus
 * reply latency match the STM32C051.
 *
 * Board notes (NUCLEO-G071RB):
 *   LD4 green user LED : PA5
 *   USART2 PA2/PA3     : ST-LINK virtual COM port — keep for debug logging;
 *                        put the RS-485 bus on USART1.
 *   TIM2               : available on G071 (not on G070); 32-bit, matches C051.
 *
 * Prototype peripheral pin assignments (Arduino header):
 *   Motor IN1  PA8  D7  (TIM1_CH1 — ready for PWM when needed)
 *   Motor IN2  PB3  D3
 *   Pot ADC    PA0  A0  (ADC_IN0)
 *   ILIM ADC   PA1  A1  (ADC_IN1)
 */
#include "cg_board.h"

#include "stm32g0xx.h"
#include "stm32g0xx_ll_adc.h"
#include "stm32g0xx_ll_bus.h"
#include "stm32g0xx_ll_gpio.h"
#include "stm32g0xx_ll_rcc.h"
#include "stm32g0xx_ll_system.h"

/* Status LED */
#define LED_PORT GPIOA
#define LED_PIN  LL_GPIO_PIN_5

/* Motor — MP1911 IN1/IN2 */
#define MOTOR_IN1_PORT  GPIOA
#define MOTOR_IN1_PIN   LL_GPIO_PIN_8
#define MOTOR_IN2_PORT  GPIOB
#define MOTOR_IN2_PIN   LL_GPIO_PIN_3

/* ADC channels */
#define ADC_CH_POT   LL_ADC_CHANNEL_0   /* PA0 */
#define ADC_CH_ILIM  LL_ADC_CHANNEL_1   /* PA1 */

static volatile uint32_t s_millis;

void SysTick_Handler(void)
{
    s_millis++;
}

/* HSI16 -> PLL: 16 MHz / M1 * N12 = 192 MHz VCO, / R4 = 48 MHz SYSCLK */
static void clock_init_48mhz(void)
{
    LL_FLASH_SetLatency(LL_FLASH_LATENCY_1);
    while (LL_FLASH_GetLatency() != LL_FLASH_LATENCY_1) {}

    LL_RCC_PLL_ConfigDomain_SYS(LL_RCC_PLLSOURCE_HSI, LL_RCC_PLLM_DIV_1, 12,
                                LL_RCC_PLLR_DIV_4);
    LL_RCC_PLL_Enable();
    while (!LL_RCC_PLL_IsReady()) {}
    LL_RCC_PLL_EnableDomain_SYS();

    LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
    LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_PLL);
    while (LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_PLL) {}
    LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_1);

    SystemCoreClockUpdate();
}

static void motor_init(void)
{
    LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA);
    LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOB);

    LL_GPIO_SetPinMode(MOTOR_IN1_PORT, MOTOR_IN1_PIN, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinOutputType(MOTOR_IN1_PORT, MOTOR_IN1_PIN, LL_GPIO_OUTPUT_PUSHPULL);
    LL_GPIO_SetPinSpeed(MOTOR_IN1_PORT, MOTOR_IN1_PIN, LL_GPIO_SPEED_FREQ_LOW);
    LL_GPIO_ResetOutputPin(MOTOR_IN1_PORT, MOTOR_IN1_PIN);

    LL_GPIO_SetPinMode(MOTOR_IN2_PORT, MOTOR_IN2_PIN, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinOutputType(MOTOR_IN2_PORT, MOTOR_IN2_PIN, LL_GPIO_OUTPUT_PUSHPULL);
    LL_GPIO_SetPinSpeed(MOTOR_IN2_PORT, MOTOR_IN2_PIN, LL_GPIO_SPEED_FREQ_LOW);
    LL_GPIO_ResetOutputPin(MOTOR_IN2_PORT, MOTOR_IN2_PIN);
    /* Both low → MP1911 coasts; it enters sleep after ~1 ms. */
}

static void adc_init(void)
{
    /* PA0 and PA1 as analog — GPIOA clock already on from LED/motor init. */
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_0, LL_GPIO_MODE_ANALOG);
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_1, LL_GPIO_MODE_ANALOG);

    LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_ADC);

    /* PCLK/4 = 12 MHz — within the G0 ADC 14 MHz maximum. */
    LL_ADC_SetClock(ADC1, LL_ADC_CLOCK_SYNC_PCLK_DIV4);
    LL_ADC_SetResolution(ADC1, LL_ADC_RESOLUTION_12B);
    LL_ADC_SetDataAlignment(ADC1, LL_ADC_DATA_ALIGN_RIGHT);
    LL_ADC_SetLowPowerMode(ADC1, LL_ADC_LP_MODE_NONE);
    LL_ADC_REG_SetTriggerSource(ADC1, LL_ADC_REG_TRIG_SOFTWARE);
    LL_ADC_REG_SetContinuousMode(ADC1, LL_ADC_REG_CONV_SINGLE);
    LL_ADC_REG_SetDMATransfer(ADC1, LL_ADC_REG_DMA_TRANSFER_NONE);
    LL_ADC_REG_SetOverrun(ADC1, LL_ADC_REG_OVR_DATA_OVERWRITTEN);

    LL_ADC_StartCalibration(ADC1);
    while (LL_ADC_IsCalibrationOnGoing(ADC1)) {}

    LL_ADC_Enable(ADC1);
    while (!LL_ADC_IsActiveFlag_ADRDY(ADC1)) {}
}

static uint16_t adc_read(uint32_t channel)
{
    /* 160.5 cycles at 12 MHz ≈ 13.4 µs — ample for a 10 kΩ pot. */
    LL_ADC_REG_SetSequencerChannels(ADC1, channel);
    LL_ADC_SetChannelSamplingTime(ADC1, channel, LL_ADC_SAMPLINGTIME_160CYCLES_5);
    LL_ADC_REG_StartConversion(ADC1);
    while (!LL_ADC_IsActiveFlag_EOC(ADC1)) {}
    LL_ADC_ClearFlag_EOC(ADC1);
    return (uint16_t)LL_ADC_REG_ReadConversionData12(ADC1);
}

void cg_board_init(void)
{
    clock_init_48mhz();
    SysTick_Config(SystemCoreClock / 1000u);

    LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA);
    LL_GPIO_SetPinMode(LED_PORT, LED_PIN, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinOutputType(LED_PORT, LED_PIN, LL_GPIO_OUTPUT_PUSHPULL);
    LL_GPIO_ResetOutputPin(LED_PORT, LED_PIN);

    motor_init();
    adc_init();
}

uint32_t cg_board_millis(void)  { return s_millis; }
uint32_t cg_board_core_hz(void) { return SystemCoreClock; }

void cg_board_led_set(bool on)
{
    if (on) LL_GPIO_SetOutputPin(LED_PORT, LED_PIN);
    else    LL_GPIO_ResetOutputPin(LED_PORT, LED_PIN);
}

void cg_board_led_toggle(void) { LL_GPIO_TogglePin(LED_PORT, LED_PIN); }

void cg_board_motor_drive(int8_t dir)
{
    if (dir > 0) {
        LL_GPIO_SetOutputPin(MOTOR_IN1_PORT, MOTOR_IN1_PIN);
        LL_GPIO_ResetOutputPin(MOTOR_IN2_PORT, MOTOR_IN2_PIN);
    } else if (dir < 0) {
        LL_GPIO_ResetOutputPin(MOTOR_IN1_PORT, MOTOR_IN1_PIN);
        LL_GPIO_SetOutputPin(MOTOR_IN2_PORT, MOTOR_IN2_PIN);
    } else {
        LL_GPIO_ResetOutputPin(MOTOR_IN1_PORT, MOTOR_IN1_PIN);
        LL_GPIO_ResetOutputPin(MOTOR_IN2_PORT, MOTOR_IN2_PIN);
    }
}

void cg_board_motor_brake(void)
{
    LL_GPIO_SetOutputPin(MOTOR_IN1_PORT, MOTOR_IN1_PIN);
    LL_GPIO_SetOutputPin(MOTOR_IN2_PORT, MOTOR_IN2_PIN);
}

uint16_t cg_board_pot_read(void)  { return adc_read(ADC_CH_POT); }
uint16_t cg_board_ilim_read(void) { return adc_read(ADC_CH_ILIM); }
