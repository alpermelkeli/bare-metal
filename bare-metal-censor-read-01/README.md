# Bare Metal Sensor Read - STM32C031

A bare metal (no HAL, no CMSIS headers) sensor reading project on the STM32C031C4Tx microcontroller. This project reads an analog sensor via ADC, applies a low-pass filter, and triggers an alarm LED when the filtered value exceeds a threshold.

Built from scratch as a learning exercise to understand how STM32 works at the register level.

## What This Project Does

```
Potentiometer (PA0)                          LED (PA5)
       |                                        |
       v                                        v
  ADC reads analog voltage             GPIO output (alarm)
       |                                        ^
       v                                        |
  TIM3 interrupt (100 Hz)                       |
  stores sample in circular buffer              |
       |                                        |
       v                                        |
  main loop reads buffer                        |
  applies low-pass filter  ──── if > 30.0 ──────┘
```

## Hardware

- **MCU:** STM32C031C4Tx (Cortex-M0+, 48 MHz HSI, 16KB Flash, 12KB RAM)
- **PA0:** ADC input (sensor / potentiometer)
- **PA5:** GPIO output (alarm LED, active high)

## Project Structure

```
bare-metal-censor-read-01/
├── Src/
│   ├── main.c              ← All application code (init, ISR, main loop)
│   ├── syscalls.c           ← C library stubs (auto-generated)
│   └── sysmem.c             ← Memory management stubs (auto-generated)
├── Inc/
│   └── registers.h          ← Hand-written peripheral register definitions
├── Startup/
│   └── startup_stm32c031c4tx.s  ← Assembly startup (vector table, Reset_Handler)
├── renode/
│   ├── stm32c031.repl       ← Renode platform description
│   └── run.resc             ← Renode run script
├── STM32C031C4TX_FLASH.ld   ← Linker script (memory layout)
└── README.md
```

## What I Learned (Step by Step)

### Step 1: Understanding the Boot Process

When an STM32 powers on, the CPU doesn't just jump to `main()`. There's a whole sequence:

1. **CPU reads address `0x00000000`** → gets the initial Stack Pointer value (`_estack = 0x20003000`, top of 12KB RAM)
2. **CPU reads address `0x00000004`** → gets the Reset_Handler address, jumps there
3. **Reset_Handler** (in `startup_stm32c031c4tx.s`):
   - Sets the stack pointer
   - Calls `SystemInit()` (clock configuration - we leave HSI 48 MHz default)
   - Copies `.data` section from Flash to RAM (initialized global variables)
   - Zeroes `.bss` section in RAM (uninitialized globals like our `buffer[]`)
   - Calls `__libc_init_array` (C runtime init)
   - Calls `main()`

The vector table at the beginning of Flash contains the SP and all interrupt handler addresses. This is defined in the startup `.s` file under `.isr_vector` section.

### Step 2: Writing Register Definitions from Scratch

Instead of using ST's CMSIS headers (`stm32c0xx.h`), I wrote `registers.h` by hand. This forces you to understand what's actually happening.

The key insight: **peripherals are just memory addresses**. GPIO, Timers, ADC - they're all mapped to specific addresses on the bus. Writing to `0x50000018` sets/resets GPIO pins. There's no magic.

How it works:
```c
// 1. Define the base address (from the datasheet/reference manual)
#define GPIOA_BASE  0x50000000UL

// 2. Define a struct matching the register layout
typedef struct {
    volatile uint32_t MODER;     // offset 0x00
    volatile uint32_t OTYPER;    // offset 0x04
    ...
    volatile uint32_t BSRR;      // offset 0x18
} GPIO_TypeDef;

// 3. Cast the base address to a struct pointer
#define GPIOA  ((GPIO_TypeDef *) GPIOA_BASE)

// Now GPIOA->BSRR is the same as *(volatile uint32_t *)0x50000018
```

The `volatile` keyword is critical - it tells the compiler "don't optimize reads/writes to this address away, the hardware can change it at any time."

All addresses come from the **STM32C031 Reference Manual (RM0490)** and **Datasheet**.

### Step 3: Configuring Peripherals

Everything on STM32 starts with enabling the clock. Peripherals are clock-gated to save power:

```c
// Enable GPIOA clock
RCC->IOPENR |= RCC_IOPENR_GPIOAEN;   // bit 0 of IOPENR register

// Enable TIM3 clock
RCC->APBENR1 |= RCC_APBENR1_TIM3EN;  // bit 1 of APBENR1

// Enable ADC clock
RCC->APBENR2 |= RCC_APBENR2_ADCEN;   // bit 20 of APBENR2
```

**GPIO configuration:**
- PA0 → analog mode (MODER bits = `11`) for ADC input
- PA5 → output mode (MODER bits = `01`) for alarm LED

**ADC configuration:**
- Calibrate first (ADCAL bit), wait for completion
- Enable (ADEN bit), wait for ADRDY
- Select channel 0 (CHSELR register)
- Software-triggered single conversion

