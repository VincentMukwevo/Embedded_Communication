#include "comms_enable.h"
#include "main.h"

#define WAIT_MS 50u
I2C_HandleTypeDef hi2c1;
SPI_HandleTypeDef hspi2;

void I2C_Init(void)
{
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_I2C1_CLK_ENABLE();
    hi2c1.Instance = I2C1;
    hi2c1.Init.ClockSpeed = 100000;
    hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
    hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    if (HAL_I2C_Init(&hi2c1) != HAL_OK) Error_Handler();
    GPIO_InitTypeDef pins = {
        .Pin = GPIO_PIN_6 | GPIO_PIN_7, .Mode = GPIO_MODE_AF_OD,
        .Pull = GPIO_NOPULL, .Speed = GPIO_SPEED_FREQ_HIGH, .Alternate = GPIO_AF4_I2C1
    };
    HAL_GPIO_Init(GPIOB, &pins);
}

void SPI_Init(void)
{
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_SPI2_CLK_ENABLE();
    GPIOB->BSRR = GPIO_PIN_12;
    GPIO_InitTypeDef pins = {.Pin = GPIO_PIN_12, .Mode = GPIO_MODE_OUTPUT_PP};
    HAL_GPIO_Init(GPIOB, &pins);
    hspi2.Instance = SPI2;
    hspi2.Init.Mode = SPI_MODE_MASTER;
    hspi2.Init.Direction = SPI_DIRECTION_2LINES;
    hspi2.Init.DataSize = SPI_DATASIZE_8BIT;
    hspi2.Init.NSS = SPI_NSS_SOFT;
    hspi2.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_2;
    hspi2.Init.CRCPolynomial = 7;
    if (HAL_SPI_Init(&hspi2) != HAL_OK) Error_Handler();
    pins.Pin = GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;
    pins.Mode = GPIO_MODE_AF_PP;
    pins.Speed = GPIO_SPEED_FREQ_HIGH;
    pins.Alternate = GPIO_AF5_SPI2;
    HAL_GPIO_Init(GPIOB, &pins);
}

static HAL_StatusTypeDef exchange(uint8_t tx, uint8_t *rx)
{
    GPIOB->BSRR = (uint32_t)GPIO_PIN_12 << 16;
    HAL_StatusTypeDef rc = HAL_SPI_TransmitReceive(&hspi2, &tx, rx, 1, WAIT_MS);
    GPIOB->BSRR = GPIO_PIN_12;
    return rc;
}

HAL_StatusTypeDef SPI_TX(const uint8_t *buffer)
{
    uint8_t discard;
    if (!buffer) return HAL_ERROR;
    return exchange(*buffer, &discard);
}

HAL_StatusTypeDef SPI_RX(uint8_t *buffer)
{
    if (!buffer) return HAL_ERROR;
    return exchange(0, buffer);
}

HAL_StatusTypeDef I2C_ReadRegister(uint8_t address, uint8_t command, uint8_t *value)
{
    if (address > 127 || !value) return HAL_ERROR;
    return HAL_I2C_Mem_Read(&hi2c1, address << 1, command, I2C_MEMADD_SIZE_8BIT, value, 1, WAIT_MS);
}

HAL_StatusTypeDef I2C_WriteRegister(uint8_t address, uint8_t command, uint8_t value)
{
    if (address > 127) return HAL_ERROR;
    return HAL_I2C_Mem_Write(&hi2c1, address << 1, command, I2C_MEMADD_SIZE_8BIT, &value, 1, WAIT_MS);
}

HAL_StatusTypeDef I2C_TX(uint8_t address, const uint8_t *buffer)
{
    if (address > 127 || !buffer) return HAL_ERROR;
    uint8_t value = *buffer;
    return HAL_I2C_Master_Transmit(&hi2c1, address << 1, &value, 1, WAIT_MS);
}

HAL_StatusTypeDef I2C_RX_multiple(uint8_t address, uint8_t *buffer, uint16_t size)
{
    if (address > 127 || !buffer || !size) return HAL_ERROR;
    return HAL_I2C_Master_Receive(&hi2c1, address << 1, buffer, size, 2u * size + WAIT_MS);
}

HAL_StatusTypeDef I2C_RX(uint8_t address, uint8_t *buffer)
{
    return I2C_RX_multiple(address, buffer, 1);
}
