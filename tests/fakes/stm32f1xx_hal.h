/*
 * Host stand-in for the parts of the STM32F1 HAL and CMSIS device header
 * the firmware uses. Peripherals are plain structs and every HAL call is
 * recorded in fake_hal (fake_hal.c), so tests can check what the firmware
 * set up. Not the real HAL: only what Src/ needs.
 */
#ifndef FAKE_STM32F1XX_HAL_H
#define FAKE_STM32F1XX_HAL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define __IO volatile
#define RESET 0U

typedef enum { HAL_OK = 0, HAL_ERROR = 1, HAL_BUSY = 2, HAL_TIMEOUT = 3 } HAL_StatusTypeDef;

/* ---- Interrupt numbers (stm32f103xe.h) ---- */
typedef enum {
    MemoryManagement_IRQn = -12,
    BusFault_IRQn = -11,
    UsageFault_IRQn = -10,
    SVCall_IRQn = -5,
    DebugMonitor_IRQn = -4,
    PendSV_IRQn = -2,
    SysTick_IRQn = -1,
    TIM8_UP_IRQn = 44
} IRQn_Type;
#define FAKE_IRQ_OFFSET 16
#define FAKE_IRQ_COUNT 80
#define NVIC_PRIORITYGROUP_4 0x00000003U

/* ---- Peripherals ---- */
typedef struct {
    __IO uint32_t ODR;
} GPIO_TypeDef;
typedef struct {
    uint32_t unused;
} SPI_TypeDef;
typedef struct {
    uint32_t unused;
} USART_TypeDef;
typedef struct {
    uint32_t unused;
} IWDG_TypeDef;
typedef struct {
    __IO uint32_t DIER;
} TIM_TypeDef;
typedef struct {
    __IO uint32_t CR;
    __IO uint32_t CFGR;
    __IO uint32_t CIR;
} RCC_TypeDef;
typedef struct {
    __IO uint32_t VTOR;
} SCB_Type;

/* The peripherals' registers, one set for the whole program (fake_hal.c). */
typedef struct {
    GPIO_TypeDef gpio[5];
    SPI_TypeDef spi2;
    USART_TypeDef usart1;
    IWDG_TypeDef iwdg;
    TIM_TypeDef tim8;
    RCC_TypeDef rcc;
    SCB_Type scb;
} fake_registers_t;
fake_registers_t *fake_registers(void);

#define GPIOA (&fake_registers()->gpio[0])
#define GPIOB (&fake_registers()->gpio[1])
#define GPIOC (&fake_registers()->gpio[2])
#define GPIOD (&fake_registers()->gpio[3])
#define GPIOE (&fake_registers()->gpio[4])
#define SPI2 (&fake_registers()->spi2)
#define USART1 (&fake_registers()->usart1)
#define IWDG (&fake_registers()->iwdg)
#define TIM8 (&fake_registers()->tim8)
#define RCC (&fake_registers()->rcc)
#define SCB (&fake_registers()->scb)
#define FLASH_BASE 0x08000000U
#define SRAM_BASE 0x20000000U

#define RCC_CFGR_SWS 0x0000000CU
#define RCC_CFGR_HPRE 0x000000F0U
#define RCC_CFGR_PLLSRC 0x00010000U
#define RCC_CFGR_PLLXTPRE 0x00020000U
#define RCC_CFGR_PLLMULL 0x003C0000U

/* ---- GPIO ---- */
#define GPIO_PIN_0 0x0001U
#define GPIO_PIN_1 0x0002U
#define GPIO_PIN_7 0x0080U
#define GPIO_PIN_8 0x0100U
#define GPIO_PIN_9 0x0200U
#define GPIO_PIN_10 0x0400U
#define GPIO_PIN_12 0x1000U
#define GPIO_PIN_13 0x2000U
#define GPIO_PIN_14 0x4000U
#define GPIO_PIN_15 0x8000U
#define GPIO_MODE_INPUT 0x00000000U
#define GPIO_MODE_OUTPUT_PP 0x00000001U
#define GPIO_MODE_AF_PP 0x00000002U
#define GPIO_NOPULL 0x00000000U
#define GPIO_SPEED_FREQ_LOW 0x00000002U
#define GPIO_SPEED_FREQ_HIGH 0x00000003U