**Timer configuration (TIM3):**
- Prescaler: 4799 → 48 MHz / 4800 = 10 kHz tick
- Auto-reload: 99 → 10 kHz / 100 = **100 Hz interrupt**
- Enable update interrupt (UIE bit in DIER)
- Enable counter (CEN bit in CR1)
- Enable in NVIC (bit 16 in ISER, TIM3 is IRQ #16)

### Step 4: The Interrupt-Driven Architecture

Instead of polling the sensor in the main loop, a timer interrupt samples it periodically:

```
TIM3 counts: 0, 1, 2, ... 99 → overflow → UIF flag set → IRQ fires
                                                              |
                              TIM3_IRQHandler() runs:         |
                                1. Clear UIF flag              |
                                2. Start ADC conversion        |
                                3. Wait for result             |
                                4. Scale to 0-100              |
                                5. Push to circular buffer     |
                                                              |
                              main loop (whenever it runs):    |
                                1. Pop from buffer             |
                                2. Apply low-pass filter       |
                                3. Check threshold → LED       |
```

The circular buffer decouples the ISR (producer) from the main loop (consumer). The `volatile` keyword on `head`, `tail`, and `buffer[]` ensures the compiler doesn't cache their values in registers.

### Step 5: Low-Pass Filter

A simple exponential moving average (EMA):

```
filtered = filtered + alpha * (sample - filtered)
```

With `alpha = 0.2`, the filter smooths out noise. It takes several samples for the output to converge to a new value. This means:
- Sudden spikes don't trigger false alarms
- The alarm responds to sustained changes, not transients
- Trade-off: slower response time (~5 samples to reach 67% of a step change)

### Step 6: Important Discovery - STM32C031 Has No TIM2!

The initial code used `TIM2`, but looking at the vector table in the startup file, there's no `TIM2_IRQHandler` entry. The STM32C031 only has: TIM1, TIM3, TIM14, TIM16, TIM17. **Always check the datasheet for your specific chip variant.**

## Testing with Renode

This project is tested using [Renode](https://renode.io/), an open-source hardware simulator that runs the actual ARM binary (no need to rewrite code for a different architecture).

### Why Renode?

I initially considered SimulIDE with an ATmega1280, but that would require rewriting all the code for a completely different architecture (AVR vs ARM). With Renode, the **exact same `.elf` file** runs in both the simulator and real hardware.

### Setup

The `renode/` directory contains:
- `stm32c031.repl` - Platform description (memory map, peripherals, CPU type)
- `run.resc` - Run script (loads firmware, configures ADC input, sets up logging)

Key thing I learned: Renode needs a **flash alias at `0x00000000`** because the Cortex-M CPU reads the vector table from address 0 at boot. Real STM32 hardware does this aliasing automatically, but in Renode you must define it explicitly:

```
flash: Memory.MappedMemory @ {sysbus 0x08000000; sysbus 0x00000000}
    size: 0x4000
```

### Running the Simulation

```bash
cd bare-metal-censor-read-01
/Applications/Renode.app/Contents/MacOS/renode renode/run.resc
```

In the Renode monitor:

```bash
# Start the simulation
start

# Feed high voltage (2.5V) → alarm should turn ON
adc FeedVoltageSampleToChannel 0 2500 1000

# Check PA5 (alarm LED): 0x20 means bit 5 is set = ON
sysbus ReadDoubleWord 0x50000014

# Feed low voltage (0.1V) → alarm should turn OFF (after filter settles)
adc FeedVoltageSampleToChannel 0 100 5000

# Wait a few seconds for the filter to settle, then check again
sysbus ReadDoubleWord 0x50000014
```

**Reading the result:**
- `0x00000020` → PA5 = HIGH → alarm ON (bit 5 = 0x20)
- `0x00000000` → PA5 = LOW → alarm OFF

## Building

Open in STM32CubeIDE → Project → Build Project (Ctrl+B / Cmd+B)

Make sure `../Inc` is in the include paths:
Project Properties → C/C++ Build → Settings → MCU GCC Compiler → Include paths

Output: `Debug/bare-metal-censor-read-01.elf`

## Memory Map

```
FLASH (0x0800_0000, 16KB)          RAM (0x2000_0000, 12KB)
┌────────────────────┐             ┌────────────────────┐
│ .isr_vector        │ Vector tbl  │ .data              │ Initialized globals
│ .text              │ Code        │ .bss               │ buffer[], head, tail
│ .rodata            │ Constants   │ Heap  ↓            │
│ .data (init vals)  │ → copied →  │                    │
│                    │             │ Stack ↑ (_estack)   │
└────────────────────┘             └────────────────────┘
```

## References

- [STM32C031 Reference Manual (RM0490)](https://www.st.com/resource/en/reference_manual/rm0490.pdf)
- [STM32C031 Datasheet](https://www.st.com/resource/en/datasheet/stm32c031c4.pdf)
- [Renode Documentation](https://renode.readthedocs.io/)
- [ARM Cortex-M0+ Technical Reference Manual](https://developer.arm.com/documentation/ddi0484/latest/)
