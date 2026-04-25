#ifndef __INT_AT24C02_H__
#define __INT_AT24C02_H__

#include "i2c.h"
#include "usart.h"

#define AT24C02_ADDR 0xA0
#define AT24C02_ADDR_W 0xA0
#define AT24C02_ADDR_R 0xA1

#define AT24C02_ADDR_SIZE 8
#define AT24C02_PAGE_SIZE 8


uint8_t AT24C02_ReadByte(uint8_t addr);
void AT24C02_WriteByte(uint8_t addr, uint8_t data);
void AT24C02_ReadBytes(uint8_t addr, uint8_t *data, uint16_t len);
void AT24C02_WriteBytes(uint8_t addr, uint8_t *data, uint16_t len);

#endif