typedef enum { GPIO_PIN_RESET = 0, GPIO_PIN_SET } GPIO_PinState;
typedef struct {
    uint32_t Pin;
    uint32_t Mode;
    uint32_t Pull;
    uint32_t Speed;
} GPIO_InitTypeDef;

void HAL_GPIO_Init(GPIO_TypeDef *port, const GPIO_InitTypeDef *init);
void HAL_GPIO_DeInit(const GPIO_TypeDef *port, uint32_t pin);
void HAL_GPIO_WritePin(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState state);
void HAL_GPIO_TogglePin(GPIO_TypeDef *port, uint16_t pin);

/* ---- SPI ---- */
#define SPI_MODE_MASTER 0x00000104U
#define SPI_DIRECTION_2LINES 0x00000000U
#define SPI_DATASIZE_8BIT 0x00000000U
#define SPI_POLARITY_LOW 0x00000000U
#define SPI_PHASE_1EDGE 0x00000000U
#define SPI_NSS_HARD_OUTPUT 0x00040000U
#define SPI_BAUDRATEPRESCALER_2 0x00000000U
#define SPI_FIRSTBIT_MSB 0x00000000U
#define SPI_TIMODE_DISABLE 0x00000000U
#define SPI_CRCCALCULATION_DISABLE 0x00000000U
typedef struct {
    uint32_t Mode;
    uint32_t Direction;
    uint32_t DataSize;
    uint32_t CLKPolarity;
    uint32_t CLKPhase;
    uint32_t NSS;
    uint32_t BaudRatePrescaler;
    uint32_t FirstBit;
    uint32_t TIMode;
    uint32_t CRCCalculation;
    uint32_t CRCPolynomial;
} SPI_InitTypeDef;
typedef struct {
    SPI_TypeDef *Instance;
    SPI_InitTypeDef Init;
} SPI_HandleTypeDef;
HAL_StatusTypeDef HAL_SPI_Init(SPI_HandleTypeDef *hspi);
void HAL_SPI_MspInit(SPI_HandleTypeDef *hspi);
void HAL_SPI_MspDeInit(SPI_HandleTypeDef *hspi);

/* ---- UART ---- */
#define UART_WORDLENGTH_8B 0x00000000U
#define UART_STOPBITS_1 0x00000000U
#define UART_PARITY_NONE 0x00000000U
#define UART_MODE_TX_RX 0x0000000CU
#define UART_HWCONTROL_NONE 0x00000000U
#define UART_OVERSAMPLING_16 0x00000000U
typedef struct {
    uint32_t BaudRate;
    uint32_t WordLength;
    uint32_t StopBits;
    uint32_t Parity;
    uint32_t Mode;
    uint32_t HwFlowCtl;
    uint32_t OverSampling;
} UART_InitTypeDef;
typedef struct {
    USART_TypeDef *Instance;
    UART_InitTypeDef Init;
} UART_HandleTypeDef;
HAL_StatusTypeDef HAL_UART_Init(UART_HandleTypeDef *huart);
void HAL_UART_MspInit(UART_HandleTypeDef *huart);
void HAL_UART_MspDeInit(UART_HandleTypeDef *huart);

/* ---- IWDG ---- */
#define IWDG_PRESCALER_4 0x00000000U
typedef struct {
    uint32_t Prescaler;
    uint32_t Reload;
} IWDG_InitTypeDef;
typedef struct {
    IWDG_TypeDef *Instance;
    IWDG_InitTypeDef Init;
} IWDG_HandleTypeDef;
HAL_StatusTypeDef HAL_IWDG_Init(IWDG_HandleTypeDef *hiwdg);

