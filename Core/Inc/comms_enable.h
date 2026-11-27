/* This module enables embedded communications protocol
 * @author Vincent T Mukwevo
 * @date 25/11/2026
 */

#ifndef COMMS_ENABLE_H
#define COMMS_ENABLE_H
#include "stm32f4xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif
void SPI_Init(void);
HAL_StatusTypeDef SPI_TX(const uint8_t *buffer);
HAL_StatusTypeDef SPI_RX(uint8_t *buffer);
void I2C_Init(void);
HAL_StatusTypeDef I2C_ReadRegister(uint8_t address, uint8_t command, uint8_t *value);
HAL_StatusTypeDef I2C_WriteRegister(uint8_t address, uint8_t command, uint8_t value);
/* Pass the unshifted 7-bit address. Each call ends with STOP. */
HAL_StatusTypeDef I2C_TX(uint8_t address, const uint8_t *buffer);
HAL_StatusTypeDef I2C_RX(uint8_t address, uint8_t *buffer);
HAL_StatusTypeDef I2C_RX_multiple(uint8_t address, uint8_t *buffer, uint16_t size);
#ifdef __cplusplus
}
#endif
#endif
