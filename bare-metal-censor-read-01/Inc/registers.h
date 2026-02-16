#ifndef REGISTERS_H
#define REGISTERS_H

#include <stdint.h>

/* ============================================================
 *  STM32C031 Register Definitions (Bare Metal)
 *  Cortex-M0+, 48 MHz HSI, 16KB Flash, 12KB RAM
 * ============================================================ */

/* ---- Peripheral Base Addresses ---- */
#define PERIPH_BASE       0x40000000UL
#define APBPERIPH_BASE    PERIPH_BASE
#define AHBPERIPH_BASE    (PERIPH_BASE + 0x00020000UL)
#define IOPORT_BASE       (PERIPH_BASE + 0x10000000UL)

#define TIM3_BASE         (APBPERIPH_BASE + 0x00000400UL)
#define ADC1_BASE         (APBPERIPH_BASE + 0x00012400UL)
#define RCC_BASE          (AHBPERIPH_BASE + 0x00001000UL)
#define GPIOA_BASE        (IOPORT_BASE    + 0x00000000UL)
#define GPIOB_BASE        (IOPORT_BASE    + 0x00000400UL)

/* ---- NVIC (Cortex-M0+ has single ISER) ---- */
#define NVIC_ISER         (*(volatile uint32_t *)0xE000E100UL)

/* ============================================================
 *  Struct typedefs
 * ============================================================ */

/* ---- GPIO ---- */
typedef struct {
    volatile uint32_t MODER;     /* 0x00 */
    volatile uint32_t OTYPER;    /* 0x04 */
    volatile uint32_t OSPEEDR;   /* 0x08 */
    volatile uint32_t PUPDR;     /* 0x0C */
    volatile uint32_t IDR;       /* 0x10 */
    volatile uint32_t ODR;       /* 0x14 */
    volatile uint32_t BSRR;      /* 0x18 */
    volatile uint32_t LCKR;      /* 0x1C */
    volatile uint32_t AFRL;      /* 0x20 */
    volatile uint32_t AFRH;      /* 0x24 */
    volatile uint32_t BRR;       /* 0x28 */
} GPIO_TypeDef;

/* ---- General Purpose Timer (TIM3) ---- */
typedef struct {
    volatile uint32_t CR1;       /* 0x00 */
    volatile uint32_t CR2;       /* 0x04 */
    volatile uint32_t SMCR;      /* 0x08 */
    volatile uint32_t DIER;      /* 0x0C */
    volatile uint32_t SR;        /* 0x10 */
    volatile uint32_t EGR;       /* 0x14 */
    volatile uint32_t CCMR1;     /* 0x18 */
    volatile uint32_t CCMR2;     /* 0x1C */
    volatile uint32_t CCER;      /* 0x20 */
    volatile uint32_t CNT;       /* 0x24 */
    volatile uint32_t PSC;       /* 0x28 */
    volatile uint32_t ARR;       /* 0x2C */
} TIM_TypeDef;

/* ---- ADC ---- */
typedef struct {
    volatile uint32_t ISR;       /* 0x00 */
    volatile uint32_t IER;       /* 0x04 */
    volatile uint32_t CR;        /* 0x08 */
    volatile uint32_t CFGR1;     /* 0x0C */
    volatile uint32_t CFGR2;     /* 0x10 */
    volatile uint32_t SMPR;      /* 0x14 */
    volatile uint32_t RESERVED1; /* 0x18 */
    volatile uint32_t RESERVED2; /* 0x1C */
    volatile uint32_t AWD1TR;    /* 0x20 */
    volatile uint32_t AWD2TR;    /* 0x24 */
    volatile uint32_t CHSELR;    /* 0x28 */
    volatile uint32_t AWD3TR;    /* 0x2C */
    volatile uint32_t RESERVED3[4]; /* 0x30-0x3C */
    volatile uint32_t DR;        /* 0x40 */
} ADC_TypeDef;

/* ---- RCC ---- */
typedef struct {
    volatile uint32_t CR;        /* 0x00 */
    volatile uint32_t ICSCR;     /* 0x04 */
    volatile uint32_t CFGR;      /* 0x08 */
    volatile uint32_t RESERVED0[3]; /* 0x0C - 0x14 */
    volatile uint32_t CIER;      /* 0x18 */
    volatile uint32_t CIFR;      /* 0x1C */
    volatile uint32_t CICR;      /* 0x20 */
    volatile uint32_t IOPRSTR;   /* 0x24 */
    volatile uint32_t AHBRSTR;   /* 0x28 */
    volatile uint32_t APBRSTR1;  /* 0x2C */
    volatile uint32_t APBRSTR2;  /* 0x30 */
    volatile uint32_t IOPENR;    /* 0x34 */
    volatile uint32_t AHBENR;    /* 0x38 */
    volatile uint32_t APBENR1;   /* 0x3C */
    volatile uint32_t APBENR2;   /* 0x40 */
} RCC_TypeDef;

/* ============================================================
 *  Peripheral pointer macros
 * ============================================================ */
#define RCC    ((RCC_TypeDef  *) RCC_BASE)
#define GPIOA  ((GPIO_TypeDef *) GPIOA_BASE)
#define GPIOB  ((GPIO_TypeDef *) GPIOB_BASE)
#define TIM3   ((TIM_TypeDef  *) TIM3_BASE)
#define ADC1   ((ADC_TypeDef  *) ADC1_BASE)

/* ============================================================
 *  Bit definitions
 * ============================================================ */

/* RCC_IOPENR */
#define RCC_IOPENR_GPIOAEN   (1UL << 0)
#define RCC_IOPENR_GPIOBEN   (1UL << 1)

/* RCC_APBENR1 */
#define RCC_APBENR1_TIM3EN   (1UL << 1)

/* RCC_APBENR2 */
#define RCC_APBENR2_ADCEN    (1UL << 20)

/* ADC_ISR */
#define ADC_ISR_ADRDY        (1UL << 0)
#define ADC_ISR_EOC          (1UL << 2)

/* ADC_CR */
#define ADC_CR_ADEN          (1UL << 0)
#define ADC_CR_ADSTART       (1UL << 2)
#define ADC_CR_ADCAL         (1UL << 31)

/* TIM CR1 */
#define TIM_CR1_CEN          (1UL << 0)

/* TIM DIER */
#define TIM_DIER_UIE         (1UL << 0)

/* TIM SR */
#define TIM_SR_UIF           (1UL << 0)

/* IRQ numbers (position in vector table, 0-based from external) */
#define TIM3_IRQn            16

#endif /* REGISTERS_H */
