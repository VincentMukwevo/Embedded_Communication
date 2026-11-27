#include "main.h"
#include "comms_enable.h"

enum { OK, NO_UPDATE, IDLE };
enum { STATUS_IDLE, STATUS_TRIG, STATUS_BUSY, STATUS_READY };
volatile uint8_t current = IDLE, temperature, status, doa_status;
extern I2C_HandleTypeDef hi2c1;
volatile char doa_id[10];
volatile float doa_freq;
volatile int8_t doa_result;
volatile uint8_t doa_conf;
volatile struct { uint32_t phase, failed_phase, error, failures; } master_dbg;

static HAL_StatusTypeDef record(unsigned phase, HAL_StatusTypeDef rc)
{
    master_dbg.phase = phase;
    if (rc != HAL_OK) {
        master_dbg.failed_phase = phase;
        master_dbg.error = HAL_I2C_GetError(&hi2c1);
        ++master_dbg.failures;
    }
    return rc;
}
volatile HAL_StatusTypeDef tc74_rc, doa_rc;
void SystemClock_Config(void);

static void temperature_sensor(void)
{
    uint8_t value;
    current = IDLE;
    tc74_rc = I2C_ReadRegister(0x48, 0x01, &value);
    if (tc74_rc == HAL_OK) {
        status = value;
        current = NO_UPDATE;
        if (status & 0x40u) {
            tc74_rc = I2C_ReadRegister(0x48, 0x00, &value);
            if (tc74_rc == HAL_OK) {
                temperature = value;
                current = OK;
            }
        }
    }
    uint32_t leds = 0;
    if (current == OK) leds = (1u << 8) | temperature;
    if (current == IDLE) leds = 1u << 9;
    GPIOC->BSRR = ((0x3FFu & ~leds) << 16) | leds;
}

static void doa_sensor(void)
{
    uint8_t value;
    doa_rc = record(1, I2C_WriteRegister(0x42, 0x00, STATUS_TRIG));
    if (doa_rc != HAL_OK) return;
    uint32_t start = HAL_GetTick();
    do {
        HAL_Delay(10);
        doa_rc = record(2, I2C_ReadRegister(0x42, 0x00, &value));
        if (doa_rc != HAL_OK) return;
        doa_status = value;
        if (value == STATUS_READY) break;
        if (HAL_GetTick() - start >= 500u) {
            doa_rc = record(3, HAL_TIMEOUT);
            return;
        }
    } while (1);
    uint8_t id[9];
    float freq;
    doa_rc = record(4, HAL_I2C_Mem_Read(&hi2c1, 0x84, 0x10, I2C_MEMADD_SIZE_8BIT, id, sizeof id, 50));
    if (doa_rc != HAL_OK) return;
    for (unsigned i = 0; i < sizeof id; ++i) doa_id[i] = (char)id[i];
    doa_id[9] = 0;
    doa_rc = record(5, HAL_I2C_Mem_Read(&hi2c1, 0x84, 0x04, I2C_MEMADD_SIZE_8BIT, (uint8_t *)&freq, sizeof freq, 50));
    if (doa_rc != HAL_OK) return;
    doa_freq = freq;
    doa_rc = record(6, I2C_ReadRegister(0x42, 0x08, &value));
    if (doa_rc != HAL_OK) return;
    doa_result = (int8_t)value;
    doa_rc = record(7, I2C_ReadRegister(0x42, 0x0C, &value));
    if (doa_rc == HAL_OK) doa_conf = value;
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    SPI_Init();
    I2C_Init();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    GPIOC->BSRR = 0x03FF0000u;
    GPIOC->MODER = (GPIOC->MODER & ~0xFFFFFu) | 0x55555u;
    for (;;) {
        temperature_sensor();
        doa_sensor();
        HAL_Delay(500);
    }
}
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}


void Error_Handler(void) { __disable_irq(); for (;;) {} }
