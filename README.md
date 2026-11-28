# ControlGrid firmware

Firmware for ControlGrid, a lighting-console control surface built from
haptic motorized faders, rotary encoders, button panels and BLDC haptic knobs.
Every device has its own STM32C051F8P6 and talks to a host over a shared
RS-485 bus. The bus protocol is specified in the *ControlGrid RS-485 Bus
Protocol* document.

## Layout

```
proto/          portable protocol library: frame build/parse, CRC-16 (no hardware calls)
proto/test/     native unit tests (CTest)
targets/        one folder per hardware target: startup, clocks, board support, linker script
  common/       cg_board.h interface, shared linker sections, syscall stubs
  g070_nucleo/  NUCLEO-G070RB prototype
  c051/         STM32C051F8P6 production part
fw/fader/       fader application
vendor/         ST CMSIS and LL drivers (git submodules, see below)
cmake/          toolchain file and firmware helper
scripts/        bootstrap.py (fetches vendor submodules)
```

Planned: `fw/encoder`, `fw/buttons`, `fw/knob`, `boot/` (RS-485 bootloader),
`host/` (Zephyr), and a bus simulator under `proto/test`.

## Targets

| Preset        | Hardware          | Notes |
|---------------|-------------------|-------|
| `native`      | your PC           | protocol library + unit tests |
| `g070-nucleo` | NUCLEO-G070RB     | runs at **48 MHz** and links with the **C051's 64 KB / 12 KB** limits, so timing and size match production |
| `c051`        | STM32C051F8P6     | production part; LED pin is a placeholder until the board pinout exists |

NUCLEO-G070RB notes: the G070 has no TIM2 (the C051's 32-bit timer), so
keep TIM2-dependent code out of anything you need to prototype here. User LED LD4 is PA5. USART2 (PA2/PA3) is the ST-LINK
virtual COM port; keep it for debug output and put the RS-485 bus on USART1.

## Setup (Windows)

1. Install **STM32CubeCLT**: GCC for Arm, STM32CubeProgrammer, ST-LINK GDB
   server, SVD files. Check that CMake and Ninja are on your PATH (install
   with `winget install Kitware.CMake Ninja-build.Ninja` if not).
2. Install **STM32CubeMX** for pin planning only; this repo does not use its
   generated projects.
3. Install **Git**, **Python 3** and **VS Code**, then the recommended
   extensions VS Code offers when you open the folder.
4. Edit `controlgrid.cubeCLT` in `.vscode/settings.json` to match your
   CubeCLT install folder.
5. Fetch the vendor code once, then commit it:

   ```
   python scripts/bootstrap.py
   git add .gitmodules vendor
   git commit -m "Add ST vendor submodules"
   ```

   Later clones: `git clone --recursive`, or `git submodule update --init`.

If `arm-none-eabi-gcc` is not on PATH, set `ARM_TOOLCHAIN_DIR` to CubeCLT's
`GNU-tools-for-STM32/bin` folder.

## Build, flash, debug

```
cmake --preset g070-nucleo
cmake --build --preset g070-nucleo
```

Output lands in `build/g070-nucleo/fw/fader/` (`fader.elf`, `.hex`, `.bin`,
`.map`); the build prints flash and RAM use against the C051 limits.

In VS Code: **Run Task > Flash: g070-nucleo fader**, or press **F5** with the
"Fader: NUCLEO-G070RB" launch configuration to build, flash and stop at `main`.

## Native tests

Needs a host C compiler (gcc or clang). Easiest on the Linux box; on Windows
use a MinGW/LLVM gcc or clang on PATH.

```
cmake --preset native
cmake --build --preset native
ctest --preset native
```

CI (`.github/workflows/ci.yml`) runs the native tests and builds both MCU
targets on every push.

## Vendor pins

| Submodule | Tag |
|---|---|
| STMicroelectronics/cmsis-core | v5.9.0_20250520 |
| STMicroelectronics/cmsis-device-g0 | v1.4.5 |
| STMicroelectronics/stm32g0xx-hal-driver | v1.4.7 (LL headers only) |
| STMicroelectronics/cmsis-device-c0 | v1.4.1 |
| STMicroelectronics/stm32c0xx-hal-driver | v1.4.1 (LL headers only) |

Only CMSIS and LL are used; no HAL.