/* ---- TIM ---- */
#define TIM_COUNTERMODE_UP 0x00000000U
#define TIM_IT_UPDATE 0x00000001U
typedef struct {
    uint32_t Prescaler;
    uint32_t CounterMode;
    uint32_t Period;
    uint32_t ClockDivision;
    uint32_t RepetitionCounter;
} TIM_Base_InitTypeDef;
typedef struct {
    TIM_TypeDef *Instance;
    TIM_Base_InitTypeDef Init;
} TIM_HandleTypeDef;
#define __HAL_TIM_ENABLE_IT(handle, it) ((handle)->Instance->DIER |= (it))
#define __HAL_TIM_DISABLE_IT(handle, it) ((handle)->Instance->DIER &= ~(it))
HAL_StatusTypeDef HAL_TIM_Base_Init(TIM_HandleTypeDef *htim);
HAL_StatusTypeDef HAL_TIM_Base_Start_IT(TIM_HandleTypeDef *htim);
void HAL_TIM_IRQHandler(TIM_HandleTypeDef *htim);

/* ---- RCC ---- */
#define RCC_OSCILLATORTYPE_HSE 0x00000001U
#define RCC_OSCILLATORTYPE_LSI 0x00000008U
#define RCC_HSE_ON 0x00010000U
#define RCC_HSE_PREDIV_DIV1 0x00000000U
#define RCC_HSI_ON 0x00000001U
#define RCC_LSI_ON 0x00000001U
#define RCC_PLL_ON 0x00000002U
#define RCC_PLLSOURCE_HSE 0x00010000U
#define RCC_PLL_MUL9 0x001C0000U
#define RCC_CLOCKTYPE_SYSCLK 0x00000001U
#define RCC_CLOCKTYPE_HCLK 0x00000002U
#define RCC_CLOCKTYPE_PCLK1 0x00000004U
#define RCC_CLOCKTYPE_PCLK2 0x00000008U
#define RCC_SYSCLKSOURCE_PLLCLK 0x00000002U
#define RCC_SYSCLK_DIV1 0x00000000U
#define RCC_HCLK_DIV1 0x00000000U
#define RCC_HCLK_DIV2 0x00000400U
#define FLASH_LATENCY_2 0x00000002U
#define SYSTICK_CLKSOURCE_HCLK 0x00000004U
typedef struct {
    uint32_t PLLState;
    uint32_t PLLSource;
    uint32_t PLLMUL;
} RCC_PLLInitTypeDef;
typedef struct {
    uint32_t OscillatorType;
    uint32_t HSEState;
    uint32_t HSEPredivValue;
    uint32_t LSEState;
    uint32_t HSIState;
    uint32_t HSICalibrationValue;
    uint32_t LSIState;
    RCC_PLLInitTypeDef PLL;
} RCC_OscInitTypeDef;
typedef struct {
    uint32_t ClockType;
    uint32_t SYSCLKSource;
    uint32_t AHBCLKDivider;
    uint32_t APB1CLKDivider;
    uint32_t APB2CLKDivider;
} RCC_ClkInitTypeDef;
HAL_StatusTypeDef HAL_RCC_OscConfig(const RCC_OscInitTypeDef *osc);
HAL_StatusTypeDef HAL_RCC_ClockConfig(const RCC_ClkInitTypeDef *clk, uint32_t flash_latency);
void HAL_RCC_GetClockConfig(RCC_ClkInitTypeDef *clk, uint32_t *flash_latency);
uint32_t HAL_RCC_GetHCLKFreq(void);
uint32_t HAL_RCC_GetPCLK2Freq(void);

/* Peripheral clocks; fake_hal.clocks has one bit per FAKE_CLOCK_* value. */
enum {
    FAKE_CLOCK_GPIOA,
    FAKE_CLOCK_GPIOB,
    FAKE_CLOCK_GPIOD,
    FAKE_CLOCK_GPIOE,
    FAKE_CLOCK_AFIO,
    FAKE_CLOCK_SPI2,
    FAKE_CLOCK_USART1,
    FAKE_CLOCK_TIM8
};
void fake_clock(int clock, int on);
#define __HAL_RCC_GPIOA_CLK_ENABLE() fake_clock(FAKE_CLOCK_GPIOA, 1)
#define __HAL_RCC_GPIOB_CLK_ENABLE() fake_clock(FAKE_CLOCK_GPIOB, 1)
#define __HAL_RCC_GPIOD_CLK_ENABLE() fake_clock(FAKE_CLOCK_GPIOD, 1)
#define __HAL_RCC_GPIOE_CLK_ENABLE() fake_clock(FAKE_CLOCK_GPIOE, 1)
#define __HAL_RCC_AFIO_CLK_ENABLE() fake_clock(FAKE_CLOCK_AFIO, 1)
#define __HAL_RCC_SPI2_CLK_ENABLE() fake_clock(FAKE_CLOCK_SPI2, 1)
#define __HAL_RCC_SPI2_CLK_DISABLE() fake_clock(FAKE_CLOCK_SPI2, 0)
#define __HAL_RCC_USART1_CLK_ENABLE() fake_clock(FAKE_CLOCK_USART1, 1)
#define __HAL_RCC_USART1_CLK_DISABLE() fake_clock(FAKE_CLOCK_USART1, 0)
#define __HAL_RCC_TIM8_CLK_ENABLE() fake_clock(FAKE_CLOCK_TIM8, 1)
void fake_swj_remap(void);
#define __HAL_AFIO_REMAP_SWJ_ENABLE() fake_swj_remap()

