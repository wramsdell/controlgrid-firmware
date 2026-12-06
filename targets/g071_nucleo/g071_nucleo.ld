/*
 * NUCLEO-G071RB prototype target.
 *
 * The STM32G071RB has 128 KB flash and 36 KB RAM, but this target is
 * deliberately limited to the STM32C051F8P6's 64 KB flash and 12 KB RAM so
 * that firmware which fits here also fits the production part.
 */
MEMORY
{
  FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 64K
  RAM   (xrw) : ORIGIN = 0x20000000, LENGTH = 12K
}

INCLUDE cg_sections.ld