/* ---- Cortex and HAL core ---- */
HAL_StatusTypeDef HAL_Init(void);
void HAL_IncTick(void);
void HAL_NVIC_SetPriorityGrouping(uint32_t group);
void HAL_NVIC_SetPriority(IRQn_Type irq, uint32_t preempt, uint32_t sub);
void HAL_NVIC_EnableIRQ(IRQn_Type irq);
uint32_t HAL_SYSTICK_Config(uint32_t ticks);
void HAL_SYSTICK_CLKSourceConfig(uint32_t source);
void HAL_MspInit(void);
HAL_StatusTypeDef HAL_InitTick(uint32_t priority);
void HAL_SuspendTick(void);
void HAL_ResumeTick(void);

/* ---- What the fake records ---- */
#define FAKE_MAX_GPIO_INITS 16
typedef struct {
    GPIO_TypeDef *port;
    GPIO_InitTypeDef init;
} fake_gpio_init_t;

/* GPIO calls. */
typedef struct {
    fake_gpio_init_t inits[FAKE_MAX_GPIO_INITS];
    int init_count;
    uint32_t deinit[5]; /* pins deinitialised, one word per port */
    int writes;
    int toggles;
} fake_gpio_record_t;

/* HAL core, NVIC, SysTick and AFIO. */
typedef struct {
    int hal_init_calls;
    uint32_t ticks;
    uint32_t priority_group;
    int irq_priority[FAKE_IRQ_COUNT];
    int irq_enabled[FAKE_IRQ_COUNT];
    uint32_t systick_reload;
    uint32_t systick_source;
    int swj_remapped;
} fake_core_record_t;

/* Clocks: one bit per FAKE_CLOCK_* value, and the RCC configuration. */
typedef struct {
    uint32_t clocks;
    RCC_OscInitTypeDef osc;
    RCC_ClkInitTypeDef clk;
    uint32_t flash_latency;
    /* Clock frequencies HAL_RCC_Get*Freq() report. */
    uint32_t hclk_hz;
    uint32_t pclk2_hz;
} fake_rcc_record_t;

/* SPI, UART, watchdog and timer: the handles initialised, and their use. */
typedef struct {
    SPI_HandleTypeDef *spi;
    UART_HandleTypeDef *uart;
    IWDG_HandleTypeDef *iwdg;
    TIM_HandleTypeDef *tim;
    int tim_started;
    int tim_irq_calls;
    TIM_HandleTypeDef *tim_irq_handle;
} fake_periph_record_t;

typedef struct {
    fake_gpio_record_t gpio;
    fake_core_record_t core;
    fake_rcc_record_t rcc;
    fake_periph_record_t periph;
    /* HAL call that fails with HAL_ERROR, by name; NULL: none fails. */
    const char *failing_call;
} fake_hal_t;

/* What the fake HAL has recorded since fake_hal_reset(). */
fake_hal_t *fake_hal_state(void);

/* Puts the fake back to power-on state. */
void fake_hal_reset(void);
/* Index of irq in fake_hal_state()->core.irq_priority and irq_enabled. */
int fake_irq_index(IRQn_Type irq);

#ifdef __cplusplus
}

/** The fake HAL's record, for C++ tests. */
inline fake_hal_t &fake_hal() { return *fake_hal_state(); }
#endif

#endif
